#pragma once

/**
 * @file atlas_builder.hpp
 * @brief ris_atlas_packer::AtlasBuilder, which collects PNG sprites and packs them.
 *
 * @note AI-generated documentation.
 */

#include "../macros.hpp"
#include "atlas.hpp"
#include "error_code.hpp"
#include "pack_options.hpp"

struct ris_atlas_packer_builder;

namespace ris_atlas_packer {

/**
 * @brief Move-only builder. Wraps the C builder and does not throw.
 *
 * Construction stores the options. If the options are invalid, IsValid() is false and
 * GetLastError() returns the error. Add and Pack methods return ErrorCode.
 *
 * @note AI-generated documentation.
 */
class API_EXPORT AtlasBuilder {
 public:
  /**
   * @brief Create a builder with the given options.
   * @param options Packing options. Defaults match RisSpriteToolkit: 2048x2048 pages, padding 1.
   */
  explicit AtlasBuilder(const PackOptions& options = PackOptions());

  AtlasBuilder(const AtlasBuilder&) = delete;
  AtlasBuilder& operator=(const AtlasBuilder&) = delete;

  /**
   * @brief Move constructor. The source builder becomes empty.
   * @param other Builder to move from.
   */
  AtlasBuilder(AtlasBuilder&& other) noexcept;

  /**
   * @brief Move assignment. The source builder becomes empty.
   * @param other Builder to move from.
   * @return *this.
   */
  AtlasBuilder& operator=(AtlasBuilder&& other) noexcept;

  /** @brief Destroy the builder and release its C handle. */
  ~AtlasBuilder();

  /**
   * @brief True when the builder was created successfully.
   * @return True if a handle is held.
   *
   * @note AI-generated documentation.
   */
  bool IsValid() const noexcept;

  /**
   * @brief Error from construction, or Success.
   * @return Last construction error.
   *
   * @note AI-generated documentation.
   */
  ErrorCode GetLastError() const noexcept;

  /**
   * @brief Load a PNG and add it.
   * @param path Path to a .png file.
   * @param sprite_name Optional name. Null uses the file stem.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode AddPngFile(const char* path, const char* sprite_name = nullptr);

  /**
   * @brief Add every .png in a directory, sorted by file name.
   * @param path Directory path.
   * @param recursive Include subdirectories when true.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode AddDirectory(const char* path, bool recursive = false);

  /**
   * @brief Set the pivot of a sprite that has already been added.
   * @param sprite_name Sprite name.
   * @param pivot_x Pivot X in 0..1.
   * @param pivot_y Pivot Y in 0..1.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode SetPivot(const char* sprite_name, float pivot_x, float pivot_y);

  /**
   * @brief Set nine-slice borders of a sprite that has already been added.
   * @param sprite_name Sprite name.
   * @param left Left border in pixels.
   * @param top Top border in pixels.
   * @param right Right border in pixels.
   * @param bottom Bottom border in pixels.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode SetNineSlice(const char* sprite_name, int32_t left, int32_t top, int32_t right,
                         int32_t bottom);

  /**
   * @brief True when an existing description matches the current inputs and options.
   * @param json_path Existing description file.
   * @param out_match Receives true when a rebuild can be skipped.
   * @return Success, or an error if the file cannot be read.
   *
   * @note AI-generated documentation.
   */
  ErrorCode MatchesFile(const char* json_path, bool& out_match) const;

  /**
   * @brief Pack the added sprites into @p atlas.
   * @param atlas Receives the packed atlas. Replaced on success.
   * @return Success, or an error code.
   *
   * @note AI-generated documentation.
   */
  ErrorCode Pack(Atlas& atlas);

 private:
  ris_atlas_packer_builder* builder_ = nullptr;
  ErrorCode last_error_ = ErrorCode::Success;
};

}  // namespace ris_atlas_packer
