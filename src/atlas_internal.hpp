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
  std::string hash;
  int32_t width = 0;
  int32_t height = 0;
  std::vector<uint8_t> rgba;
  bool pivot_set = false;
  float pivot_x = 0.5f;
  float pivot_y = 0.5f;
  bool nine_slice_set = false;
  int32_t nine_left = 0;
  int32_t nine_top = 0;
  int32_t nine_right = 0;
  int32_t nine_bottom = 0;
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
  std::string image;
  int32_t width = 0;
  int32_t height = 0;
  int32_t padding = 0;
  int32_t sprite_count = 0;
  bool premultiplied_alpha = false;
  ris_atlas_packer_color_space color_space = RIS_ATLAS_PACKER_COLOR_SPACE_SRGB;
  std::vector<uint8_t> rgba;
};

struct SpriteRecord {
  std::string name;
  std::string page_name;
  std::string hash;
  int32_t page_index = 0;
  ris_atlas_packer_rect rect{};
  bool rotated = false;
  bool trimmed = false;
  int32_t trim_x = 0;
  int32_t trim_y = 0;
  int32_t original_width = 0;
  int32_t original_height = 0;
  float pivot_x = 0.5f;
  float pivot_y = 0.5f;
  bool nine_slice_set = false;
  int32_t nine_left = 0;
  int32_t nine_top = 0;
  int32_t nine_right = 0;
  int32_t nine_bottom = 0;
};

struct PageRecord {
  std::string name;
  std::string image;
  int32_t width = 0;
  int32_t height = 0;
  int32_t padding = 0;
  bool premultiplied_alpha = false;
  ris_atlas_packer_color_space color_space = RIS_ATLAS_PACKER_COLOR_SPACE_SRGB;
  int32_t sprite_count = 0;
};

struct AnimationRecord {
  std::string name;
  std::vector<std::string> frames;
};

struct OptionsRecord {
  int32_t max_width = 2048;
  int32_t max_height = 2048;
  int32_t padding = 1;
  bool power_of_two = false;
  bool trim = false;
  bool allow_rotation = false;
  std::string sheet_name = "sprite_sheet";
  float pivot_x = 0.5f;
  float pivot_y = 0.5f;
  bool premultiply_alpha = false;
  ris_atlas_packer_color_space color_space = RIS_ATLAS_PACKER_COLOR_SPACE_SRGB;
  bool group_animations = true;
  bool present = false;
};

struct AtlasDocument {
  std::vector<PageRecord> pages;
  std::vector<SpriteRecord> sprites;
  std::vector<AnimationRecord> animations;
  OptionsRecord options;
};

ris_atlas_packer_error LoadPngFile(const char* path, SourceImage& out_image);

ris_atlas_packer_error WritePngFile(const char* path, int32_t width, int32_t height,
                                    const uint8_t* rgba);

std::string HashBytes(const uint8_t* bytes, size_t size);

ris_atlas_packer_error WriteAtlasJson(const char* path, const AtlasDocument& document);

ris_atlas_packer_error ReadAtlasJson(const char* path, AtlasDocument& document);

void BuildAnimations(const std::vector<SpriteRecord>& sprites,
                     std::vector<AnimationRecord>& animations);

bool IsPowerOfTwo(int32_t value);

int32_t NextPowerOfTwo(int32_t value);

const char* ColorSpaceName(ris_atlas_packer_color_space color_space);

}  // namespace ris_atlas_packer_internal
