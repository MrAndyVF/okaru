// OKARU: funciones puras de Ajustes → Aplicaciones (mimeapps.list, globs2, ocultar del lanzador).
#include "system/okaru_apps.h"

#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

using namespace okaru::apps;

int main() {
  // Reemplaza un tipo existente, añade los nuevos dentro del grupo y respeta los demás grupos.
  const std::string list = "[Added Associations]\ntext/plain=a.desktop;\n\n[Default Applications]\n"
                           "text/plain=old.desktop\nimage/png=v.desktop\n\n[Removed Associations]\nx=y\n";
  const std::string out = setDefaultsInText(list, {"text/plain", "text/markdown"}, "ed.desktop");
  assert(defaultInText(out, "text/plain") == "ed.desktop");
  assert(defaultInText(out, "text/markdown") == "ed.desktop");
  assert(defaultInText(out, "image/png") == "v.desktop");
  assert(out.find("[Added Associations]\ntext/plain=a.desktop;") == 0);
  assert(out.find("text/markdown=ed.desktop") < out.find("[Removed Associations]"));
  assert(out.find("old.desktop") == std::string::npos);

  // Sin grupo, lo crea; con id vacío, quita el tipo.
  const std::string created = setDefaultsInText("", {"inode/directory"}, "files.desktop");
  assert(created == "[Default Applications]\ninode/directory=files.desktop\n");
  assert(defaultInText(setDefaultsInText(created, {"inode/directory"}, ""), "inode/directory").empty());
  assert(defaultInText("[Default Applications]\nimage/png = v.desktop;w.desktop;\n", "image/png") == "v.desktop");

  // Solo globs simples "*.ext", sin repetir.
  std::vector<std::string> exts;
  extensionsFromGlobs("# c\n50:image/png:*.png\n50:image/png:*.PNG:cs\n50:text/plain:*.txt\n10:image/png:*.png\n"
                      "50:image/png:foo*.bar\n", "image/png", exts);
  assert((exts == std::vector<std::string>{".png", ".PNG"}));

  // Ocultar: NoDisplay=true + marca en [Desktop Entry]; mostrar lo deja como estaba.
  const std::string entry = "[Desktop Entry]\nName=App\nNoDisplay=false\n\n[Desktop Action new]\nNoDisplay=x\n";
  const std::string hidden = hideInText(entry, true);
  assert(hidden.find("[Desktop Entry]\nNoDisplay=true\nX-Okaru-Hidden=true\nName=App\n") == 0);
  assert(hidden.find("NoDisplay=false") == std::string::npos);
  assert(hidden.find("NoDisplay=x") != std::string::npos);
  assert(hideInText(hidden, false) == "[Desktop Entry]\nName=App\n\n[Desktop Action new]\nNoDisplay=x\n");

  // Ida y vuelta: el id va sin extensión, el archivo la lleva, y una entrada sin ella no cuenta.
  const auto dir =
      std::filesystem::temp_directory_path() / ("okaru-apps-test-" + std::to_string(std::random_device{}()));
  std::filesystem::create_directories(dir);
  for (const char* name : {"XDG_CONFIG_HOME", "XDG_CONFIG_DIRS", "XDG_DATA_HOME", "XDG_DATA_DIRS"}) {
    setenv(name, dir.c_str(), 1);
  }
  assert(!setDefault({"image/png"}, "dev.okaru.Viewer").has_value());
  assert(loadDefaults().get("image/png") == "dev.okaru.Viewer");
  std::string saved;
  std::getline(std::ifstream(dir / "mimeapps.list") >> std::ws, saved, '\0');
  assert(saved == "[Default Applications]\nimage/png=dev.okaru.Viewer.desktop\n");
  std::ofstream(dir / "mimeapps.list") << "[Default Applications]\nimage/png=roto\n";
  assert(loadDefaults().get("image/png").empty());
  std::filesystem::remove_all(dir);
  return 0;
}
