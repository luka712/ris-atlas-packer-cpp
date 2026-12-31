#pragma once

/**
 * @file ris_atlas_packer_types.hpp
 * @brief Plain C structs and error codes for the ris_atlas_packer C ABI.
 *
 * Bool-like values are uint32_t (0 or 1) so the structs stay blittable for C# P/Invoke.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#include "macros.hpp"

#ifdef __cplusplus
extern "C" {
#endif

/** Atlas description format written by this library. */
#define RIS_ATLAS_PACKER_FORMAT_VERSION 1

/**
 * @brief Result code returned by the C API.
 *
 * @note AI-generated documentation.
 */
typedef enum ris_atlas_packer_error {
  /** The call succeeded. */
  RIS_ATLAS_PACKER_SUCCESS = 0,
  /** A pointer was null, a size was out of range, or a name was empty. */
  RIS_ATLAS_PACKER_INVALID_ARGUMENT = 1,
  /** The input path does not exist. */
  RIS_ATLAS_PACKER_FILE_NOT_FOUND = 2,
  /** The file could not be opened. */
  RIS_ATLAS_PACKER_FILE_OPEN_FAILED = 3,
  /** The file could not be read, or the PNG data is invalid. */
  RIS_ATLAS_PACKER_FILE_READ_ERROR = 4,
  /** The file could not be written. */
  RIS_ATLAS_PACKER_FILE_WRITE_ERROR = 5,
  /** The file is not a PNG. Version 0.1.0 accepts PNG only. */
  RIS_ATLAS_PACKER_UNSUPPORTED_FORMAT = 6,
  /** The sprite does not fit on an empty page of the configured maximum size. */
  RIS_ATLAS_PACKER_IMAGE_TOO_LARGE = 7,
  /** The atlas description JSON is invalid or missing a required field. */
  RIS_ATLAS_PACKER_PARSE_ERROR = 8,
  /** An allocation failed. */
  RIS_ATLAS_PACKER_OUT_OF_MEMORY = 9,
  /** Two sprites were added with the same name. */
  RIS_ATLAS_PACKER_DUPLICATE_NAME = 10,
  /** No sprite with the requested name exists. */
  RIS_ATLAS_PACKER_NOT_FOUND = 11,
  /** The description uses a format_version newer than this library supports. */
  RIS_ATLAS_PACKER_UNSUPPORTED_VERSION = 12
} ris_atlas_packer_error;

/**
 * @brief Color space stored as page metadata. Pixels are not converted.
 *
 * @note AI-generated documentation.
 */
typedef enum ris_atlas_packer_color_space {
  /** sRGB, the default. */
  RIS_ATLAS_PACKER_COLOR_SPACE_SRGB = 0,
  /** Linear. Stored as metadata only. */
  RIS_ATLAS_PACKER_COLOR_SPACE_LINEAR = 1
} ris_atlas_packer_color_space;

/**
 * @brief Packing options. Fill with ris_atlas_packer_options_init() before changing fields.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_options {
  /** Maximum page width in pixels. Default 2048. Must be in [1, 16384]. */
  int32_t max_width;
  /** Maximum page height in pixels. Default 2048. Must be in [1, 16384]. */
  int32_t max_height;
  /**
   * Padding in pixels around every sprite and between the sprites and the page edge.
   * Default 1. The gap between two neighbouring sprites is twice this value.
   */
  int32_t padding;
  /**
   * When 1, each page is shrunk to the smallest power-of-two size that still contains the
   * packed sprites (plus trailing padding), and max_width / max_height must themselves be
   * powers of two. When 0, every page is written at max_width by max_height. Default 0.
   */
  uint32_t power_of_two;
  /**
   * When 1, fully transparent border pixels (alpha == 0) are cropped before packing.
   * Default 0.
   */
  uint32_t trim;
  /**
   * When 1, a sprite may be rotated 90 degrees clockwise if that placement is lower on the
   * page. Default 0.
   */
  uint32_t allow_rotation;
  /**
   * Base name of the atlas pages. Page i is named "<sheet_name>_<i>". Default "sprite_sheet".
   * A null pointer selects the default.
   */
  const char* sheet_name;
  /** Default pivot X in 0..1. Default 0.5. */
  float pivot_x;
  /** Default pivot Y in 0..1. Default 0.5. */
  float pivot_y;
  /** When 1, page pixels are stored premultiplied by alpha. Default 0. */
  uint32_t premultiply_alpha;
  /** Page color-space metadata. Default sRGB. */
  ris_atlas_packer_color_space color_space;
  /** When 1, group sprites named "<base>_<number>" into animations. Default 1. */
  uint32_t group_animations;
} ris_atlas_packer_options;

/**
 * @brief Axis-aligned rectangle in pixels. Origin is the top-left of the atlas page.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_rect {
  /** Left edge, in pixels. */
  int32_t x;
  /** Top edge, in pixels. */
  int32_t y;
  /** Width, in pixels. */
  int32_t width;
  /** Height, in pixels. */
  int32_t height;
} ris_atlas_packer_rect;

/**
 * @brief Trim rectangle inside the original source image.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_trim {
  /** 1 when the sprite was trimmed. */
  uint32_t trimmed;
  /** Left offset of the kept pixels inside the original image. */
  int32_t x;
  /** Top offset of the kept pixels inside the original image. */
  int32_t y;
  /** Original source width. */
  int32_t original_width;
  /** Original source height. */
  int32_t original_height;
} ris_atlas_packer_trim;

/**
 * @brief Nine-slice borders in pixels, measured on the unrotated trimmed sprite.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_nine_slice {
  /** 1 when nine-slice borders were set. */
  uint32_t enabled;
  /** Left border in pixels. */
  int32_t left;
  /** Top border in pixels. */
  int32_t top;
  /** Right border in pixels. */
  int32_t right;
  /** Bottom border in pixels. */
  int32_t bottom;
} ris_atlas_packer_nine_slice;

/**
 * @brief Texture coordinates of a sprite rectangle on its page.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_uv {
  /** Left coordinate, rect.x / page width. */
  float u0;
  /** Top coordinate, rect.y / page height. */
  float v0;
  /** Right coordinate, (rect.x + rect.width) / page width. */
  float u1;
  /** Bottom coordinate, (rect.y + rect.height) / page height. */
  float v1;
} ris_atlas_packer_uv;

/**
 * @brief One packed sprite.
 *
 * String pointers are owned by the atlas and stay valid until the atlas is destroyed.
 *
 * Rotation is 90 degrees clockwise. `rect` is the rectangle occupied on the page after that
 * rotation, so a trimmed sprite of size W x H is stored as H x W. A trimmed pixel (sx, sy)
 * lands at (rect.x + trimmed_height - 1 - sy, rect.y + sx). The page-rect corners map as:
 * top-left of the rect is the trimmed sprite's bottom-left, top-right is the trimmed top-left,
 * bottom-right is the trimmed top-right, and bottom-left is the trimmed bottom-right.
 * To draw the sprite upright, rotate the sampled rectangle 90 degrees counter-clockwise.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_sprite_info {
  /** Sprite name. For directory inputs this is the relative path with forward slashes and no extension. */
  const char* name;
  /** Name of the page that contains this sprite. */
  const char* page_name;
  /** Index of the page that contains this sprite. */
  int32_t page_index;
  /** Pixel rectangle on the page. Width and height are swapped when rotated is 1. */
  ris_atlas_packer_rect rect;
  /** 1 if the sprite was rotated 90 degrees clockwise when packed. */
  uint32_t rotated;
  /** Trim info. trimmed is 0 when the source was packed in full. */
  ris_atlas_packer_trim trim;
  /** Pivot X in 0..1. */
  float pivot_x;
  /** Pivot Y in 0..1. */
  float pivot_y;
  /** Nine-slice borders. enabled is 0 when unset. */
  ris_atlas_packer_nine_slice nine_slice;
  /** FNV-1a 64-bit hash of the source PNG bytes, as 16 lowercase hex digits. */
  const char* hash;
} ris_atlas_packer_sprite_info;

/**
 * @brief One atlas page.
 *
 * String pointers are owned by the atlas and stay valid until the atlas is destroyed.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_page_info {
  /** Page name, for example "sprite_sheet_0". */
  const char* name;
  /** Page image file name, for example "sprite_sheet_0.png". */
  const char* image;
  /** Page width in pixels. */
  int32_t width;
  /** Page height in pixels. */
  int32_t height;
  /** Padding used when this page was packed. */
  int32_t padding;
  /** 1 if the page pixels are premultiplied by alpha. */
  uint32_t premultiplied_alpha;
  /** Color-space metadata. */
  ris_atlas_packer_color_space color_space;
  /** Number of sprites on this page. */
  int32_t sprite_count;
} ris_atlas_packer_page_info;

/** Opaque atlas builder. Create with ris_atlas_packer_builder_create(). */
typedef struct ris_atlas_packer_builder ris_atlas_packer_builder;

/** Opaque packed or loaded atlas. Create with ris_atlas_packer_builder_pack() or ris_atlas_packer_atlas_load(). */
typedef struct ris_atlas_packer_atlas ris_atlas_packer_atlas;

#ifdef __cplusplus
}  // extern "C"
#endif
