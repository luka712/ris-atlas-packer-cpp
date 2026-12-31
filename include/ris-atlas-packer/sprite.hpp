#pragma once

/**
 * @file sprite.hpp
 * @brief One sprite entry read from a packed or loaded atlas.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#include <string>

#include "../macros.hpp"

namespace ris_atlas_packer {

/**
 * @brief Pixel rectangle on an atlas page. Origin is the top-left corner.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Rect {
  /** Left edge, in pixels. */
  int32_t x = 0;
  /** Top edge, in pixels. */
  int32_t y = 0;
  /** Width, in pixels. */
  int32_t width = 0;
  /** Height, in pixels. */
  int32_t height = 0;
};

/**
 * @brief Sprite name, page, rectangle, UVs, and optional trim and rotation info.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Sprite {
  /** Sprite name. */
  std::string name;
  /** Source file name, including the extension. */
  std::string file_name;
  /** Name of the page that contains this sprite. */
  std::string page_name;
  /** Index of the page that contains this sprite. */
  int32_t page_index = 0;
  /** Pixel rectangle on the page. Width and height are swapped when rotated is true. */
  Rect source_rect;
  /** Left texture coordinate. */
  float u0 = 0.0f;
  /** Right texture coordinate. */
  float u1 = 0.0f;
  /** Top texture coordinate. */
  float v0 = 0.0f;
  /** Bottom texture coordinate. */
  float v1 = 0.0f;
  /** True if the sprite was rotated 90 degrees clockwise. */
  bool rotated = false;
  /** True if transparent borders were cropped. */
  bool trimmed = false;
  /** Source width before trimming. */
  int32_t original_width = 0;
  /** Source height before trimming. */
  int32_t original_height = 0;
  /** X offset of the trimmed rectangle inside the source image. */
  int32_t trim_offset_x = 0;
  /** Y offset of the trimmed rectangle inside the source image. */
  int32_t trim_offset_y = 0;
};

}  // namespace ris_atlas_packer
