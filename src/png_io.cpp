#include <stdio.h>

#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

#include "atlas_internal.hpp"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb/stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

namespace ris_atlas_packer_internal {

namespace {

bool HasPngSignature(const uint8_t* bytes, size_t size) {
  static const uint8_t kSignature[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
  if (size < 8) {
    return false;
  }
  for (int i = 0; i < 8; ++i) {
    if (bytes[i] != kSignature[i]) {
      return false;
    }
  }
  return true;
}

bool ReadEntireFile(const char* path, std::vector<uint8_t>& out_bytes,
                    ris_atlas_packer_error& out_error) {
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    out_error = RIS_ATLAS_PACKER_FILE_OPEN_FAILED;
    return false;
  }
  input.seekg(0, std::ios::end);
  const std::streamoff size = input.tellg();
  if (size < 0) {
    out_error = RIS_ATLAS_PACKER_FILE_READ_ERROR;
    return false;
  }
  input.seekg(0, std::ios::beg);
  out_bytes.resize(static_cast<size_t>(size));
  if (size > 0) {
    input.read(reinterpret_cast<char*>(out_bytes.data()), size);
    if (!input) {
      out_error = RIS_ATLAS_PACKER_FILE_READ_ERROR;
      return false;
    }
  }
  out_error = RIS_ATLAS_PACKER_SUCCESS;
  return true;
}

}  // namespace

ris_atlas_packer_error LoadPngFile(const char* path, SourceImage& out_image) {
  if (path == nullptr || path[0] == '\0') {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }

  std::vector<uint8_t> bytes;
  ris_atlas_packer_error read_error = RIS_ATLAS_PACKER_SUCCESS;
  if (!ReadEntireFile(path, bytes, read_error)) {
    // Distinguish a missing file from an unreadable one.
    std::ifstream probe(path, std::ios::binary);
    if (!probe) {
      return RIS_ATLAS_PACKER_FILE_NOT_FOUND;
    }
    return read_error;
  }

  if (!HasPngSignature(bytes.data(), bytes.size())) {
    return RIS_ATLAS_PACKER_UNSUPPORTED_FORMAT;
  }

  int width = 0;
  int height = 0;
  int channels = 0;
  unsigned char* pixels = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()),
                                                &width, &height, &channels, 4);
  if (pixels == nullptr || width <= 0 || height <= 0) {
    if (pixels != nullptr) {
      stbi_image_free(pixels);
    }
    return RIS_ATLAS_PACKER_FILE_READ_ERROR;
  }

  out_image.width = width;
  out_image.height = height;
  out_image.rgba.assign(pixels,
                        pixels + static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
  out_image.hash = HashBytes(bytes.data(), bytes.size());
  stbi_image_free(pixels);
  return RIS_ATLAS_PACKER_SUCCESS;
}

std::string HashBytes(const uint8_t* bytes, size_t size) {
  uint64_t hash = 14695981039346656037ull;
  for (size_t i = 0; i < size; ++i) {
    hash ^= bytes[i];
    hash *= 1099511628211ull;
  }
  char text[17];
  std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(hash));
  return text;
}

const char* ColorSpaceName(ris_atlas_packer_color_space color_space) {
  if (color_space == RIS_ATLAS_PACKER_COLOR_SPACE_LINEAR) {
    return "linear";
  }
  return "srgb";
}

ris_atlas_packer_error WritePngFile(const char* path, int32_t width, int32_t height,
                                    const uint8_t* rgba) {
  if (path == nullptr || rgba == nullptr || width <= 0 || height <= 0) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  const int stride = width * 4;
  if (stbi_write_png(path, width, height, 4, rgba, stride) == 0) {
    return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
  }
  return RIS_ATLAS_PACKER_SUCCESS;
}

bool IsPowerOfTwo(int32_t value) {
  return value > 0 && (value & (value - 1)) == 0;
}

int32_t NextPowerOfTwo(int32_t value) {
  if (value <= 1) {
    return 1;
  }
  int32_t result = 1;
  while (result < value) {
    if (result > kMaxPageDimension / 2) {
      return kMaxPageDimension;
    }
    result *= 2;
  }
  return result;
}

}  // namespace ris_atlas_packer_internal
