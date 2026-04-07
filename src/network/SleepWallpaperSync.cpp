#include "SleepWallpaperSync.h"

#include <FsHelpers.h>
#include <HalStorage.h>
#include <Logging.h>

#include <cstring>

#include "HttpDownloader.h"

SleepWallpaperSync::Result SleepWallpaperSync::sync(const char* baseUrl) {
  Result result;

  // Find the sleep directory (prefer /.sleep, fall back to /sleep)
  const char* sleepDir = nullptr;
  auto dir = Storage.open("/.sleep");
  if (dir && dir.isDirectory()) {
    sleepDir = "/.sleep";
  } else {
    if (dir) dir.close();
    dir = Storage.open("/sleep");
    if (dir && dir.isDirectory()) {
      sleepDir = "/sleep";
    }
  }

  if (!sleepDir) {
    LOG_ERR("SWS", "No sleep directory found on SD card");
    if (dir) dir.close();
    return result;
  }

  // Normalise base URL: strip trailing slashes
  char url[128];
  strncpy(url, baseUrl, sizeof(url) - 1);
  url[sizeof(url) - 1] = '\0';
  int urlLen = strlen(url);
  while (urlLen > 0 && url[urlLen - 1] == '/') {
    url[--urlLen] = '\0';
  }

  char name[256];
  char remoteUrl[512];
  char localPath[300];
  char tempPath[304];  // localPath + ".tmp"

  for (auto file = dir.openNextFile(); file; file = dir.openNextFile()) {
    if (file.isDirectory()) {
      file.close();
      continue;
    }
    file.getName(name, sizeof(name));
    file.close();

    // Skip hidden files and non-BMP files
    if (name[0] == '.' || name[0] == '\0') continue;
    if (!FsHelpers::hasBmpExtension(std::string_view(name))) continue;

    // Build paths using fixed buffers to avoid heap allocation
    snprintf(remoteUrl, sizeof(remoteUrl), "%s/%s", url, name);
    snprintf(localPath, sizeof(localPath), "%s/%s", sleepDir, name);
    snprintf(tempPath, sizeof(tempPath), "%s/%s.tmp", sleepDir, name);

    LOG_DBG("SWS", "Checking remote: %s", remoteUrl);

    // Download to a temp file so the original is untouched on failure
    const auto err = HttpDownloader::downloadToFile(remoteUrl, tempPath);

    if (err == HttpDownloader::OK) {
      // Replace local file atomically: remove original then rename temp
      if (Storage.exists(localPath)) {
        Storage.remove(localPath);
      }
      if (Storage.rename(tempPath, localPath)) {
        LOG_DBG("SWS", "Updated: %s", name);
        result.updated++;
      } else {
        LOG_ERR("SWS", "Rename failed: %s", name);
        Storage.remove(tempPath);
        result.failed++;
      }
    } else {
      // downloadToFile removes the temp file on failure, but clean up just in case
      if (Storage.exists(tempPath)) {
        Storage.remove(tempPath);
      }
      if (err == HttpDownloader::HTTP_ERROR) {
        // 404 or non-200 — remote simply doesn't have this file
        LOG_DBG("SWS", "Skipped (not on remote): %s", name);
        result.skipped++;
      } else {
        // FILE_ERROR means write failed despite HTTP 200
        LOG_ERR("SWS", "Write failed: %s", name);
        result.failed++;
      }
    }
  }

  dir.close();
  LOG_DBG("SWS", "Sync done: %d updated, %d skipped, %d failed", result.updated, result.skipped, result.failed);
  return result;
}
