#pragma once

/**
 * @file ris_atlas_packer.hpp
 * @brief Public C API of ris_atlas_packer: pack PNG sprites into atlas pages and read the atlas
 * description.
 *
 * Stable C ABI, callable from C# via P/Invoke. Functions return ris_atlas_packer_error and do not
 * throw.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

#include "macros.hpp"
#include "ris_atlas_packer_types.hpp"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Fill @p options with the library defaults.
 * @param options Options to initialize. Ignored when null.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_atlas_packer_options_init(ris_atlas_packer_options* options);

/**
 * @brief Return a short English message for an error code.
 * @param error Error code.
 * @return Static string. Never null.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
const char* ris_atlas_packer_error_string(ris_atlas_packer_error error);

/**
 * @brief Create an atlas builder.
 * @param options Packing options, or null to use the defaults.
 * @param out_builder Receives the builder. Destroy it with ris_atlas_packer_builder_destroy().
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error if the options are invalid.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_builder_create(const ris_atlas_packer_options* options,
                                                       ris_atlas_packer_builder** out_builder);

/**
 * @brief Destroy a builder. A null pointer is ignored.
 * @param builder Builder to destroy.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_atlas_packer_builder_destroy(ris_atlas_packer_builder* builder);

/**
 * @brief Load a PNG file and add it to the builder.
 *
 * The sprite name is the file name without its extension, unless @p sprite_name is non-null.
 *
 * @param builder Builder.
 * @param path Path to a .png file.
 * @param sprite_name Optional sprite name. Null uses the file stem.
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_builder_add_png_file(ris_atlas_packer_builder* builder,
                                                             const char* path,
                                                             const char* sprite_name);

/**
 * @brief Add every .png file in a directory.
 *
 * Files are added in file-name order so the packed layout is deterministic. Non-PNG files are
 * skipped.
 *
 * @param builder Builder.
 * @param path Directory path.
 * @param recursive When non-zero, include subdirectories.
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_builder_add_directory(ris_atlas_packer_builder* builder,
                                                              const char* path, uint32_t recursive);

/**
 * @brief Pack every added sprite and render the atlas pages in memory.
 * @param builder Builder. Must contain at least one sprite.
 * @param out_atlas Receives the atlas. Destroy it with ris_atlas_packer_atlas_destroy().
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_builder_pack(ris_atlas_packer_builder* builder,
                                                     ris_atlas_packer_atlas** out_atlas);

/**
 * @brief Write atlas page PNGs and the JSON description into a directory.
 *
 * Creates the directory when it does not exist. Writes "<sheet_name>_<i>.png" for each page and
 * "<bundle_name>.json" for the description. The JSON schema matches RisSpriteToolkit bundles,
 * with optional trim and rotation fields.
 *
 * @param atlas Packed atlas. A loaded atlas that has no pixel data cannot be written.
 * @param directory Output directory.
 * @param bundle_name Description file name without the .json extension.
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_atlas_write(const ris_atlas_packer_atlas* atlas,
                                                    const char* directory, const char* bundle_name);

/**
 * @brief Read an atlas description JSON file into memory.
 *
 * Page PNG files are not loaded. The returned atlas can be queried, and cannot be written back
 * until it is packed again.
 *
 * @param json_path Path to the description file.
 * @param out_atlas Receives the atlas. Destroy it with ris_atlas_packer_atlas_destroy().
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_atlas_load(const char* json_path,
                                                   ris_atlas_packer_atlas** out_atlas);

/**
 * @brief Destroy an atlas. A null pointer is ignored.
 * @param atlas Atlas to destroy.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
void ris_atlas_packer_atlas_destroy(ris_atlas_packer_atlas* atlas);

/**
 * @brief Number of pages in the atlas. Returns 0 when @p atlas is null.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
int32_t ris_atlas_packer_atlas_page_count(const ris_atlas_packer_atlas* atlas);

/**
 * @brief Read one page.
 * @param atlas Atlas.
 * @param page_index Page index in [0, page_count).
 * @param out_page Receives the page info.
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_atlas_get_page(const ris_atlas_packer_atlas* atlas,
                                                       int32_t page_index,
                                                       ris_atlas_packer_page_info* out_page);

/**
 * @brief Number of sprites in the atlas. Returns 0 when @p atlas is null.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
int32_t ris_atlas_packer_atlas_sprite_count(const ris_atlas_packer_atlas* atlas);

/**
 * @brief Read one sprite by index.
 * @param atlas Atlas.
 * @param sprite_index Sprite index in [0, sprite_count).
 * @param out_sprite Receives the sprite info.
 * @return RIS_ATLAS_PACKER_SUCCESS, or an error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_atlas_get_sprite(const ris_atlas_packer_atlas* atlas,
                                                         int32_t sprite_index,
                                                         ris_atlas_packer_sprite_info* out_sprite);

/**
 * @brief Find a sprite by name.
 * @param atlas Atlas.
 * @param name Sprite name.
 * @param out_sprite Receives the sprite info.
 * @return RIS_ATLAS_PACKER_SUCCESS, RIS_ATLAS_PACKER_NOT_FOUND, or another error.
 *
 * @note AI-generated documentation.
 */
API_EXPORT
ris_atlas_packer_error ris_atlas_packer_atlas_find_sprite(const ris_atlas_packer_atlas* atlas,
                                                          const char* name,
                                                          ris_atlas_packer_sprite_info* out_sprite);

#ifdef __cplusplus
}  // extern "C"
#endif
