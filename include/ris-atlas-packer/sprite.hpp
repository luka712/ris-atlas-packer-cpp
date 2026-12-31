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
 * @brief Trim rectangle inside the original source image.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Trim {
  /** True when transparent borders were cropped. */
  bool trimmed = false;
  /** Left offset of the kept pixels. */
  int32_t x = 0;
  /** Top offset of the kept pixels. */
  int32_t y = 0;
  /** Original source width. */
  int32_t original_width = 0;
  /** Original source height. */
  int32_t original_height = 0;
};

/**
 * @brief Nine-slice borders in pixels on the unrotated trimmed sprite.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT NineSlice {
  /** True when borders were set. */
  bool enabled = false;
  /** Left border. */
  int32_t left = 0;
  /** Top border. */
  int32_t top = 0;
  /** Right border. */
  int32_t right = 0;
  /** Bottom border. */
  int32_t bottom = 0;
};

/**
 * @brief Texture coordinates of a sprite rectangle.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Uv {
  /** Left coordinate. */
  float u0 = 0.0f;
  /** Top coordinate. */
  float v0 = 0.0f;
  /** Right coordinate. */
  float u1 = 0.0f;
  /** Bottom coordinate. */
  float v1 = 0.0f;
};

/**
 * @brief Sprite name, page, rectangle, and optional trim, pivot and nine-slice info.
 *
 * Rotation is 90 degrees clockwise. `rect` is the page rectangle after rotation. A trimmed
 * pixel (sx, sy) lands at (rect.x + trimmed_height - 1 - sy, rect.y + sx). Draw the sampled
 * rectangle rotated 90 degrees counter-clockwise to restore the original orientation.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Sprite {
  /** Sprite name. */
  std::string name;
  /** Name of the page that contains this sprite. */
  std::string page_name;
  /** Index of the page that contains this sprite. */
  int32_t page_index = 0;
  /** Pixel rectangle on the page. Width and height are swapped when rotated is true. */
  Rect rect;
  /** True if the sprite was rotated 90 degrees clockwise. */
  bool rotated = false;
  /** Trim info. */
  Trim trim;
  /** Pivot X in 0..1. */
  float pivot_x = 0.5f;
  /** Pivot Y in 0..1. */
  float pivot_y = 0.5f;
  /** Nine-slice borders. */
  NineSlice nine_slice;
  /** FNV-1a 64-bit hash of the source PNG bytes, as hex. */
  std::string hash;
};

}  // namespace ris_atlas_packer
