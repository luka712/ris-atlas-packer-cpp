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

namespace ris_atlas_packer {

/**
 * @brief Atlas page name, image file, size and padding.
 *
 * @note AI-generated documentation.
 */
struct API_EXPORT Page {
  /** Page name, for example "sprite_sheet_0". */
  std::string name;
  /** Page name stored in the description file. */
  std::string file_name;
  /** Page image file name, for example "sprite_sheet_0.png". */
  std::string file_path;
  /** Page width in pixels. */
  int32_t width = 0;
  /** Page height in pixels. */
  int32_t height = 0;
  /** Padding used when the page was packed. */
  int32_t padding = 0;
  /** Image format. "PNG" in version 0.1.0. */
  std::string format;
  /** Number of sprites on this page. */
  int32_t sprite_count = 0;
};

}  // namespace ris_atlas_packer
