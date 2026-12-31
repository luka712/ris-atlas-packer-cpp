#pragma once

// Internal types shared by the C API implementation. Not installed.

#include <stdint.h>

#include <string>
#include <vector>

#include "ris_atlas_packer_types.hpp"

namespace ris_atlas_packer_internal {

constexpr int32_t kMaxPageDimension = 16384;

struct SourceImage {
  std::string name;
  std::string file_name;
  int32_t width = 0;
  int32_t height = 0;
  std::vector<uint8_t> rgba;
};

struct PreparedSprite {
  int32_t source_index = 0;
  int32_t trim_x = 0;
  int32_t trim_y = 0;
  int32_t width = 0;
  int32_t height = 0;
  bool trimmed = false;
};

struct PlacedSprite {
  int32_t prepared_index = 0;
  int32_t page_index = 0;
  int32_t x = 0;
  int32_t y = 0;
  int32_t width = 0;
  int32_t height = 0;
  bool rotated = false;
};

struct PagePixels {
  std::string name;
  std::string file_name;
  std::string file_path;
  int32_t width = 0;
  int32_t height = 0;
  int32_t padding = 0;
  int32_t sprite_count = 0;
  std::vector<uint8_t> rgba;
};

struct SpriteRecord {
  std::string name;
  std::string file_name;
  std::string page_name;
  int32_t page_index = 0;
  ris_atlas_packer_rect source_rect{};
  float u0 = 0.0f;
  float u1 = 0.0f;
  float v0 = 0.0f;
  float v1 = 0.0f;
  bool rotated = false;
  bool trimmed = false;
  int32_t original_width = 0;
  int32_t original_height = 0;
  int32_t trim_offset_x = 0;
  int32_t trim_offset_y = 0;
};

struct PageRecord {
  std::string name;
  std::string file_name;
  std::string file_path;
  int32_t width = 0;
  int32_t height = 0;
  int32_t padding = 0;
  std::string format = "PNG";
  int32_t sprite_count = 0;
};

ris_atlas_packer_error LoadPngFile(const char* path, SourceImage& out_image);

ris_atlas_packer_error WritePngFile(const char* path, int32_t width, int32_t height,
                                    const uint8_t* rgba);

ris_atlas_packer_error WriteAtlasJson(const char* path, const std::vector<PageRecord>& pages,
                                      const std::vector<SpriteRecord>& sprites);

ris_atlas_packer_error ReadAtlasJson(const char* path, std::vector<PageRecord>& pages,
                                     std::vector<SpriteRecord>& sprites);

bool IsPowerOfTwo(int32_t value);

int32_t NextPowerOfTwo(int32_t value);

}  // namespace ris_atlas_packer_internal
