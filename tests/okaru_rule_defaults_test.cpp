// OKARU: reglas de ventana de fábrica nuevas para quien solo actualiza.
#include "system/okaru_rule_defaults.h"

#include <cstdlib>
#include <print>
#include <string>

using namespace okaru::rule_defaults;

namespace {
  bool g_ok = true;

  void expectEq(const std::string& got, const std::string& want, const char* message) {
    if (got != want) {
      std::println(stderr, "okaru_rule_defaults_test: {}\n--- salió\n{}\n--- esperado\n{}", message, got, want);
      g_ok = false;
    }
  }

  std::string lua(const char* cls, const char* rest) {
    return std::string("hl.window_rule({ match = { class = \"") + cls + "\" }, " + rest + " })\n";
  }
  std::string kdl(const char* id, const char* rest) {
    return std::string("window-rule {\n    match app-id=\"") + id + "\"\n    " + rest + "\n}\n";
  }
} // namespace

int main() {
  const std::string a = lua("okaru.A", "float = true");
  const std::string b = "--[es] Be\n--[en] Bee\n" + lua("b", "opacity = 0.5");
  const std::string c = lua("okaru.C", "size = { 1, 2 }");
  const std::string own = "-- mía\n" + lua("mine", "tile = true");
  const std::string factory = a + "\n" + b + c;
  const auto hypr = [&](const std::string& user, const std::string& base, bool apps = false) {
    return merge(Syntax::HyprLua, user, localize(factory, true), base, apps);
  };

  expectEq(localize(factory, true), a + "\n-- Be\n" + lua("b", "opacity = 0.5") + c, "comentarios en español");
  expectEq(localize(factory, false), a + "\n-- Bee\n" + lua("b", "opacity = 0.5") + c, "comentarios en inglés");
  expectEq(hypr(localize(factory, true) + own, ""), localize(factory, true) + own, "al día no cambia nada");
  expectEq(hypr(a + own, ""), a + "\n-- Be\n" + lua("b", "opacity = 0.5") + c + own, "faltan dos: tras su vecina");
  expectEq(
      hypr(own + c, ""), own + a + "\n-- Be\n" + lua("b", "opacity = 0.5") + c,
      "falta el principio: antes de la primera"
  );
  expectEq(hypr(own, "", true), own + a + c, "configuración propia: solo las apps de OKARU");

  const std::string edited = lua("okaru.C", "size = { 9, 9 }");
  expectEq(hypr(a + b + edited, ""), a + b + edited, "la editada se respeta");
  expectEq(hypr(a + c, factory), a + c, "la que borró no vuelve");
  const std::string oldC = lua("okaru.C", "size = { 5, 5 }");
  const std::string reordered = "hl.window_rule({ size = { 5, 5 }, match = { class = \"okaru.C\" } })\n";
  expectEq(hypr(a + b + reordered, a + b + oldC), a + b + c, "sin tocar: toma el valor nuevo de fábrica");
  expectEq(hypr(a + b + edited, a + b + oldC), a + b + edited, "tocada: conserva la suya");
  std::string noNewline = a;
  noNewline.pop_back();
  expectEq(merge(Syntax::HyprLua, noNewline, a + c, "", false), a + c, "archivo sin salto de línea final");

  const std::string size = kdl("okaru.A", "open-floating true");
  const std::string opacity = kdl("okaru.A", "opacity 0.8");
  const std::string global = "window-rule {\n    opacity 0.9\n}\n";
  const std::string niri = "input {\n}\n\n" + size + "\n" + global + "\n" + opacity;
  expectEq(merge(Syntax::NiriKdl, niri, niri, "", false), niri, "niri: al día");
  expectEq(
      merge(Syntax::NiriKdl, size + "\nbinds {\n}\n", niri, "", false), size + "\n" + opacity + "\nbinds {\n}\n",
      "niri: el segundo bloque de la misma app; el global no se toca"
  );

  const std::string btop =
      R"(hl.bind("SUPER + M", hl.dsp.exec_cmd("foot --app-id foot-floating btop"), { description = "btop++" }))";
  const std::string monitor =
      R"(hl.bind("SUPER + M", hl.dsp.exec_cmd("okaru-monitor"), { description = "System Monitor" }))";
  const std::string htop = R"(hl.bind("SUPER + J", hl.dsp.exec_cmd("kitty htop")))";
  expectEq(
      monitorBinds(Syntax::HyprLua, btop + "\n" + htop + "\n" + btop), monitor + "\n" + htop + "\n" + monitor,
      "los atajos de fábrica de btop abren el monitor; el propio se queda"
  );
  expectEq(
      monitorBinds(
          Syntax::NiriKdl,
          R"(Mod+M hotkey-overlay-title="btop++" { spawn "foot" "--app-id" "foot-floating" "btop"; }
Ctrl+Alt+M { spawn "foot" "--app-id" "foot-floating" "btop"; })"
      ),
      R"(Mod+M hotkey-overlay-title="System Monitor" { spawn "okaru-monitor"; }
Ctrl+Alt+M { spawn "okaru-monitor"; })",
      "niri: atajos de fábrica"
  );
  return g_ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
