#pragma once

/**
 * Syncs BMP files in the /.sleep/ directory from a remote HTTP endpoint.
 *
 * Endpoint is a base URL (e.g. http://myserver.com/sleep).
 * For each .bmp file found in the local sleep directory, the device tries
 * GET <baseUrl>/<filename>. On HTTP 200, the local file is overwritten.
 * On any error or 404, the local file is left unchanged.
 */
class SleepWallpaperSync {
 public:
  struct Result {
    int updated = 0;  // files successfully downloaded and replaced
    int skipped = 0;  // files not found on remote (404 / non-OK)
    int failed = 0;   // files where download succeeded but write/rename failed
  };

  /**
   * Run a sync pass against the given base URL.
   * Requires WiFi to already be connected.
   * @param baseUrl Base URL (trailing slashes are stripped automatically)
   * @return Result counts
   */
  static Result sync(const char* baseUrl);
};
