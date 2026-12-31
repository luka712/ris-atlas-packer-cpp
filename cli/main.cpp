#include <stdio.h>
#include <stdlib.h>

#include <filesystem>
#include <string>
#include <vector>

#include "ris-atlas-packer/ris_atlas_packer.hpp"
#include "ris_atlas_packer.hpp"

namespace {

void PrintUsage() {
  std::printf(
      "ris-atlas-packer - pack PNG images into a texture atlas\n"
      "\n"
      "Usage:\n"
      "  ris-atlas-packer --output <dir> [options] <png-or-folder>...\n"
      "\n"
      "Options:\n"
      "  --output <dir>         Output directory (required)\n"
      "  --name <bundle>        Description file name without .json (default: atlas)\n"
      "  --max-size <n>         Maximum page width and height (default: 2048)\n"
      "  --max-width <n>        Maximum page width (default: 2048)\n"
      "  --max-height <n>       Maximum page height (default: 2048)\n"
      "  --padding <n>          Padding in pixels (default: 1)\n"
      "  --power-of-two         Shrink each page to a power-of-two size\n"
      "  --trim                 Crop fully transparent borders\n"
      "  --rotate               Allow 90 degree clockwise rotation\n"
      "  --recursive            Recurse into input folders\n"
      "  --sheet-name <name>    Page base name (default: sprite_sheet)\n"
      "  --help                 Show this help\n");
}

bool ParseInt(const char* text, int32_t& out_value) {
  if (text == nullptr || text[0] == '\0') {
    return false;
  }
  char* end = nullptr;
  const long value = std::strtol(text, &end, 10);
  if (end == text || *end != '\0' || value < 0 || value > 16384) {
    return false;
  }
  out_value = static_cast<int32_t>(value);
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  ris_atlas_packer::PackOptions options;
  std::string output_dir;
  std::string bundle_name = "atlas";
  bool recursive = false;
  std::vector<std::string> inputs;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      PrintUsage();
      return 0;
    }
    if (arg == "--output" || arg == "--name" || arg == "--max-size" || arg == "--max-width" ||
        arg == "--max-height" || arg == "--padding" || arg == "--sheet-name") {
      if (i + 1 >= argc) {
        std::fprintf(stderr, "Missing value for %s\n", arg.c_str());
        return 1;
      }
      const char* value = argv[++i];
      if (arg == "--output") {
        output_dir = value;
      } else if (arg == "--name") {
        bundle_name = value;
      } else if (arg == "--sheet-name") {
        options.sheet_name = value;
      } else {
        int32_t number = 0;
        if (!ParseInt(value, number)) {
          std::fprintf(stderr, "Invalid number for %s: %s\n", arg.c_str(), value);
          return 1;
        }
        if (arg == "--max-size") {
          options.max_width = number;
          options.max_height = number;
        } else if (arg == "--max-width") {
          options.max_width = number;
        } else if (arg == "--max-height") {
          options.max_height = number;
        } else {
          options.padding = number;
        }
      }
      continue;
    }
    if (arg == "--power-of-two") {
      options.power_of_two = true;
      continue;
    }
    if (arg == "--trim") {
      options.trim = true;
      continue;
    }
    if (arg == "--rotate") {
      options.allow_rotation = true;
      continue;
    }
    if (arg == "--recursive") {
      recursive = true;
      continue;
    }
    if (!arg.empty() && arg[0] == '-') {
      std::fprintf(stderr, "Unknown option: %s\n", arg.c_str());
      return 1;
    }
    inputs.push_back(arg);
  }

  if (output_dir.empty() || inputs.empty()) {
    PrintUsage();
    return 1;
  }

  ris_atlas_packer::AtlasBuilder builder(options);
  if (!builder.IsValid()) {
    std::fprintf(stderr, "Invalid packing options\n");
    return 1;
  }

  for (const std::string& input : inputs) {
    std::error_code ec;
    ris_atlas_packer::ErrorCode error = ris_atlas_packer::ErrorCode::Success;
    if (std::filesystem::is_directory(input, ec)) {
      error = builder.AddDirectory(input.c_str(), recursive);
    } else {
      error = builder.AddPngFile(input.c_str());
    }
    if (error != ris_atlas_packer::ErrorCode::Success) {
      std::fprintf(stderr, "Failed to add %s: %s\n", input.c_str(),
                   ris_atlas_packer_error_string(static_cast<ris_atlas_packer_error>(error)));
      return 1;
    }
  }

  ris_atlas_packer::Atlas atlas;
  const ris_atlas_packer::ErrorCode pack_error = builder.Pack(atlas);
  if (pack_error != ris_atlas_packer::ErrorCode::Success) {
    std::fprintf(stderr, "Pack failed: %s\n",
                 ris_atlas_packer_error_string(static_cast<ris_atlas_packer_error>(pack_error)));
    return 1;
  }

  const ris_atlas_packer::ErrorCode write_error =
      atlas.Write(output_dir.c_str(), bundle_name.c_str());
  if (write_error != ris_atlas_packer::ErrorCode::Success) {
    std::fprintf(stderr, "Write failed: %s\n",
                 ris_atlas_packer_error_string(static_cast<ris_atlas_packer_error>(write_error)));
    return 1;
  }

  std::printf("Wrote %d page(s) and %d sprite(s) to %s\n", atlas.PageCount(), atlas.SpriteCount(),
              output_dir.c_str());
  return 0;
}
