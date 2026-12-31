// Thin C++ layer wrapping only the ris_atlas_packer C API.

#include "ris-atlas-packer/atlas_builder.hpp"

#include "ris_atlas_packer.hpp"

namespace ris_atlas_packer {

AtlasBuilder::AtlasBuilder(const PackOptions& options) {
  ris_atlas_packer_options c_options{};
  ris_atlas_packer_options_init(&c_options);
  c_options.max_width = options.max_width;
  c_options.max_height = options.max_height;
  c_options.padding = options.padding;
  c_options.power_of_two = options.power_of_two ? 1u : 0u;
  c_options.trim = options.trim ? 1u : 0u;
  c_options.allow_rotation = options.allow_rotation ? 1u : 0u;
  c_options.sheet_name = options.sheet_name.c_str();
  c_options.pivot_x = options.pivot_x;
  c_options.pivot_y = options.pivot_y;
  c_options.premultiply_alpha = options.premultiply_alpha ? 1u : 0u;
  c_options.color_space = static_cast<ris_atlas_packer_color_space>(options.color_space);
  c_options.group_animations = options.group_animations ? 1u : 0u;
  last_error_ = static_cast<ErrorCode>(ris_atlas_packer_builder_create(&c_options, &builder_));
}

AtlasBuilder::AtlasBuilder(AtlasBuilder&& other) noexcept
    : builder_(other.builder_), last_error_(other.last_error_) {
  other.builder_ = nullptr;
  other.last_error_ = ErrorCode::InvalidArgument;
}

AtlasBuilder& AtlasBuilder::operator=(AtlasBuilder&& other) noexcept {
  if (this != &other) {
    ris_atlas_packer_builder_destroy(builder_);
    builder_ = other.builder_;
    last_error_ = other.last_error_;
    other.builder_ = nullptr;
    other.last_error_ = ErrorCode::InvalidArgument;
  }
  return *this;
}

AtlasBuilder::~AtlasBuilder() {
  ris_atlas_packer_builder_destroy(builder_);
}

bool AtlasBuilder::IsValid() const noexcept {
  return builder_ != nullptr;
}

ErrorCode AtlasBuilder::GetLastError() const noexcept {
  return last_error_;
}

ErrorCode AtlasBuilder::AddPngFile(const char* path, const char* sprite_name) {
  if (builder_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  return static_cast<ErrorCode>(ris_atlas_packer_builder_add_png_file(builder_, path, sprite_name));
}

ErrorCode AtlasBuilder::AddDirectory(const char* path, bool recursive) {
  if (builder_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  return static_cast<ErrorCode>(
      ris_atlas_packer_builder_add_directory(builder_, path, recursive ? 1u : 0u));
}

ErrorCode AtlasBuilder::SetPivot(const char* sprite_name, float pivot_x, float pivot_y) {
  if (builder_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  return static_cast<ErrorCode>(
      ris_atlas_packer_builder_set_pivot(builder_, sprite_name, pivot_x, pivot_y));
}

ErrorCode AtlasBuilder::SetNineSlice(const char* sprite_name, int32_t left, int32_t top,
                                     int32_t right, int32_t bottom) {
  if (builder_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  return static_cast<ErrorCode>(
      ris_atlas_packer_builder_set_nine_slice(builder_, sprite_name, left, top, right, bottom));
}

ErrorCode AtlasBuilder::MatchesFile(const char* json_path, bool& out_match) const {
  if (builder_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  uint32_t match = 0;
  const ErrorCode error =
      static_cast<ErrorCode>(ris_atlas_packer_builder_matches_file(builder_, json_path, &match));
  if (error == ErrorCode::Success) {
    out_match = match != 0;
  }
  return error;
}

ErrorCode AtlasBuilder::Pack(Atlas& atlas) {
  if (builder_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  ris_atlas_packer_atlas* packed = nullptr;
  const ErrorCode error = static_cast<ErrorCode>(ris_atlas_packer_builder_pack(builder_, &packed));
  if (error != ErrorCode::Success) {
    return error;
  }
  ris_atlas_packer_atlas_destroy(atlas.atlas_);
  atlas.atlas_ = packed;
  return ErrorCode::Success;
}

}  // namespace ris_atlas_packer
