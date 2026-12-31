#include "apps/common/file_drop.h"

#include "apps/common/portal_file_chooser.h"
#include "core/deferred_call.h"
#include "core/log.h"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <sys/mman.h>
#include <thread>
#include <unistd.h>
#include <wayland-client.h>

namespace okaru::apps {

  namespace {

    constexpr Logger kLog("drop");
    constexpr const char* kUriList = "text/uri-list";
    // El origen puede estar extrayendo lo que se arrastra (okaru-archive): se lee en un hilo y se espera de sobra.
    constexpr int kReadTimeoutMs = 10 * 60 * 1000;

    FileDrop* self(void* data) { return static_cast<FileDrop*>(data); }

    void writeUris(const std::vector<std::string>& uris, const std::string& mime, int fd) {
      std::string data;
      const bool plain = mime != kUriList;
      for (const auto& uri : uris) {
        if (plain) {
          // Texto: rutas locales entre comillas simples si hace falta (pegar en una terminal).
          std::string path = uri.starts_with("file://") ? pathFromFileUri(uri) : uri;
          data += (data.empty() ? "" : " ")
              + (path.find_first_of(" '\"()&;") != std::string::npos ? "'" + path + "'" : path);
        } else {
          data += uri + "\r\n";
        }
      }
      std::size_t written = 0;
      while (written < data.size()) {
        const ssize_t n = ::write(fd, data.data() + written, data.size() - written);
        if (n < 0 && errno == EINTR) {
          continue;
        }
        if (n <= 0) {
          break;
        }
        written += static_cast<std::size_t>(n);
      }
      ::close(fd);
    }

    void onGlobal(void* data, wl_registry* registry, std::uint32_t name, const char* interface, std::uint32_t version) {
      if (std::strcmp(interface, wl_data_device_manager_interface.name) == 0) {
        const auto bindVersion = std::min<std::uint32_t>(version, 3);
        self(data)->onBind(
            static_cast<wl_data_device_manager*>(
                wl_registry_bind(registry, name, &wl_data_device_manager_interface, bindVersion)
            ),
            bindVersion
        );
      } else if (std::strcmp(interface, wl_compositor_interface.name) == 0) {
        // Versión 4 como mucho: desde la 5, attach con desplazamiento (el punto caliente del icono) es un error.
        self(data)->onBindIconGlobals(
            static_cast<wl_compositor*>(
                wl_registry_bind(registry, name, &wl_compositor_interface, std::min<std::uint32_t>(version, 4))
            ),
            nullptr
        );
      } else if (std::strcmp(interface, wl_shm_interface.name) == 0) {
        self(data)->onBindIconGlobals(
            nullptr, static_cast<wl_shm*>(wl_registry_bind(registry, name, &wl_shm_interface, 1))
        );
      }
    }

    void onGlobalRemove(void* /*data*/, wl_registry* /*registry*/, std::uint32_t /*name*/) {}

    const wl_registry_listener kRegistryListener = {.global = onGlobal, .global_remove = onGlobalRemove};

    const wl_data_offer_listener kOfferListener = {
        .offer = [](void* data, wl_data_offer* offer, const char* mime) { self(data)->onOfferMime(offer, mime); },
        .source_actions = [](void*, wl_data_offer*, std::uint32_t) {},
        .action = [](void*, wl_data_offer*, std::uint32_t) {},
    };

    const wl_data_device_listener kDeviceListener = {
        .data_offer = [](void* data, wl_data_device*, wl_data_offer* offer) { self(data)->onOffer(offer); },
        .enter =
            [](void* data, wl_data_device*, std::uint32_t serial, wl_surface* surface, wl_fixed_t x, wl_fixed_t y,
               wl_data_offer* offer) {
              self(data)->onEnter(
                  serial, surface, offer, static_cast<float>(wl_fixed_to_double(x)),
                  static_cast<float>(wl_fixed_to_double(y))
              );
            },
        .leave = [](void* data, wl_data_device*) { self(data)->onLeave(); },
        .motion =
            [](void* data, wl_data_device*, std::uint32_t, wl_fixed_t x, wl_fixed_t y) {
              self(data)->onMotionAt(
                  static_cast<float>(wl_fixed_to_double(x)), static_cast<float>(wl_fixed_to_double(y))
              );
            },
        .drop = [](void* data, wl_data_device*) { self(data)->onDrop(); },
        .selection = [](void* data, wl_data_device*, wl_data_offer* offer) { self(data)->onSelection(offer); },
    };

    const wl_data_source_listener kSourceListener = {
        .target = [](void*, wl_data_source*, const char*) {},
        .send = [](void* data, wl_data_source*, const char* mime,
                   std::int32_t fd) { self(data)->onSourceSend(mime, fd); },
        .cancelled = [](void* data, wl_data_source*) { self(data)->onSourceDone(); },
        .dnd_drop_performed = [](void*, wl_data_source*) {},
        .dnd_finished = [](void* data, wl_data_source*) { self(data)->onSourceDone(); },
        .action = [](void*, wl_data_source*, std::uint32_t) {},
    };

    // shortcut: lectura bloqueante con tope de 2 s; basta para listas de rutas. Pasar al bucle si llega a trabarse.
    std::string readAll(int fd) {
      std::string out;
      char buffer[4096];
      pollfd pfd{.fd = fd, .events = POLLIN, .revents = 0};
      while (::poll(&pfd, 1, kReadTimeoutMs) > 0) {
        const ssize_t n = ::read(fd, buffer, sizeof(buffer));
        if (n < 0 && errno == EINTR) {
          continue;
        }
        if (n <= 0) {
          break;
        }
        out.append(buffer, static_cast<std::size_t>(n));
      }
      return out;
    }

  } // namespace

  std::vector<std::string> parseUriList(std::string_view list) {
    std::vector<std::string> paths;
    while (!list.empty()) {
      const auto end = list.find('\n');
      std::string_view line = list.substr(0, end);
      list = end == std::string_view::npos ? std::string_view{} : list.substr(end + 1);
      while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
        line.remove_suffix(1);
      }
      if (line.empty() || line.front() == '#') {
        continue;
      }
      if (line.starts_with("file://")) {
        if (auto path = pathFromFileUri(line); !path.empty()) {
          paths.push_back(std::move(path));
        }
      } else {
        paths.emplace_back(line);
      }
    }
    return paths;
  }

  FileDrop::~FileDrop() {
    onLeave();
    onSourceDone();
    for (auto* offer : m_uriOffers) {
      wl_data_offer_destroy(offer);
    }
    if (m_device != nullptr) {
      m_version >= 2 ? wl_data_device_release(m_device) : wl_data_device_destroy(m_device);
    }
    if (m_manager != nullptr) {
      wl_data_device_manager_destroy(m_manager);
    }
  }

  void FileDrop::attach(wl_display* display, wl_seat* seat) {
    m_display = display;
    if (display == nullptr || seat == nullptr) {
      return;
    }
    wl_registry* registry = wl_display_get_registry(display);
    wl_registry_add_listener(registry, &kRegistryListener, this);
    wl_display_roundtrip(display);
    wl_registry_destroy(registry);
    if (m_manager == nullptr) {
      kLog.warn("no wl_data_device_manager: dropping files is disabled");
      return;
    }
    m_device = wl_data_device_manager_get_data_device(m_manager, seat);
    wl_data_device_add_listener(m_device, &kDeviceListener, this);
  }

  void FileDrop::onBind(wl_data_device_manager* manager, unsigned version) {
    m_manager = manager;
    m_version = version;
  }

  void FileDrop::onOffer(wl_data_offer* offer) { wl_data_offer_add_listener(offer, &kOfferListener, this); }

  void FileDrop::onOfferMime(wl_data_offer* offer, const char* mime) {
    if (std::strcmp(mime, kUriList) == 0) {
      m_uriOffers.insert(offer);
    }
  }

  void FileDrop::onEnter(unsigned serial, wl_surface* surface, wl_data_offer* offer, float x, float y) {
    onLeave();
    m_surface = surface;
    m_dragOffer = offer;
    if (offer == nullptr) {
      return;
    }
    const bool accepted = m_uriOffers.contains(offer) && (!m_accept || m_accept(surface));
    wl_data_offer_accept(offer, serial, accepted ? kUriList : nullptr);
    if (m_version >= 3) {
      // Copiar o mover: lo decide la app al soltar (mismo disco, teclas); para el compositor basta aceptar.
      const std::uint32_t actions =
          accepted ? WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY | WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE : 0;
      wl_data_offer_set_actions(offer, actions, accepted ? WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY : 0);
    }
    if (accepted) {
      onMotionAt(x, y);
    }
  }

  void FileDrop::onMotionAt(float x, float y) {
    m_lastX = x;
    m_lastY = y;
    if (m_onMotion) {
      m_onMotion(x, y);
    }
  }

  void FileDrop::onLeave() {
    if (m_dragOffer != nullptr) {
      dropOffer(m_dragOffer);
      m_dragOffer = nullptr;
      if (m_onMotion) {
        m_onMotion(-1.0F, -1.0F);
      }
    }
  }

  bool FileDrop::startDrag(
      wl_surface* origin, unsigned serial, std::vector<std::string> uris, const DragIcon& icon, PrepareFn prepare
  ) {
    if (m_manager == nullptr || m_device == nullptr || origin == nullptr || uris.empty()) {
      return false;
    }
    if (m_source != nullptr) {
      wl_data_source_destroy(m_source);
    }
    m_dragUris = std::move(uris);
    m_prepare = std::move(prepare);
    m_pending = nullptr;
    m_source = wl_data_device_manager_create_data_source(m_manager);
    wl_data_source_add_listener(m_source, &kSourceListener, this);
    wl_data_source_offer(m_source, kUriList);
    wl_data_source_offer(m_source, "text/plain;charset=utf-8"); // terminales y campos de texto: las rutas
    if (m_version >= 3) {
      wl_data_source_set_actions(
          m_source, WL_DATA_DEVICE_MANAGER_DND_ACTION_COPY | WL_DATA_DEVICE_MANAGER_DND_ACTION_MOVE
      );
    }
    destroyIconSurface();
    wl_surface* iconSurface = createIconSurface(icon);
    wl_data_device_start_drag(m_device, m_source, origin, iconSurface, serial);
    if (iconSurface != nullptr) {
      wl_surface_attach(iconSurface, m_iconBuffer, -icon.hotspotX, -icon.hotspotY);
      wl_surface_damage(iconSurface, 0, 0, icon.width, icon.height);
      wl_surface_commit(iconSurface);
    }
    wl_display_flush(m_display);
    return true;
  }

  void FileDrop::onBindIconGlobals(wl_compositor* compositor, wl_shm* shm) {
    if (compositor != nullptr) {
      m_compositor = compositor;
    }
    if (shm != nullptr) {
      m_shm = shm;
    }
  }

  wl_surface* FileDrop::createIconSurface(const DragIcon& icon) {
    const std::size_t count = static_cast<std::size_t>(icon.width) * static_cast<std::size_t>(icon.height);
    if (m_compositor == nullptr || m_shm == nullptr || count == 0 || icon.pixels.size() != count) {
      return nullptr;
    }
    const std::size_t bytes = count * 4;
    const int fd = ::memfd_create("okaru-drag-icon", MFD_CLOEXEC);
    if (fd < 0) {
      return nullptr;
    }
    void* data = MAP_FAILED;
    if (::ftruncate(fd, static_cast<off_t>(bytes)) == 0) {
      data = ::mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    }
    if (data == MAP_FAILED) {
      ::close(fd);
      return nullptr;
    }
    std::memcpy(data, icon.pixels.data(), bytes);
    ::munmap(data, bytes);
    wl_shm_pool* pool = wl_shm_create_pool(m_shm, fd, static_cast<std::int32_t>(bytes));
    m_iconBuffer = wl_shm_pool_create_buffer(pool, 0, icon.width, icon.height, icon.width * 4, WL_SHM_FORMAT_ARGB8888);
    wl_shm_pool_destroy(pool);
    ::close(fd);
    m_iconSurface = wl_compositor_create_surface(m_compositor);
    return m_iconSurface;
  }

  void FileDrop::destroyIconSurface() {
    if (m_iconSurface != nullptr) {
      wl_surface_destroy(m_iconSurface);
      m_iconSurface = nullptr;
    }
    if (m_iconBuffer != nullptr) {
      wl_buffer_destroy(m_iconBuffer);
      m_iconBuffer = nullptr;
    }
  }

  void FileDrop::onSourceSend(const char* mime, int fd) {
    if (m_prepare) {
      // La app prepara en segundo plano; las respuestas esperan a `ready` (también si el arrastre ya terminó).
      m_pending = std::make_shared<PendingSend>(PendingSend{.uris = m_dragUris});
      auto prepare = std::move(m_prepare);
      m_prepare = nullptr;
      m_pending->sends.emplace_back(mime, fd);
      prepare([pending = m_pending](bool ok) {
        pending->ready = true;
        if (!ok) {
          pending->uris.clear();
        }
        for (const auto& [type, out] : pending->sends) {
          writeUris(pending->uris, type, out);
        }
        pending->sends.clear();
      });
      return;
    }
    if (m_pending && !m_pending->ready) {
      m_pending->sends.emplace_back(mime, fd);
      return;
    }
    writeUris(m_pending ? m_pending->uris : m_dragUris, mime, fd);
  }

  void FileDrop::onSourceDone() {
    if (m_source != nullptr) {
      wl_data_source_destroy(m_source);
      m_source = nullptr;
    }
    destroyIconSurface();
    m_dragUris.clear();
    m_prepare = nullptr;
  }

  void FileDrop::onDrop() {
    wl_data_offer* offer = m_dragOffer;
    m_dragOffer = nullptr;
    if (offer == nullptr) {
      return;
    }
    DropFn claimed = m_onClaim ? m_onClaim() : DropFn{};
    std::vector<std::string> paths;
    const bool own = m_source != nullptr;
    int fds[2];
    if (own) {
      // Arrastre nuestro: leer la oferta por la tubería bloquearía este mismo hilo (que es el que la escribe).
      paths = m_dragUris;
      if (m_version >= 3) {
        wl_data_offer_finish(offer);
      }
    } else if (m_uriOffers.contains(offer) && ::pipe2(fds, O_CLOEXEC) == 0) {
      wl_data_offer_receive(offer, kUriList, fds[1]);
      ::close(fds[1]);
      wl_display_flush(m_display);
      if (m_onMotion) {
        m_onMotion(-1.0F, -1.0F);
      }
      // El arrastre se da por terminado ya: mientras sigue abierto, el compositor no entrega el puntero a nadie
      // (ni clics ni hover). Los datos llegan aparte por la tubería.
      if (m_version >= 3) {
        wl_data_offer_finish(offer);
      }
      dropOffer(offer);
      // En un hilo: el origen puede tardar (okaru-archive extrae antes de responder) y la ventana no se congela.
      std::thread([this, alive = std::weak_ptr<int>(m_alive), fd = fds[0], x = m_lastX, y = m_lastY,
                   claimed = std::move(claimed)] {
        std::vector<std::string> read = parseUriList(readAll(fd));
        ::close(fd);
        DeferredCall::callLater([this, alive, read = std::move(read), x, y, claimed] mutable {
          if (!alive.expired()) {
            deliver(std::move(read), x, y, false, claimed);
          }
        });
      }).detach();
      return;
    }
    dropOffer(offer);
    if (m_onMotion) {
      m_onMotion(-1.0F, -1.0F);
    }
    // Fuera del despacho de Wayland: abrir puede reconstruir la escena o abrir diálogos.
    DeferredCall::callLater([this, alive = std::weak_ptr<int>(m_alive), paths = std::move(paths), x = m_lastX,
                             y = m_lastY, own, claimed = std::move(claimed)] mutable {
      if (!alive.expired()) {
        deliver(std::move(paths), x, y, own, claimed);
      }
    });
  }

  void FileDrop::deliver(std::vector<std::string> paths, float x, float y, bool own, const DropFn& claimed) {
    if (paths.empty()) {
      return;
    }
    if (claimed) {
      claimed(std::move(paths));
    } else if (m_onDropAt) {
      // Las propias van como URI (no rutas): así sirven también las de gvfs (smb://, sftp://…).
      m_onDropAt(std::move(paths), x, y, own);
    } else if (m_onDrop) {
      m_onDrop(std::move(paths));
    }
  }

  void FileDrop::onSelection(wl_data_offer* offer) {
    // El portapapeles va por wl-clipboard: la oferta de la selección no se usa.
    if (offer != nullptr) {
      dropOffer(offer);
    }
  }

  void FileDrop::dropOffer(wl_data_offer* offer) {
    m_uriOffers.erase(offer);
    wl_data_offer_destroy(offer);
  }

} // namespace okaru::apps
