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
  RIS_ATLAS_PACKER_NOT_FOUND = 11
} ris_atlas_packer_error;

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
   * powers of two. When 0, every page is written at max_width by max_height, matching
   * RisSpriteToolkit. Default 0.
   */
  uint32_t power_of_two;
  /**
   * When 1, fully transparent border pixels (alpha == 0) are cropped before packing.
   * The original size and the crop offset are stored on the sprite. Default 0.
   */
  uint32_t trim;
  /**
   * When 1, a sprite may be rotated 90 degrees clockwise if that placement is lower on the
   * page. Default 0, matching RisSpriteToolkit, which never rotates.
   */
  uint32_t allow_rotation;
  /**
   * Base name of the atlas pages. Page i is named "<sheet_name>_<i>". Default "sprite_sheet".
   * Must be set before packing. A null pointer selects the default.
   */
  const char* sheet_name;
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
 * @brief One packed sprite, as stored in the atlas description.
 *
 * String pointers are owned by the atlas and stay valid until the atlas is destroyed.
 *
 * @note AI-generated documentation.
 */
typedef struct ris_atlas_packer_sprite_info {
  /** Sprite name (source file name without extension). */
  const char* name;
  /** Source file name, including the .png extension. */
  const char* file_name;
  /** Name of the page that contains this sprite. */
  const char* page_name;
  /** Index of the page that contains this sprite. */
  int32_t page_index;
  /** Pixel rectangle of the sprite on its page. If rotated, width and height are swapped. */
  ris_atlas_packer_rect source_rect;
  /** Left texture coordinate, source_rect.x / page width. */
  float u0;
  /** Right texture coordinate, (source_rect.x + source_rect.width) / page width. */
  float u1;
  /** Top texture coordinate, source_rect.y / page height. */
  float v0;
  /** Bottom texture coordinate, (source_rect.y + source_rect.height) / page height. */
  float v1;
  /** 1 if the sprite was rotated 90 degrees clockwise when packed. */
  uint32_t rotated;
  /** 1 if transparent borders were cropped. */
  uint32_t trimmed;
  /** Width of the source image before trimming. */
  int32_t original_width;
  /** Height of the source image before trimming. */
  int32_t original_height;
  /** X offset of the trimmed rectangle inside the original image. */
  int32_t trim_offset_x;
  /** Y offset of the trimmed rectangle inside the original image. */
  int32_t trim_offset_y;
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
  /** Page name as stored in the description file (RisSpriteToolkit writes the name without
   * extension). */
  const char* file_name;
  /** Page image file name, for example "sprite_sheet_0.png". */
  const char* file_path;
  /** Page width in pixels. */
  int32_t width;
  /** Page height in pixels. */
  int32_t height;
  /** Padding used when this page was packed. */
  int32_t padding;
  /** Image format. Always "PNG" in version 0.1.0. */
  const char* format;
  /** Number of sprites on this page. */
  int32_t sprite_count;
} ris_atlas_packer_page_info;

/** Opaque atlas builder. Create with ris_atlas_packer_builder_create(). */
typedef struct ris_atlas_packer_builder ris_atlas_packer_builder;

/** Opaque packed or loaded atlas. Create with ris_atlas_packer_builder_pack() or
 * ris_atlas_packer_atlas_load(). */
typedef struct ris_atlas_packer_atlas ris_atlas_packer_atlas;

#ifdef __cplusplus
}  // extern "C"
#endif
