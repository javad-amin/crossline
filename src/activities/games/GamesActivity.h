#pragma once

#include <vector>

#include "activities/Activity.h"

class GamesActivity final : public Activity {
 public:
  GamesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  struct Item {
    const char* id;
    const char* label;
  };

  std::vector<int> appItems;
  std::vector<int> gameItems;
  int selectedSection = 0;  // 0 = apps, 1 = games
  int selectedIndex = 0;

  void rebuildItems();
  int totalVisible() const;
  void getSelected(int& section, int& index) const;
  void moveSelection(int delta);
  void openSelected();
  const Item& appItem(int i) const;
  const Item& gameItem(int i) const;
  static const Item kApps[];
  static const Item kGames[];
  static constexpr int kAppCount = 3;
  static constexpr int kGameCount = 3;
};
