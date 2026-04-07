#include "SleepWallpaperSync.h"

#include <HalStorage.h>
#include <Logging.h>

#include <cstring>

#include "HttpDownloader.h"

SleepWallpaperSync::Result SleepWallpaperSync::sync(const char* bmpUrl) {
  // Extract filename from the URL (last '/' segment)
  const char* filename = strrchr(bmpUrl, '/');
  if (!filename || *(filename + 1) == '\0') {
    LOG_ERR("SWS", "Cannot extract filename from URL: %s", bmpUrl);
    return Result::BAD_URL;
  }
  filename++;  // skip the '/'

  // Ensure /.sleep/ directory exists
  if (!Storage.exists("/.sleep")) {
    if (!Storage.mkdir("/.sleep")) {
      LOG_ERR("SWS", "Failed to create /.sleep directory");
      return Result::FILE_ERROR;
    }
    LOG_DBG("SWS", "Created /.sleep directory");
  }

  // Download to a temp file so the original is untouched on failure
  char tempPath[300];
  char destPath[300];
  snprintf(destPath, sizeof(destPath), "/.sleep/%s", filename);
  snprintf(tempPath, sizeof(tempPath), "/.sleep/%s.tmp", filename);

  LOG_DBG("SWS", "Downloading %s -> %s", bmpUrl, destPath);

  const auto err = HttpDownloader::downloadToFile(bmpUrl, tempPath);
  if (err != HttpDownloader::OK) {
    if (Storage.exists(tempPath)) Storage.remove(tempPath);
    LOG_ERR("SWS", "Download failed for: %s", bmpUrl);
    return err == HttpDownloader::FILE_ERROR ? Result::FILE_ERROR : Result::HTTP_ERROR;
  }

  // Atomically replace destination
  if (Storage.exists(destPath)) Storage.remove(destPath);
  if (!Storage.rename(tempPath, destPath)) {
    LOG_ERR("SWS", "Rename failed: %s -> %s", tempPath, destPath);
    Storage.remove(tempPath);
    return Result::FILE_ERROR;
  }

  LOG_DBG("SWS", "Synced: %s", destPath);
  return Result::OK;
}
