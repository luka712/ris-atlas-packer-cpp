#pragma once

/**
 * @file page.hpp
 * @brief One atlas page description.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#include <string>

#include "../macros.hpp"
#include "pack_options.hpp"

namespace ris_atlas_packer {

/**
 * @brief Atlas page name, image file, size, padding and color metadata.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Page {
  /** Page name, for example "sprite_sheet_0". */
  std::string name;
  /** Page image file name, for example "sprite_sheet_0.png". */
  std::string image;
  /** Page width in pixels. */
  int32_t width = 0;
  /** Page height in pixels. */
  int32_t height = 0;
  /** Padding used when the page was packed. */
  int32_t padding = 0;
  /** True if the page pixels are premultiplied by alpha. */
  bool premultiplied_alpha = false;
  /** Color-space metadata. */
  ColorSpace color_space = ColorSpace::Srgb;
  /** Number of sprites on this page. */
  int32_t sprite_count = 0;
};

}  // namespace ris_atlas_packer
