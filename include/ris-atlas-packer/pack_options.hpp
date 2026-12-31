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
 * @brief Color space stored as page metadata. Pixels are not converted.
 *
 * @note AI-generated documentation.
 */
enum class ColorSpace : uint32_t {
  /** sRGB, the default. */
  Srgb = 0,
  /** Linear. Stored as metadata only. */
  Linear = 1,
};

/**
 * @brief Options that control page size, padding, trimming, rotation and metadata.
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
  /** Default pivot X in 0..1. Default 0.5. */
  float pivot_x = 0.5f;
  /** Default pivot Y in 0..1. Default 0.5. */
  float pivot_y = 0.5f;
  /** Premultiply page pixels by alpha. Default false. */
  bool premultiply_alpha = false;
  /** Page color-space metadata. Default sRGB. */
  ColorSpace color_space = ColorSpace::Srgb;
  /** Group sprites named "<base>_<number>" into animations. Default true. */
  bool group_animations = true;
};

}  // namespace ris_atlas_packer
