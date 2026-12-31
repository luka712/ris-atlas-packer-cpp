#pragma once

/**
 * @file error_code.hpp
 * @brief ris_atlas_packer::ErrorCode, the C++ counterpart of ris_atlas_packer_error.
 *
 * @note AI-generated documentation.
 */

#include <stdint.h>

namespace ris_atlas_packer {

/**
 * @brief Result code of the C++ API. Values match ris_atlas_packer_error.
 *
 * The C++ API returns these codes and does not throw.
 *
 * @note AI-generated documentation.
 */
enum class ErrorCode : uint32_t {
  /** RIS_ATLAS_PACKER_SUCCESS. */
  Success = 0,
  /** RIS_ATLAS_PACKER_INVALID_ARGUMENT. */
  InvalidArgument = 1,
  /** RIS_ATLAS_PACKER_FILE_NOT_FOUND. */
  FileNotFound = 2,
  /** RIS_ATLAS_PACKER_FILE_OPEN_FAILED. */
  FileOpenFailed = 3,
  /** RIS_ATLAS_PACKER_FILE_READ_ERROR. */
  FileReadError = 4,
  /** RIS_ATLAS_PACKER_FILE_WRITE_ERROR. */
  FileWriteError = 5,
  /** RIS_ATLAS_PACKER_UNSUPPORTED_FORMAT. */
  UnsupportedFormat = 6,
  /** RIS_ATLAS_PACKER_IMAGE_TOO_LARGE. */
  ImageTooLarge = 7,
  /** RIS_ATLAS_PACKER_PARSE_ERROR. */
  ParseError = 8,
  /** RIS_ATLAS_PACKER_OUT_OF_MEMORY. */
  OutOfMemory = 9,
  /** RIS_ATLAS_PACKER_DUPLICATE_NAME. */
  DuplicateName = 10,
  /** RIS_ATLAS_PACKER_NOT_FOUND. */
  NotFound = 11,
  /** RIS_ATLAS_PACKER_UNSUPPORTED_VERSION. */
  UnsupportedVersion = 12,
};

}  // namespace ris_atlas_packer
