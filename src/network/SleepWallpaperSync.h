#pragma once

/**
 * Downloads a single BMP from a URL into the /.sleep/ directory,
 * creating the directory if it does not exist.
 * The local filename is taken from the last path segment of the URL.
 */
class SleepWallpaperSync {
 public:
  enum class Result { OK, HTTP_ERROR, FILE_ERROR, BAD_URL };

  /**
   * Download bmpUrl and save it to /.sleep/<filename>.
   * @param bmpUrl Full URL to a .bmp file (e.g. http://example.com/calendar.bmp)
   */
  static Result sync(const char* bmpUrl);
};
