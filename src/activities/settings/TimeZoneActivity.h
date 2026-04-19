#pragma once

#include <GfxRenderer.h>
#include <I18n.h>

#include "../Activity.h"
#include "components/UITheme.h"
#include "util/ButtonNavigator.h"
#include "util/TimeUtils.h"

class MappedInputManager;

class TimeZoneActivity final : public Activity {
 public:
  explicit TimeZoneActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("TimeZone", renderer, mappedInput) {}

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  void handleSelection();
  void onBack() { finish(); }

  ButtonNavigator buttonNavigator;
  int selectedIndex = 0;
  static constexpr uint8_t totalItems = TIMEZONE_COUNT;
};
