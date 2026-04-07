#include "SleepWallpaperSyncActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>

#include <cstring>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int MENU_ITEMS = 2;
const StrId menuNames[MENU_ITEMS] = {StrId::STR_SLEEP_WALLPAPER_URL, StrId::STR_WALLPAPER_SYNC_NOW};
}  // namespace

void SleepWallpaperSyncActivity::onEnter() {
  Activity::onEnter();
  state = State::MENU;
  selectedIndex = 0;
  requestUpdate();
}

void SleepWallpaperSyncActivity::onExit() { Activity::onExit(); }

void SleepWallpaperSyncActivity::loop() {
  if (state == State::MENU) {
    if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
      finish();
      return;
    }
    if (mappedInput.wasPressed(MappedInputManager::Button::Confirm)) {
      handleSelection();
      return;
    }
    buttonNavigator.onNext([this] {
      selectedIndex = (selectedIndex + 1) % MENU_ITEMS;
      requestUpdate();
    });
    buttonNavigator.onPrevious([this] {
      selectedIndex = (selectedIndex + MENU_ITEMS - 1) % MENU_ITEMS;
      requestUpdate();
    });
    return;
  }

  // SUCCESS / FAILED / NO_URL / NO_DIR — Back exits
  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    state = State::MENU;
    requestUpdate();
  }
}

void SleepWallpaperSyncActivity::handleSelection() {
  if (selectedIndex == 0) {
    // Edit endpoint URL via keyboard
    startActivityForResult(
        std::make_unique<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_SLEEP_WALLPAPER_URL),
                                               SETTINGS.sleepWallpaperUrl, 127, false),
        [this](const ActivityResult& result) {
          if (!result.isCancelled) {
            const auto& kb = std::get<KeyboardResult>(result.data);
            strncpy(SETTINGS.sleepWallpaperUrl, kb.text.c_str(), sizeof(SETTINGS.sleepWallpaperUrl) - 1);
            SETTINGS.sleepWallpaperUrl[sizeof(SETTINGS.sleepWallpaperUrl) - 1] = '\0';
            SETTINGS.saveToFile();
          }
          requestUpdate();
        });
  } else if (selectedIndex == 1) {
    // Sync Now
    if (strlen(SETTINGS.sleepWallpaperUrl) == 0) {
      state = State::NO_URL;
      requestUpdate();
      return;
    }
    {
      RenderLock lock(*this);
      state = State::SYNCING;
    }
    requestUpdateAndWait();
    runSync();
  }
}

void SleepWallpaperSyncActivity::runSync() {
  syncResult = SleepWallpaperSync::sync(SETTINGS.sleepWallpaperUrl);

  // Treat "no dir" as a special failure state (all counts zero and nothing happened)
  if (syncResult.updated == 0 && syncResult.skipped == 0 && syncResult.failed == 0) {
    state = State::NO_DIR;
  } else if (syncResult.failed > 0 && syncResult.updated == 0) {
    state = State::FAILED;
  } else {
    state = State::SUCCESS;
  }
  requestUpdate();
}

void SleepWallpaperSyncActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();

  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, pageWidth, metrics.headerHeight},
                 tr(STR_SLEEP_WALLPAPER_SYNC));

  if (state == State::MENU) {
    GUI.drawSubHeader(renderer, Rect{0, metrics.topPadding + metrics.headerHeight, pageWidth, metrics.tabBarHeight},
                      tr(STR_SLEEP_WALLPAPER_HINT));

    const int contentTop =
        metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing + metrics.tabBarHeight;
    const int contentHeight = pageHeight - contentTop - metrics.buttonHintsHeight - metrics.verticalSpacing * 2;

    GUI.drawList(
        renderer, Rect{0, contentTop, pageWidth, contentHeight}, MENU_ITEMS, selectedIndex,
        [](int index) { return std::string(I18N.get(menuNames[index])); }, nullptr, nullptr,
        [](int index) -> std::string {
          if (index == 0) {
            return (strlen(SETTINGS.sleepWallpaperUrl) > 0) ? std::string(SETTINGS.sleepWallpaperUrl)
                                                            : std::string(tr(STR_NOT_SET));
          }
          return "";
        },
        true);

    const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    renderer.displayBuffer();
    return;
  }

  if (state == State::SYNCING) {
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2, tr(STR_SYNCING_WALLPAPERS));
    renderer.displayBuffer();
    return;
  }

  if (state == State::NO_URL) {
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2, tr(STR_NO_WALLPAPER_URL), true, EpdFontFamily::BOLD);
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    renderer.displayBuffer();
    return;
  }

  if (state == State::NO_DIR) {
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2, tr(STR_NO_SLEEP_DIR), true, EpdFontFamily::BOLD);
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    renderer.displayBuffer();
    return;
  }

  if (state == State::SUCCESS) {
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2 - 20, tr(STR_WALLPAPER_SYNC_COMPLETE), true,
                              EpdFontFamily::BOLD);
    char resultBuf[64];
    snprintf(resultBuf, sizeof(resultBuf), tr(STR_WALLPAPERS_UPDATED), syncResult.updated, syncResult.skipped,
             syncResult.failed);
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2 + 10, resultBuf);
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    renderer.displayBuffer();
    return;
  }

  if (state == State::FAILED) {
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2 - 20, tr(STR_WALLPAPER_SYNC_FAILED), true,
                              EpdFontFamily::BOLD);
    char resultBuf[64];
    snprintf(resultBuf, sizeof(resultBuf), tr(STR_WALLPAPERS_UPDATED), syncResult.updated, syncResult.skipped,
             syncResult.failed);
    renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2 + 10, resultBuf);
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
    renderer.displayBuffer();
    return;
  }
}
