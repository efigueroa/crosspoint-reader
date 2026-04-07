#pragma once

#include "activities/Activity.h"
#include "network/SleepWallpaperSync.h"

class SleepWallpaperSyncActivity final : public Activity {
 public:
  explicit SleepWallpaperSyncActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("SleepWallpaperSync", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  bool skipLoopDelay() override { return true; }
  void render(RenderLock&&) override;

 private:
  enum class State { MENU, SYNCING, SUCCESS, NO_URL, ERROR };

  State state = State::MENU;
  int selectedIndex = 0;

  void handleSelection();
  void runSync();
};
