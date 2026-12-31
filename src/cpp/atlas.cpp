// Thin C++ layer wrapping only the ris_atlas_packer C API.

#include "ris-atlas-packer/atlas.hpp"

#include "ris_atlas_packer.hpp"

namespace ris_atlas_packer {

namespace {

Sprite ToSprite(const ris_atlas_packer_sprite_info& info) {
  Sprite sprite;
  sprite.name = info.name != nullptr ? info.name : "";
  sprite.file_name = info.file_name != nullptr ? info.file_name : "";
  sprite.page_name = info.page_name != nullptr ? info.page_name : "";
  sprite.page_index = info.page_index;
  sprite.source_rect.x = info.source_rect.x;
  sprite.source_rect.y = info.source_rect.y;
  sprite.source_rect.width = info.source_rect.width;
  sprite.source_rect.height = info.source_rect.height;
  sprite.u0 = info.u0;
  sprite.u1 = info.u1;
  sprite.v0 = info.v0;
  sprite.v1 = info.v1;
  sprite.rotated = info.rotated != 0;
  sprite.trimmed = info.trimmed != 0;
  sprite.original_width = info.original_width;
  sprite.original_height = info.original_height;
  sprite.trim_offset_x = info.trim_offset_x;
  sprite.trim_offset_y = info.trim_offset_y;
  return sprite;
}

Page ToPage(const ris_atlas_packer_page_info& info) {
  Page page;
  page.name = info.name != nullptr ? info.name : "";
  page.file_name = info.file_name != nullptr ? info.file_name : "";
  page.file_path = info.file_path != nullptr ? info.file_path : "";
  page.width = info.width;
  page.height = info.height;
  page.padding = info.padding;
  page.format = info.format != nullptr ? info.format : "";
  page.sprite_count = info.sprite_count;
  return page;
}

}  // namespace

Atlas::Atlas(Atlas&& other) noexcept : atlas_(other.atlas_) {
  other.atlas_ = nullptr;
}

Atlas& Atlas::operator=(Atlas&& other) noexcept {
  if (this != &other) {
    ris_atlas_packer_atlas_destroy(atlas_);
    atlas_ = other.atlas_;
    other.atlas_ = nullptr;
  }
  return *this;
}

Atlas::~Atlas() {
  ris_atlas_packer_atlas_destroy(atlas_);
}

ErrorCode Atlas::Load(const char* json_path) {
  ris_atlas_packer_atlas_destroy(atlas_);
  atlas_ = nullptr;
  ris_atlas_packer_atlas* loaded = nullptr;
  const ErrorCode error = static_cast<ErrorCode>(ris_atlas_packer_atlas_load(json_path, &loaded));
  if (error == ErrorCode::Success) {
    atlas_ = loaded;
  }
  return error;
}

ErrorCode Atlas::Write(const char* directory, const char* bundle_name) const {
  if (atlas_ == nullptr) {
    return ErrorCode::InvalidArgument;
  }
  return static_cast<ErrorCode>(ris_atlas_packer_atlas_write(atlas_, directory, bundle_name));
}

bool Atlas::IsValid() const noexcept {
  return atlas_ != nullptr;
}

int32_t Atlas::PageCount() const {
  return ris_atlas_packer_atlas_page_count(atlas_);
}

ErrorCode Atlas::GetPage(int32_t page_index, Page& out_page) const {
  ris_atlas_packer_page_info info{};
  const ErrorCode error =
      static_cast<ErrorCode>(ris_atlas_packer_atlas_get_page(atlas_, page_index, &info));
  if (error == ErrorCode::Success) {
    out_page = ToPage(info);
  }
  return error;
}

int32_t Atlas::SpriteCount() const {
  return ris_atlas_packer_atlas_sprite_count(atlas_);
}

ErrorCode Atlas::GetSprite(int32_t sprite_index, Sprite& out_sprite) const {
  ris_atlas_packer_sprite_info info{};
  const ErrorCode error =
      static_cast<ErrorCode>(ris_atlas_packer_atlas_get_sprite(atlas_, sprite_index, &info));
  if (error == ErrorCode::Success) {
    out_sprite = ToSprite(info);
  }
  return error;
}

ErrorCode Atlas::FindSprite(const char* name, Sprite& out_sprite) const {
  ris_atlas_packer_sprite_info info{};
  const ErrorCode error =
      static_cast<ErrorCode>(ris_atlas_packer_atlas_find_sprite(atlas_, name, &info));
  if (error == ErrorCode::Success) {
    out_sprite = ToSprite(info);
  }
  return error;
}

}  // namespace ris_atlas_packer
