// OKARU: apps recientes del dock.
#include "shell/dock/dock_model.h"
#include "tests/test_check.h"

using shell::dock::DockRecentApp;
using shell::dock::updateDockRecents;

int main() {
  std::vector<DockRecentApp> recents;
  TEST_CHECK(updateDockRecents(recents, {"a", "b", "fija"}, {"fija"}));
  TEST_CHECK((recents == std::vector<DockRecentApp>{{"a", true}, {"b", true}}));
  TEST_CHECK(!updateDockRecents(recents, {"b", "a", "fija"}, {"fija"})); // el foco no las reordena

  (void)updateDockRecents(recents, {"b", "c", "d", "e"}, {});
  (void)updateDockRecents(recents, {"b", "d", "e"}, {});
  TEST_CHECK(
      (recents == std::vector<DockRecentApp>{{"b", true}, {"a", false}, {"d", true}, {"e", true}, {"c", false}})
  );

  // Cuatro cerradas: se olvida la que lleva más tiempo cerrada (a), no la que se abrió antes (b).
  (void)updateDockRecents(recents, {"e"}, {});
  (void)updateDockRecents(recents, {}, {});
  TEST_CHECK((recents == std::vector<DockRecentApp>{{"b", false}, {"d", false}, {"e", false}}));

  (void)updateDockRecents(recents, {}, {"d"});
  TEST_CHECK((recents == std::vector<DockRecentApp>{{"b", false}, {"e", false}})); // al fijarla deja de ser reciente
  return 0;
}
