#pragma once

/**
 * @file atlas.hpp
 * @brief ris_atlas_packer::Atlas, a packed or loaded atlas description.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#include "../macros.hpp"
#include "error_code.hpp"
#include "page.hpp"
#include "sprite.hpp"

struct ris_atlas_packer_atlas;

namespace ris_atlas_packer {

/**
 * @brief Move-only atlas. Wraps the C atlas handle and does not throw.
 *
 * A default-constructed atlas is empty. Load() or AtlasBuilder::Pack() fills it.
 * On failure the atlas stays empty (or unchanged, for query methods) and the returned
 * ErrorCode describes the failure.
 *
 * @note AI-generated documentation.
 */
class API_EXPORT Atlas {
 public:
  /** @brief Construct an empty atlas. */
  Atlas() noexcept = default;

  Atlas(const Atlas&) = delete;
  Atlas& operator=(const Atlas&) = delete;

  /**
   * @brief Move constructor. The source atlas becomes empty.
   * @param other Atlas to move from.
   */
  Atlas(Atlas&& other) noexcept;

  /**
   * @brief Move assignment. The source atlas becomes empty.
   * @param other Atlas to move from.
   * @return *this.
   */
  Atlas& operator=(Atlas&& other) noexcept;

  /** @brief Destroy the atlas and release its C handle. */
  ~Atlas();

  /**
   * @brief Read an atlas description JSON file.
   * @param json_path Path to the description file.
   * @return Success, or the error that left this atlas empty.
   *
   * @note AI-generated documentation.
   */
  ErrorCode Load(const char* json_path);

  /**
   * @brief Write page PNGs and the JSON description.
   * @param directory Output directory.
   * @param bundle_name Description file name without the .json extension.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode Write(const char* directory, const char* bundle_name) const;

  /**
   * @brief True when this object owns a packed or loaded atlas.
   * @return True if a handle is held.
   *
   * @note AI-generated documentation.
   */
  bool IsValid() const noexcept;

  /**
   * @brief Number of pages. Zero when the atlas is empty.
   * @return Page count.
   *
   * @note AI-generated documentation.
   */
  int32_t PageCount() const;

  /**
   * @brief Copy one page description.
   * @param page_index Page index.
   * @param out_page Receives the page. Unchanged on failure.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode GetPage(int32_t page_index, Page& out_page) const;

  /**
   * @brief Number of sprites. Zero when the atlas is empty.
   * @return Sprite count.
   *
   * @note AI-generated documentation.
   */
  int32_t SpriteCount() const;

  /**
   * @brief Copy one sprite by index.
   * @param sprite_index Sprite index.
   * @param out_sprite Receives the sprite. Unchanged on failure.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode GetSprite(int32_t sprite_index, Sprite& out_sprite) const;

  /**
   * @brief Find a sprite by name.
   * @param name Sprite name.
   * @param out_sprite Receives the sprite. Unchanged on failure.
   * @return Success, NotFound, or another error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode FindSprite(const char* name, Sprite& out_sprite) const;

  /**
   * @brief Compute texture coordinates for a sprite.
   * @param name Sprite name.
   * @param out_uv Receives the coordinates. Unchanged on failure.
   * @return Success, NotFound, or another error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode SpriteUv(const char* name, Uv& out_uv) const;

  /**
   * @brief Number of animations. Zero when the atlas is empty.
   * @return Animation count.
   *
   * @note AI-generated documentation.
   */
  int32_t AnimationCount() const;

  /**
   * @brief Read one animation name and frame count.
   * @param animation_index Animation index.
   * @param out_name Receives the animation name.
   * @param out_frame_count Receives the frame count.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode GetAnimation(int32_t animation_index, std::string& out_name,
                         int32_t& out_frame_count) const;

  /**
   * @brief Read one animation frame sprite name.
   * @param animation_name Animation name.
   * @param frame_index Frame index.
   * @param out_sprite_name Receives the sprite name.
   * @return Success, NotFound, or another error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode GetAnimationFrame(const char* animation_name, int32_t frame_index,
                              std::string& out_sprite_name) const;

 private:
  friend class AtlasBuilder;

  ris_atlas_packer_atlas* atlas_ = nullptr;
};

}  // namespace ris_atlas_packer
