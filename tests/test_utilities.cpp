#include "test_utilities.hpp"

#include <filesystem>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb/stb_image_write.h"

bool WriteSolidPng(const std::string& path, int32_t width, int32_t height, uint8_t r, uint8_t g,
                   uint8_t b, uint8_t a) {
  std::vector<uint8_t> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
  for (size_t i = 0; i < pixels.size(); i += 4) {
    pixels[i] = r;
    pixels[i + 1] = g;
    pixels[i + 2] = b;
    pixels[i + 3] = a;
  }
  return stbi_write_png(path.c_str(), width, height, 4, pixels.data(), width * 4) != 0;
}

bool WriteTrimmedPng(const std::string& path, int32_t width, int32_t height, int32_t rect_x,
                     int32_t rect_y, int32_t rect_w, int32_t rect_h, uint8_t r, uint8_t g,
                     uint8_t b) {
  std::vector<uint8_t> pixels(static_cast<size_t>(width) * static_cast<size_t>(height) * 4, 0);
  for (int32_t y = rect_y; y < rect_y + rect_h; ++y) {
    for (int32_t x = rect_x; x < rect_x + rect_w; ++x) {
      const size_t index =
          (static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)) * 4;
      pixels[index] = r;
      pixels[index + 1] = g;
      pixels[index + 2] = b;
      pixels[index + 3] = 255;
    }
  }
  return stbi_write_png(path.c_str(), width, height, 4, pixels.data(), width * 4) != 0;
}

std::string MakeTempDir(const std::string& prefix) {
  const std::filesystem::path base = std::filesystem::temp_directory_path();
  for (int i = 0; i < 1000; ++i) {
    const std::filesystem::path candidate =
        base / (prefix + "_" + std::to_string(i) + "_" +
                std::to_string(static_cast<long long>(
                    std::filesystem::file_time_type::clock::now().time_since_epoch().count())));
    std::error_code ec;
    if (std::filesystem::create_directory(candidate, ec)) {
      return candidate.string();
    }
  }
  return {};
}

void RemoveTempDir(const std::string& path) {
  std::error_code ec;
  std::filesystem::remove_all(path, ec);
}
