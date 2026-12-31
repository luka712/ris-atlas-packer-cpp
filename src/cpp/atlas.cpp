// Thin C++ layer wrapping only the ris_atlas_packer C API.

#include "ris-atlas-packer/atlas.hpp"

#include "ris_atlas_packer.hpp"

namespace ris_atlas_packer {

namespace {

Sprite ToSprite(const ris_atlas_packer_sprite_info& info) {
  Sprite sprite;
  sprite.name = info.name != nullptr ? info.name : "";
  sprite.page_name = info.page_name != nullptr ? info.page_name : "";
  sprite.page_index = info.page_index;
  sprite.rect.x = info.rect.x;
  sprite.rect.y = info.rect.y;
  sprite.rect.width = info.rect.width;
  sprite.rect.height = info.rect.height;
  sprite.rotated = info.rotated != 0;
  sprite.trim.trimmed = info.trim.trimmed != 0;
  sprite.trim.x = info.trim.x;
  sprite.trim.y = info.trim.y;
  sprite.trim.original_width = info.trim.original_width;
  sprite.trim.original_height = info.trim.original_height;
  sprite.pivot_x = info.pivot_x;
  sprite.pivot_y = info.pivot_y;
  sprite.nine_slice.enabled = info.nine_slice.enabled != 0;
  sprite.nine_slice.left = info.nine_slice.left;
  sprite.nine_slice.top = info.nine_slice.top;
  sprite.nine_slice.right = info.nine_slice.right;
  sprite.nine_slice.bottom = info.nine_slice.bottom;
  sprite.hash = info.hash != nullptr ? info.hash : "";
  return sprite;
}

Page ToPage(const ris_atlas_packer_page_info& info) {
  Page page;
  page.name = info.name != nullptr ? info.name : "";
  page.image = info.image != nullptr ? info.image : "";
  page.width = info.width;
  page.height = info.height;
  page.padding = info.padding;
  page.premultiplied_alpha = info.premultiplied_alpha != 0;
  page.color_space = static_cast<ColorSpace>(info.color_space);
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

ErrorCode Atlas::SpriteUv(const char* name, Uv& out_uv) const {
  ris_atlas_packer_uv uv{};
  const ErrorCode error = static_cast<ErrorCode>(ris_atlas_packer_atlas_sprite_uv(atlas_, name, &uv));
  if (error == ErrorCode::Success) {
    out_uv.u0 = uv.u0;
    out_uv.v0 = uv.v0;
    out_uv.u1 = uv.u1;
    out_uv.v1 = uv.v1;
  }
  return error;
}

int32_t Atlas::AnimationCount() const { return ris_atlas_packer_atlas_animation_count(atlas_); }

ErrorCode Atlas::GetAnimation(int32_t animation_index, std::string& out_name,
                              int32_t& out_frame_count) const {
  const char* name = nullptr;
  int32_t frame_count = 0;
  const ErrorCode error = static_cast<ErrorCode>(
      ris_atlas_packer_atlas_get_animation(atlas_, animation_index, &name, &frame_count));
  if (error == ErrorCode::Success) {
    out_name = name != nullptr ? name : "";
    out_frame_count = frame_count;
  }
  return error;
}

ErrorCode Atlas::GetAnimationFrame(const char* animation_name, int32_t frame_index,
                                   std::string& out_sprite_name) const {
  const char* sprite_name = nullptr;
  const ErrorCode error = static_cast<ErrorCode>(ris_atlas_packer_atlas_get_animation_frame(
      atlas_, animation_name, frame_index, &sprite_name));
  if (error == ErrorCode::Success) {
    out_sprite_name = sprite_name != nullptr ? sprite_name : "";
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
