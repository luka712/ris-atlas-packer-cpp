#pragma once

/**
 * @file pack_options.hpp
 * @brief Packing options for ris_atlas_packer::AtlasBuilder.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#include <string>

#include "../macros.hpp"

namespace ris_atlas_packer {

/**
 * @brief Options that control page size, padding, trimming and rotation.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT PackOptions {
  /** Maximum page width in pixels. Default 2048. */
  int32_t max_width = 2048;
  /** Maximum page height in pixels. Default 2048. */
  int32_t max_height = 2048;
  /** Padding in pixels around every sprite and the page edge. Default 1. */
  int32_t padding = 1;
  /** Shrink each page to a power-of-two size. Default false. */
  bool power_of_two = false;
  /** Crop fully transparent borders before packing. Default false. */
  bool trim = false;
  /** Allow a 90 degree clockwise rotation while packing. Default false. */
  bool allow_rotation = false;
  /** Base name of the atlas pages. Default "sprite_sheet". */
  std::string sheet_name = "sprite_sheet";
};

}  // namespace ris_atlas_packer
