#include "TimeZoneActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <string>

#include "CrossPointSettings.h"
#include "I18nKeys.h"
#include "MappedInputManager.h"
#include "fontIds.h"
#include "util/TimeUtils.h"

void TimeZoneActivity::onEnter() {
  Activity::onEnter();
  selectedIndex = SETTINGS.timezoneIndex < totalItems ? static_cast<int>(SETTINGS.timezoneIndex) : 12;
  requestUpdate();
}

void TimeZoneActivity::onExit() { Activity::onExit(); }

void TimeZoneActivity::loop() {
  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    onBack();
    return;
  }

  if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
    handleSelection();
    return;
  }

  buttonNavigator.onNextRelease([this] {
    selectedIndex = ButtonNavigator::nextIndex(selectedIndex, totalItems);
    requestUpdate();
  });

  buttonNavigator.onPreviousRelease([this] {
    selectedIndex = ButtonNavigator::previousIndex(selectedIndex, totalItems);
    requestUpdate();
  });

  buttonNavigator.onNextContinuous([this] {
    selectedIndex = ButtonNavigator::nextIndex(selectedIndex, totalItems);
    requestUpdate();
  });

  buttonNavigator.onPreviousContinuous([this] {
    selectedIndex = ButtonNavigator::previousIndex(selectedIndex, totalItems);
    requestUpdate();
  });
}

void TimeZoneActivity::handleSelection() {
  {
    RenderLock lock(*this);
    SETTINGS.timezoneIndex = static_cast<uint8_t>(selectedIndex);
    TimeUtils::applyTimezone(SETTINGS.timezoneIndex);
    SETTINGS.saveToFile();
  }
  onBack();
}

void TimeZoneActivity::render(RenderLock&&) {
  renderer.clearScreen();

  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();
  auto metrics = UITheme::getInstance().getMetrics();

  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.headerHeight}, tr(STR_TIMEZONE));

  const int contentTop = metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  const int contentHeight = pageHeight - contentTop - metrics.buttonHintsHeight - metrics.verticalSpacing;

  const auto currentIndex = static_cast<int>(SETTINGS.timezoneIndex);
  GUI.drawList(
      renderer, Rect{0, contentTop, pageWidth, contentHeight}, totalItems, selectedIndex,
      [](int index) { return std::string(TIMEZONE_TABLE[index].label); },
      nullptr, nullptr,
      [currentIndex](int index) { return index == currentIndex ? tr(STR_SELECTED) : ""; },
      true);

  const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  renderer.displayBuffer();
}
