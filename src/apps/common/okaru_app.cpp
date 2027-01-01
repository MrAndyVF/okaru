#include "apps/common/okaru_app.h"

#include "core/files/resource_paths.h"

#include "app/deferred_call_poll_source.h"
#include "app/main_loop.h"
#include "app/timer_poll_source.h"
#include "config/config_poll_source.h"
#include "core/input/keybind_matcher.h"
#include "core/deferred_call.h"
#include "core/log.h"
#include "core/process/process.h"
#include "core/ui_phase.h"
#include "dbus/session_bus.h"
#include "dbus/session_bus_poll_source.h"
#include "i18n/i18n.h"
#include "i18n/i18n_service.h"
#include "render/scene/input_area.h"
#include "shell/clipboard/clipboard_paste.h"
#include "theme/apps_palette.h"
#include "ui/controls/box.h"
#include "ui/controls/input.h"
#include "ui/palette.h"
#include "ui/style.h"
#include "wayland/key_repeat_poll_source.h"
#include "wayland/virtual_keyboard_service.h"

#include <algorithm>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/file.h>
#include <thread>
#include <pthread.h>
#include <unistd.h>
#include <sys/signalfd.h>
#include <linux/input-event-codes.h>
#include <wayland-client-protocol.h>

namespace okaru::apps {

  namespace {

    constexpr Logger kLog("app");

    std::atomic<bool>* g_stop = nullptr;
    std::uint32_t g_modifiers = 0;

    void onSignal(int /*signal*/) {
      if (g_stop != nullptr) {
        *g_stop = true;
      }
    }

  } // namespace

  std::uint32_t keyboardModifiers() noexcept { return g_modifiers; }

  std::optional<std::string> WlClipboard::clipboardText() {
    process::RunOptions options;
    options.timeout = std::chrono::seconds(2);
    options.maxOutputBytes = 1U << 20U;
    const auto result = process::runSync({"wl-paste", "--no-newline", "--type", "text"}, options);
    if (!result) {
      return std::nullopt;
    }
    return result.out;
  }

  void WlClipboard::setClipboardText(std::string text) {
    if (!process::runAsync({"wl-copy", "--", text})) {
      kLog.warn("wl-copy failed; is wl-clipboard installed?");
    }
  }

  bool claimSingleInstance(const std::string& name, bool toggleRunning) {
    const char* runtime = std::getenv("XDG_RUNTIME_DIR");
    if (runtime == nullptr || runtime[0] == '\0') {
      return true;
    }
    // El descriptor queda abierto (y con el candado) mientras viva el proceso.
    const int fd = ::open((std::string(runtime) + "/" + name + ".lock").c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (fd < 0) {
      return true;
    }
    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
      char buffer[32] = {};
      const ssize_t count = ::pread(fd, buffer, sizeof(buffer) - 1, 0);
      const long pid = count > 0 ? std::strtol(buffer, nullptr, 10) : 0;
      if (pid > 1 && toggleRunning) {
        ::kill(static_cast<pid_t>(pid), SIGUSR1);
      }
      ::close(fd);
      return false;
    }
    // Antes de publicar el PID: una señal temprana espera al bucle en vez de terminar el proceso.
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGUSR1);
    pthread_sigmask(SIG_BLOCK, &mask, nullptr);
    const std::string pid = std::to_string(::getpid());
    if (::ftruncate(fd, 0) == 0) {
      (void)::pwrite(fd, pid.data(), pid.size(), 0);
    }
    return true;
  }

  // SIGUSR1 → callback en el bucle principal (signalfd), para apps residentes que otra instancia muestra u oculta.
  class ToggleSignalSource final : public PollSource {
  public:
    ToggleSignalSource(bool enabled, std::function<void()> callback) : m_callback(std::move(callback)) {
      if (!enabled) {
        return;
      }
      sigset_t mask;
      sigemptyset(&mask);
      sigaddset(&mask, SIGUSR1);
      if (pthread_sigmask(SIG_BLOCK, &mask, nullptr) == 0) {
        m_fd = signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC);
      }
    }
    ~ToggleSignalSource() override {
      if (m_fd >= 0) {
        ::close(m_fd);
      }
    }
    ToggleSignalSource(const ToggleSignalSource&) = delete;
    ToggleSignalSource& operator=(const ToggleSignalSource&) = delete;
    [[nodiscard]] int fd() const noexcept { return m_fd; }
    void dispatch(const std::vector<pollfd>& fds, std::size_t startIdx) override {
      if (m_fd < 0 || startIdx >= fds.size() || (fds[startIdx].revents & POLLIN) == 0) {
        return;
      }
      signalfd_siginfo info{};
      bool fired = false;
      while (::read(m_fd, &info, sizeof(info)) == static_cast<ssize_t>(sizeof(info))) {
        fired = true;
      }
      if (fired && m_callback) {
        m_callback();
      }
    }

  protected:
    void doAddPollFds(std::vector<pollfd>& fds) override {
      if (m_fd >= 0) {
        fds.push_back({.fd = m_fd, .events = POLLIN, .revents = 0});
      }
    }

  private:
    int m_fd = -1;
    std::function<void()> m_callback;
  };

  OkaruApp::OkaruApp(AppOptions options) : m_options(std::move(options)) {
    if (m_options.resident) {
      // Antes de crear cualquier hilo (los heredan): si no, SIGUSR1 puede caer en uno sin bloquearla y su acción por
      // defecto termina el proceso. El bucle la lee con signalfd.
      sigset_t mask;
      sigemptyset(&mask);
      sigaddset(&mask, SIGUSR1);
      pthread_sigmask(SIG_BLOCK, &mask, nullptr);
    }
  }

  OkaruApp::~OkaruApp() {
    if (m_virtualKeyboardBound) {
      m_wayland.setVirtualKeyboardService(nullptr); // m_virtualKeyboard se destruye antes que la conexión
    }
    m_sessionBusSource.reset();
    m_sessionBus.reset();
    Input::setTextClipboard(nullptr);
    m_input.setSceneRoot(nullptr);
    m_root.reset();
    m_selectPopup.reset();
    m_surface.reset();
  }

  float OkaruApp::scale() const { return std::max(0.1F, m_config.config().accessibility.uiScale); }

  void OkaruApp::applyConfig() {
    const auto& shell = m_config.config().shell;
    Style::setButtonBordersEnabled(shell.buttonBorders);
    Style::setInputBordersEnabled(shell.inputBorders);
    Style::setCardBordersEnabled(shell.cardBorders);
    Style::setRtl(i18n::Service::instance().rtl());
    m_render.setTextFontFamily(shell.fontFamily);
    m_render.setTextFontWeight(shell.fontWeight);
    m_render.setTextBaseDirection(i18n::Service::instance().rtl());
  }

  void OkaruApp::applyPalette() {
    // Sin archivo (la shell nunca corrió) queda la paleta OKARU de fábrica.
    if (const auto shared = okaru::theme::readAppsPalette()) {
      setResolvedThemeLight(shared->light);
      setPalette(okaru::theme::mapGeneratedPaletteMode(shared->tokens));
    }
  }

  int OkaruApp::run() {
    g_stop = &m_stop;
    std::signal(SIGTERM, onSignal);
    std::signal(SIGINT, onSignal);

    if (m_options.dataName != nullptr) {
      i18n::Service::instance().addCatalogDirectory(paths::appDataDir(m_options.dataName) / "translations");
    }
    i18n::Service::instance().init(m_config.config().shell.lang);
    if (!m_wayland.connect() || !m_wayland.hasXdgShell()) {
      kLog.error("cannot connect to the Wayland display");
      return 1;
    }
    m_drop.attach(m_wayland.display(), m_wayland.seat());
    m_glShared.initialize(m_wayland.display(), m_config.config().shell.sharedGlContext);
    m_render.initialize(m_glShared);
    applyConfig();
    applyPalette();
    Input::setTextClipboard(&m_clipboard);
    // Mismas teclas de validar/cancelar/navegar que la shell, según la config del usuario.
    for (const auto action :
         {KeybindAction::Validate, KeybindAction::Cancel, KeybindAction::Left, KeybindAction::Right, KeybindAction::Up,
          KeybindAction::Down, KeybindAction::TabNext, KeybindAction::TabPrevious, KeybindAction::Copy,
          KeybindAction::Save, KeybindAction::Delete}) {
      KeybindMatcher::setMatcher(action, [this, action](std::uint32_t sym, std::uint32_t modifiers) {
        return m_config.matchesKeybind(action, sym, modifiers);
      });
    }
    Input::setValidateKeyMatcher([this](std::uint32_t sym, std::uint32_t modifiers) {
      return m_config.matchesKeybind(KeybindAction::Validate, sym, modifiers);
    });

    m_config.addReloadCallback([this] {
      i18n::Service::instance().setLanguage(m_config.config().shell.lang);
      applyConfig();
      if (m_onReload) {
        m_onReload();
      }
      requestRebuild();
    });
    std::error_code ec;
    std::filesystem::create_directories(okaru::theme::appsPalettePath().parent_path(), ec);
    // La shell reemplaza el archivo con rename: se vigila la carpeta y se espera la escritura completa.
    m_fileWatcher.watch(
        okaru::theme::appsPalettePath(),
        [this] {
          applyPalette();
          if (m_onReload) {
            m_onReload();
          }
          requestRebuild();
        },
        FileWatcher::WatchTrigger::WriteCompleted
    );

    m_wayland.setPointerEventCallback([this](const PointerEvent& event) { onPointer(event); });
    m_wayland.setKeyboardEventCallback([this](const KeyboardEvent& event) { onKey(event); });
    m_wayland.setKeyboardModifiersCallback([](std::uint32_t modifiers) { g_modifiers = modifiers; });

    if (!(m_options.resident && m_options.startHidden) && !createSurface()) {
      return 1;
    }

    DeferredCallPollSource deferred;
    TimerPollSource timers;
    KeyRepeatPollSource keyRepeat(m_wayland);
    ConfigPollSource configSource(m_config);
    FileWatchPollSource fileWatch(m_fileWatcher);
    ToggleSignalSource toggleSignal(m_options.resident, [this] {
      if (m_toggle) {
        m_toggle();
      }
    });

    MainLoop loop(
        m_wayland, m_stop,
        [this] {
          if (m_onClose && m_surface != nullptr) {
            m_render.makeCurrent(m_surface->renderTarget());
            m_onClose();
          }
          m_pasteTimer.stop();
          destroySurface();
        },
        [&] {
          std::vector<PollSource*> sources{&deferred, &timers, &keyRepeat, &configSource, &fileWatch};
          if (toggleSignal.fd() >= 0) {
            sources.push_back(&toggleSignal);
          }
          if (m_sessionBusSource != nullptr) {
            sources.push_back(m_sessionBusSource.get());
          }
          sources.insert(sources.end(), m_extraSources.begin(), m_extraSources.end());
          return sources;
        }
    );
    loop.run();
    if (m_pasteOnExit.has_value()) {
      pasteIntoFocusedWindow(*m_pasteOnExit);
    }
    return 0;
  }

  bool OkaruApp::createSurface() {
    const float s = scale();
    const auto closed = [this] {
      if (!m_closeRequest || m_closeRequest()) {
        quit();
      }
    };
    const auto width = static_cast<std::uint32_t>(std::lround(m_options.width * s));
    const auto height = static_cast<std::uint32_t>(std::lround(m_options.height * s));
    if (m_options.layer) {
      // Sin anclas: el compositor la centra en la pantalla con el foco. A pantalla completa: los cuatro bordes.
      const bool full = m_options.fullscreen;
      auto layer = std::make_unique<LayerSurface>(
          m_wayland, LayerSurfaceConfig{
                         .nameSpace = std::string("okaru-") + (m_options.dataName != nullptr ? m_options.dataName : "app"),
                         .layer = LayerShellLayer::Overlay,
                         .anchor = full ? LayerShellAnchor::Top | LayerShellAnchor::Bottom | LayerShellAnchor::Left
                                 | LayerShellAnchor::Right
                                        : 0U,
                         .width = full ? 0U : width,
                         .height = full ? 0U : height,
                         .exclusiveZone = -1,
                         .keyboard = full ? LayerShellKeyboard::Exclusive : LayerShellKeyboard::OnDemand,
                     }
      );
      layer->setClosedCallback(closed);
      m_layer = layer.get();
      m_surface = std::move(layer);
    } else {
      auto toplevel = std::make_unique<ToplevelSurface>(m_wayland);
      toplevel->setClosedCallback(closed);
      m_toplevel = toplevel.get();
      m_surface = std::move(toplevel);
    }
    m_surface->setRenderContext(&m_render);
    m_surface->setAnimationManager(&m_animations);
    m_surface->setConfigureCallback([this](std::uint32_t w, std::uint32_t h) {
      if (m_backdropBlur) {
        m_surface->setBlurRegion({{.width = static_cast<int>(w), .height = static_cast<int>(h)}});
      }
      m_surface->requestLayout();
    });
    m_surface->setPrepareFrameCallback([this](bool needsUpdate, bool needsLayout) {
      prepareFrame(needsUpdate, needsLayout);
    });
    if (m_options.layer && m_options.fullscreen) {
      // La pantalla de la capa principal la elige el compositor: las demás se cubren al saber cuál es.
      m_surface->setOutputChangedCallback([this](wl_output* output) {
        if (output == nullptr) {
          return;
        }
        if (const WaylandOutput* out = m_wayland.findOutputByWl(output); out != nullptr) {
          m_mainOutput = out->connectorName;
        }
        if (m_options.backdropOtherOutputs && m_backdrops.empty()) {
          createBackdrops(output);
        }
      });
    }
    m_surface->setUpdateCallback([] {});
    const ToplevelSurfaceConfig surfaceConfig{
        .width = width,
        .height = height,
        .minWidth = static_cast<std::uint32_t>(std::lround(m_options.minWidth * s)),
        .minHeight = static_cast<std::uint32_t>(std::lround(m_options.minHeight * s)),
        .title = m_options.title.empty() ? i18n::tr(m_options.titleKey) : m_options.title,
        .appId = m_options.appId,
    };
    // Capa sin pantalla (nullptr): el compositor la pone en la que tiene el foco. LayerSurface::initialize() sin
    // argumentos tomaría la primera de la lista (la de la izquierda), no la que se está usando.
    if (!(m_layer != nullptr ? m_layer->initialize(nullptr) : m_toplevel->initialize(nullptr, surfaceConfig))) {
      kLog.error("cannot create the window");
      m_layer = nullptr;
      m_toplevel = nullptr;
      m_surface.reset();
      return false;
    }
    m_selectPopup = std::make_unique<SelectDropdownPopup>(m_wayland, m_render);
    m_selectPopup->setShadowConfig(m_config.config().shell.shadow);
    if (m_layer != nullptr) {
      m_selectPopup->setParent(m_layer->layerSurface(), m_surface->wlSurface(), nullptr);
    } else {
      m_selectPopup->setParent(m_toplevel->xdgSurface(), m_surface->wlSurface(), nullptr);
    }
    m_rebuild = true;
    return true;

  }

  void OkaruApp::destroySurface() {
    m_backdrops.clear();
    m_mainOutput.clear();
    m_input.setSceneRoot(nullptr);
    m_root.reset(); // la escena se vuelve a construir al mostrarse
    m_selectPopup.reset();
    m_toplevel = nullptr;
    m_layer = nullptr;
    m_surface.reset();
  }

  void OkaruApp::hide() {
    if (!m_options.resident) {
      quit();
      return;
    }
    // Diferido: puede llamarse desde un evento o un cuadro de la propia superficie.
    DeferredCall::callLater([this] {
      if (m_surface != nullptr) {
        m_render.makeCurrent(m_surface->renderTarget());
        destroySurface();
        wl_display_flush(m_wayland.display());
      }
    });
  }

  void OkaruApp::show() {
    if (m_surface == nullptr && !createSurface()) {
      quit();
    }
  }

  void OkaruApp::pasteIntoFocusedWindow(bool isImage) {
    // La ventana ya se destruyó: el compositor devuelve el foco a la anterior y wl-copy toma la selección.
    wl_display_roundtrip(m_wayland.display());
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    sendPaste(isImage);
    wl_display_roundtrip(m_wayland.display());
  }

  void OkaruApp::sendPaste(bool isImage) {
    if (!m_virtualKeyboardBound) {
      m_wayland.setVirtualKeyboardService(&m_virtualKeyboard);
      m_virtualKeyboardBound = true;
    }
    ClipboardAutoPasteMode mode = m_config.config().shell.launcher.autoPaste;
    if (mode == ClipboardAutoPasteMode::Off) {
      mode = ClipboardAutoPasteMode::Auto;
    }
    (void)clipboard_paste::pasteEntry(isImage, mode, m_virtualKeyboard);
  }

  void OkaruApp::pasteKeepOpen(bool isImage) {
    if (m_layer == nullptr) {
      quitAndPaste(isImage);
      return;
    }
    // Sin teclado, el compositor lo devuelve a la ventana anterior. El roundtrip asegura que ya procesó el cambio;
    // el margen corto cubre a wl-copy (toma la selección en ~1 ms) y al cliente que recibe el foco.
    m_layer->setKeyboardInteractivity(LayerShellKeyboard::None);
    wl_display_roundtrip(m_wayland.display());
    m_pasteTimer.start(std::chrono::milliseconds(40), [this, isImage] { sendPaste(isImage); });
  }

  void OkaruApp::quit() { m_stop = true; }

  void OkaruApp::quitAndPaste(bool isImage) {
    m_pasteOnExit = isImage;
    quit();
  }

  bool OkaruApp::startDrag(
      std::vector<std::string> uris, unsigned serial, const DragIcon& icon, FileDrop::PrepareFn prepare
  ) {
    return m_surface != nullptr
        && m_drop.startDrag(m_surface->wlSurface(), serial, std::move(uris), icon, std::move(prepare));
  }

  void OkaruApp::setFullscreen(bool fullscreen) {
    m_fullscreen = fullscreen;
    if (m_toplevel != nullptr) {
      m_toplevel->setFullscreen(fullscreen);
    }
  }

  void OkaruApp::setBackdropBlur(bool enabled) {
    m_backdropBlur = enabled;
    if (m_surface == nullptr || m_surface->width() == 0 || m_surface->height() == 0) {
      return; // se aplica en el primer configure
    }
    const auto apply = [enabled](Surface& surface) {
      if (surface.width() == 0 || surface.height() == 0) {
        return;
      }
      if (enabled) {
        surface.setBlurRegion({{.width = static_cast<int>(surface.width()), .height = static_cast<int>(surface.height())}});
      } else {
        surface.clearBlurRegion();
      }
      surface.requestRedraw();
    };
    apply(*m_surface);
    for (auto& backdrop : m_backdrops) {
      apply(*backdrop->surface);
    }
  }

  void OkaruApp::setBackdropVeil(const ColorSpec& color) {
    if (m_backdropVeil == color) {
      return;
    }
    m_backdropVeil = color;
    for (auto& backdrop : m_backdrops) {
      if (backdrop->veil != nullptr) {
        backdrop->veil->setFill(color);
        backdrop->surface->requestRedraw();
      }
    }
  }

  void OkaruApp::createBackdrops(wl_output* mainOutput) {
    for (const auto& out : m_wayland.outputs()) {
      if (!out.done || out.output == nullptr || out.output == mainOutput) {
        continue;
      }
      auto backdrop = std::make_unique<Backdrop>();
      Backdrop* raw = backdrop.get();
      backdrop->surface = std::make_unique<LayerSurface>(
          m_wayland, LayerSurfaceConfig{
                         .nameSpace = std::string("okaru-") + (m_options.dataName != nullptr ? m_options.dataName : "app")
                             + "-backdrop",
                         .layer = LayerShellLayer::Overlay,
                         .anchor = LayerShellAnchor::Top | LayerShellAnchor::Bottom | LayerShellAnchor::Left
                             | LayerShellAnchor::Right,
                         .exclusiveZone = -1,
                         .keyboard = LayerShellKeyboard::None,
                     }
      );
      raw->surface->setRenderContext(&m_render);
      raw->surface->setConfigureCallback([this, raw](std::uint32_t w, std::uint32_t h) {
        if (m_backdropBlur) {
          raw->surface->setBlurRegion({{.width = static_cast<int>(w), .height = static_cast<int>(h)}});
        }
        raw->surface->requestLayout();
      });
      raw->surface->setPrepareFrameCallback([this, raw](bool, bool) { prepareBackdrop(*raw); });
      if (!raw->surface->initialize(out.output)) {
        kLog.warn("cannot cover output {}", out.connectorName);
        continue;
      }
      m_backdrops.push_back(std::move(backdrop));
    }
  }

  void OkaruApp::prepareBackdrop(Backdrop& backdrop) {
    LayerSurface& surface = *backdrop.surface;
    if (surface.width() == 0 || surface.height() == 0) {
      return;
    }
    m_render.makeCurrent(surface.renderTarget());
    Renderer& renderer = surface.renderTarget().renderer();
    UiPhaseScope layoutPhase(UiPhase::Layout);
    const auto w = static_cast<float>(surface.width());
    const auto h = static_cast<float>(surface.height());
    if (backdrop.root == nullptr) {
      backdrop.root = std::make_unique<Node>();
      auto veil = std::make_unique<Box>();
      backdrop.veil = veil.get();
      backdrop.veil->setFill(m_backdropVeil.value_or(clearColorSpec()));
      backdrop.root->addChild(std::move(veil));
      surface.setSceneRoot(backdrop.root.get());
    }
    backdrop.root->setSize(w, h);
    backdrop.veil->setSize(w, h);
    backdrop.root->layout(renderer);
  }

  SessionBus* OkaruApp::sessionBus() {
    if (m_sessionBus == nullptr) {
      try {
        m_sessionBus = std::make_unique<SessionBus>();
        m_sessionBusSource = std::make_unique<SessionBusPollSource>(*m_sessionBus);
      } catch (const std::exception& e) {
        kLog.warn("no session bus: {}", e.what());
        return nullptr;
      }
    }
    return m_sessionBus.get();
  }

  void OkaruApp::requestFrame() {
    if (m_surface != nullptr) {
      m_surface->requestUpdateOnly();
      m_surface->requestRedraw();
    }
  }

  wl_display* OkaruApp::wlDisplay() const noexcept { return m_wayland.display(); }

  float OkaruApp::bufferScale() const { return m_surface != nullptr ? m_surface->effectiveBufferScale() : 1.0F; }

  Renderer* OkaruApp::renderer() { return m_surface != nullptr ? &m_surface->renderTarget().renderer() : nullptr; }

  void OkaruApp::requestRebuild() {
    m_rebuild = true;
    if (m_surface != nullptr) {
      m_surface->requestLayout();
    }
  }

  void OkaruApp::invalidate() {
    if (m_root == nullptr || m_surface == nullptr) {
      return;
    }
    if (m_root->layoutDirty()) {
      m_surface->requestLayout();
    } else if (m_root->paintDirty()) {
      m_surface->requestRedraw();
    }
  }

  void OkaruApp::focus(InputArea* area) {
    m_input.setFocus(area);
    invalidate();
  }

  void OkaruApp::prepareFrame(bool /*needsUpdate*/, bool needsLayout) {
    if (m_surface == nullptr || m_surface->width() == 0 || m_surface->height() == 0) {
      return;
    }
    m_render.makeCurrent(m_surface->renderTarget());
    Renderer& renderer = m_surface->renderTarget().renderer();
    const auto w = static_cast<float>(m_surface->width());
    const auto h = static_cast<float>(m_surface->height());

    // El estado de cada app vive fuera de los controles: un cambio de tamaño reconstruye la escena entera.
    if (m_rebuild || m_root == nullptr || m_root->width() != w || m_root->height() != h) {
      UiPhaseScope layoutPhase(UiPhase::Layout);
      m_rebuild = false;
      m_input.stashTabFocus();
      m_input.setSceneRoot(nullptr);
      m_dragNode = nullptr;
      m_passiveNode = nullptr;
      if (m_selectPopup != nullptr) {
        m_selectPopup->closeSelectDropdown();
      }
      m_root = m_build ? m_build(w, h, scale()) : std::make_unique<Node>();
      m_root->setSize(w, h);
      m_root->setPopupContext(m_selectPopup.get());
      m_root->setAnimationManager(&m_animations);
      m_root->layout(renderer);
      m_input.setCursorShapeCallback([this](std::uint32_t serial, std::uint32_t shape) {
        m_wayland.setCursorShape(serial, shape);
      });
      m_input.setSceneRoot(m_root.get());
      m_input.restoreStashedTabFocus();
      m_surface->setSceneRoot(m_root.get());
      if (m_afterBuild) {
        m_afterBuild();
      }
    } else if (needsLayout || m_root->layoutDirty()) {
      UiPhaseScope layoutPhase(UiPhase::Layout);
      m_root->layout(renderer);
    }
    if (m_beforeRender) {
      m_beforeRender(renderer);
    }
  }

  bool OkaruApp::dragRegionContains(float x, float y) const { return nodeContains(m_dragNode, x, y); }

  bool OkaruApp::nodeContains(const Node* node, float x, float y) {
    if (node == nullptr) {
      return false;
    }
    float left = 0.0F;
    float top = 0.0F;
    float right = 0.0F;
    float bottom = 0.0F;
    Node::transformedBounds(node, left, top, right, bottom);
    return x >= left && x < right && y >= top && y < bottom;
  }

  void OkaruApp::onPointer(const PointerEvent& event) {
    if (m_surface == nullptr) {
      return;
    }
    if (event.surface != nullptr && !m_backdrops.empty()
        && std::ranges::any_of(m_backdrops, [&](const auto& b) { return b->surface->wlSurface() == event.surface; })) {
      if (event.type == PointerEvent::Type::Button && event.pressed && m_backdropClick) {
        m_backdropClick();
      }
      return;
    }
    if (m_selectPopup != nullptr && m_selectPopup->isSelectDropdownOpen()) {
      if (m_selectPopup->onPointerEvent(event)) {
        return;
      }
      if (event.type == PointerEvent::Type::Button && event.pressed) {
        m_selectPopup->closeSelectDropdown();
        return;
      }
    }
    const bool onThis = event.surface != nullptr && event.surface == m_surface->wlSurface();
    const auto x = static_cast<float>(event.sx);
    const auto y = static_cast<float>(event.sy);
    switch (event.type) {
    case PointerEvent::Type::Enter:
      if (onThis) {
        m_pointerInside = true;
        m_input.pointerEnter(x, y, event.serial);
        if (m_pointerPresence) {
          m_pointerPresence(true);
        }
      }
      break;
    case PointerEvent::Type::Leave:
      if (onThis) {
        m_pointerInside = false;
        m_input.pointerLeave();
        if (m_pointerPresence) {
          m_pointerPresence(false);
        }
      }
      break;
    case PointerEvent::Type::Motion:
      if (m_pointerInside) {
        m_input.pointerMotion(x, y, m_wayland.lastInputSerial());
      }
      break;
    case PointerEvent::Type::Button:
      if (m_pointerInside) {
        m_input.pointerMotion(x, y, event.serial);
        if (m_toplevel != nullptr && event.pressed && event.button == BTN_LEFT && m_input.hoveredArea() == nullptr
            && dragRegionContains(x, y)) {
          m_toplevel->beginMove(event.serial);
          break;
        }
        // Tras pegar sin cerrar, un clic fuera de la zona pasiva (buscador, pestañas) retoma el teclado.
        if (m_layer != nullptr && event.pressed && m_layer->keyboardInteractivity() == LayerShellKeyboard::None
            && !nodeContains(m_passiveNode, x, y)) {
          m_layer->setKeyboardInteractivity(LayerShellKeyboard::OnDemand);
        }
        m_input.pointerButton(x, y, event.button, event.pressed, event.serial, event.time, event.touch);
      }
      break;
    case PointerEvent::Type::Axis:
      if (m_pointerInside) {
        // Shift + rueda desplaza en horizontal, como en GTK/Qt.
        const bool sideways = event.axis == WL_POINTER_AXIS_VERTICAL_SCROLL && (g_modifiers & KeyMod::Shift) != 0;
        m_input.pointerAxis(
            x, y, sideways ? WL_POINTER_AXIS_HORIZONTAL_SCROLL : event.axis, event.axisSource, event.axisValue, event.axisDiscrete, event.axisValue120, event.axisLines
        );
      }
      break;
    }
    invalidate();
  }

  void OkaruApp::onKey(const KeyboardEvent& event) {
    if (m_selectPopup != nullptr && m_selectPopup->isSelectDropdownOpen()) {
      m_selectPopup->onKeyboardEvent(event);
      return;
    }
    if (m_keyHandler && m_keyHandler(event)) {
      invalidate();
      return;
    }
    m_input.keyEvent(event.sym, event.utf32, event.modifiers, event.pressed, event.preedit);
    invalidate();
  }

} // namespace okaru::apps
