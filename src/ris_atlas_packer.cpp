#include "ris_atlas_packer.hpp"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <new>
#include <string>
#include <vector>

#include "atlas_internal.hpp"

struct ris_atlas_packer_builder {
  ris_atlas_packer_options options{};
  std::string sheet_name;
  std::vector<ris_atlas_packer_internal::SourceImage> images;
};

struct ris_atlas_packer_atlas {
  std::vector<ris_atlas_packer_internal::PageRecord> pages;
  std::vector<ris_atlas_packer_internal::SpriteRecord> sprites;
  std::vector<ris_atlas_packer_internal::PagePixels> pixels;
  bool has_pixels = false;
};

namespace {

using ris_atlas_packer_internal::IsPowerOfTwo;
using ris_atlas_packer_internal::kMaxPageDimension;
using ris_atlas_packer_internal::NextPowerOfTwo;
using ris_atlas_packer_internal::PagePixels;
using ris_atlas_packer_internal::PageRecord;
using ris_atlas_packer_internal::PlacedSprite;
using ris_atlas_packer_internal::PreparedSprite;
using ris_atlas_packer_internal::SourceImage;
using ris_atlas_packer_internal::SpriteRecord;

struct SkylineNode {
  int32_t x = 0;
  int32_t y = 0;
  int32_t width = 0;
};

struct SkylinePage {
  int32_t width = 0;
  int32_t height = 0;
  std::vector<SkylineNode> nodes;
};

bool FitsToNode(const SkylinePage& page, int32_t index, int32_t width, int32_t height,
                int32_t& out_y) {
  out_y = -1;
  if (index < 0 || index >= static_cast<int32_t>(page.nodes.size())) {
    return false;
  }
  const int32_t x = page.nodes[static_cast<size_t>(index)].x;
  if (x + width > page.width) {
    return false;
  }
  int32_t space_width = width;
  int32_t i = index;
  int32_t max_y = page.nodes[static_cast<size_t>(index)].y;
  while (space_width > 0) {
    if (i >= static_cast<int32_t>(page.nodes.size())) {
      return false;
    }
    max_y = std::max(max_y, page.nodes[static_cast<size_t>(i)].y);
    if (max_y + height > page.height) {
      return false;
    }
    space_width -= page.nodes[static_cast<size_t>(i)].width;
    ++i;
  }
  out_y = max_y;
  return true;
}

bool FindPosition(const SkylinePage& page, int32_t width, int32_t height, int32_t& best_x,
                  int32_t& best_y, int32_t& best_index) {
  best_x = -1;
  best_y = page.height + 1;
  best_index = -1;
  for (int32_t i = 0; i < static_cast<int32_t>(page.nodes.size()); ++i) {
    int32_t y = 0;
    if (FitsToNode(page, i, width, height, y) && y < best_y) {
      best_y = y;
      best_index = i;
      best_x = page.nodes[static_cast<size_t>(i)].x;
    }
  }
  return best_index != -1;
}

void AddSkylineLevel(SkylinePage& page, int32_t index, int32_t x, int32_t y, int32_t width,
                     int32_t height) {
  SkylineNode node;
  node.x = x;
  node.y = y + height;
  node.width = width;
  page.nodes.insert(page.nodes.begin() + index, node);

  int32_t i = index + 1;
  while (i < static_cast<int32_t>(page.nodes.size())) {
    SkylineNode& current = page.nodes[static_cast<size_t>(i)];
    if (current.x < x + width) {
      const int32_t shrink = (current.x + current.width) - (x + width);
      if (shrink > 0) {
        current.x = x + width;
        current.width = shrink;
        ++i;
      } else {
        page.nodes.erase(page.nodes.begin() + i);
      }
    } else {
      break;
    }
  }

  for (i = 0; i < static_cast<int32_t>(page.nodes.size()) - 1; ++i) {
    if (page.nodes[static_cast<size_t>(i)].y == page.nodes[static_cast<size_t>(i + 1)].y) {
      page.nodes[static_cast<size_t>(i)].width += page.nodes[static_cast<size_t>(i + 1)].width;
      page.nodes.erase(page.nodes.begin() + i + 1);
      --i;
    }
  }
}

void EnsureSkyline(SkylinePage& page) {
  if (page.nodes.empty()) {
    SkylineNode node;
    node.x = 0;
    node.y = 0;
    node.width = page.width;
    page.nodes.push_back(node);
  }
}

PreparedSprite PrepareSprite(const SourceImage& image, int32_t source_index, bool trim) {
  PreparedSprite prepared;
  prepared.source_index = source_index;
  prepared.width = image.width;
  prepared.height = image.height;
  if (!trim) {
    return prepared;
  }

  int32_t min_x = image.width;
  int32_t min_y = image.height;
  int32_t max_x = -1;
  int32_t max_y = -1;
  for (int32_t y = 0; y < image.height; ++y) {
    for (int32_t x = 0; x < image.width; ++x) {
      const size_t alpha =
          (static_cast<size_t>(y) * static_cast<size_t>(image.width) + static_cast<size_t>(x)) * 4 +
          3;
      if (image.rgba[alpha] != 0) {
        min_x = std::min(min_x, x);
        min_y = std::min(min_y, y);
        max_x = std::max(max_x, x);
        max_y = std::max(max_y, y);
      }
    }
  }

  if (max_x < 0) {
    // Fully transparent: keep a single pixel so the sprite still has a rectangle.
    prepared.trim_x = 0;
    prepared.trim_y = 0;
    prepared.width = 1;
    prepared.height = 1;
    prepared.trimmed = image.width != 1 || image.height != 1;
    return prepared;
  }

  prepared.trim_x = min_x;
  prepared.trim_y = min_y;
  prepared.width = max_x - min_x + 1;
  prepared.height = max_y - min_y + 1;
  prepared.trimmed = prepared.trim_x != 0 || prepared.trim_y != 0 ||
                     prepared.width != image.width || prepared.height != image.height;
  return prepared;
}

bool TryPlace(SkylinePage& page, int32_t page_index, const PreparedSprite& prepared,
              int32_t padding, bool allow_rotation, PlacedSprite& placed) {
  EnsureSkyline(page);
  const int32_t node_w = prepared.width + padding * 2;
  const int32_t node_h = prepared.height + padding * 2;
  const int32_t rot_w = prepared.height + padding * 2;
  const int32_t rot_h = prepared.width + padding * 2;

  int32_t x = 0;
  int32_t y = 0;
  int32_t index = -1;
  const bool fits = FindPosition(page, node_w, node_h, x, y, index);

  int32_t rx = 0;
  int32_t ry = 0;
  int32_t rindex = -1;
  bool fits_rotated = false;
  if (allow_rotation && prepared.width != prepared.height) {
    fits_rotated = FindPosition(page, rot_w, rot_h, rx, ry, rindex);
  }

  bool use_rotation = false;
  if (fits && fits_rotated) {
    // Prefer the lower placement. On a tie, keep the sprite unrotated.
    use_rotation = ry < y;
  } else if (!fits && fits_rotated) {
    use_rotation = true;
  } else if (!fits) {
    return false;
  }

  if (use_rotation) {
    AddSkylineLevel(page, rindex, rx, ry, rot_w, rot_h);
    placed.prepared_index = 0;
    placed.page_index = page_index;
    placed.x = rx + padding;
    placed.y = ry + padding;
    placed.width = prepared.height;
    placed.height = prepared.width;
    placed.rotated = true;
  } else {
    AddSkylineLevel(page, index, x, y, node_w, node_h);
    placed.page_index = page_index;
    placed.x = x + padding;
    placed.y = y + padding;
    placed.width = prepared.width;
    placed.height = prepared.height;
    placed.rotated = false;
  }
  return true;
}

void BlitSprite(PagePixels& page, const SourceImage& image, const PreparedSprite& prepared,
                const PlacedSprite& placed) {
  for (int32_t y = 0; y < prepared.height; ++y) {
    for (int32_t x = 0; x < prepared.width; ++x) {
      const int32_t src_x = prepared.trim_x + x;
      const int32_t src_y = prepared.trim_y + y;
      const size_t src = (static_cast<size_t>(src_y) * static_cast<size_t>(image.width) +
                          static_cast<size_t>(src_x)) *
                         4;
      int32_t dst_x = placed.x + x;
      int32_t dst_y = placed.y + y;
      if (placed.rotated) {
        // 90 degrees clockwise: (x, y) -> (height - 1 - y, x) in the trimmed image.
        dst_x = placed.x + (prepared.height - 1 - y);
        dst_y = placed.y + x;
      }
      const size_t dst = (static_cast<size_t>(dst_y) * static_cast<size_t>(page.width) +
                          static_cast<size_t>(dst_x)) *
                         4;
      page.rgba[dst] = image.rgba[src];
      page.rgba[dst + 1] = image.rgba[src + 1];
      page.rgba[dst + 2] = image.rgba[src + 2];
      page.rgba[dst + 3] = image.rgba[src + 3];
    }
  }
}

std::string FileStem(const std::filesystem::path& path) {
  return path.stem().string();
}

std::string FileName(const std::filesystem::path& path) {
  return path.filename().string();
}

bool HasPngExtension(const std::filesystem::path& path) {
  std::string ext = path.extension().string();
  for (char& ch : ext) {
    ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
  }
  return ext == ".png";
}

ris_atlas_packer_error AddLoadedImage(ris_atlas_packer_builder* builder, SourceImage image) {
  for (const SourceImage& existing : builder->images) {
    if (existing.name == image.name) {
      return RIS_ATLAS_PACKER_DUPLICATE_NAME;
    }
  }
  builder->images.push_back(std::move(image));
  return RIS_ATLAS_PACKER_SUCCESS;
}

void FillSpriteInfo(const ris_atlas_packer_atlas* atlas, const SpriteRecord& sprite,
                    ris_atlas_packer_sprite_info* out_sprite) {
  out_sprite->name = sprite.name.c_str();
  out_sprite->file_name = sprite.file_name.c_str();
  out_sprite->page_name = sprite.page_name.c_str();
  out_sprite->page_index = sprite.page_index;
  out_sprite->source_rect = sprite.source_rect;
  out_sprite->u0 = sprite.u0;
  out_sprite->u1 = sprite.u1;
  out_sprite->v0 = sprite.v0;
  out_sprite->v1 = sprite.v1;
  out_sprite->rotated = sprite.rotated ? 1u : 0u;
  out_sprite->trimmed = sprite.trimmed ? 1u : 0u;
  out_sprite->original_width = sprite.original_width;
  out_sprite->original_height = sprite.original_height;
  out_sprite->trim_offset_x = sprite.trim_offset_x;
  out_sprite->trim_offset_y = sprite.trim_offset_y;
  (void)atlas;
}

}  // namespace

extern "C" {

void ris_atlas_packer_options_init(ris_atlas_packer_options* options) {
  if (options == nullptr) {
    return;
  }
  options->max_width = 2048;
  options->max_height = 2048;
  options->padding = 1;
  options->power_of_two = 0;
  options->trim = 0;
  options->allow_rotation = 0;
  options->sheet_name = "sprite_sheet";
}

const char* ris_atlas_packer_error_string(ris_atlas_packer_error error) {
  switch (error) {
    case RIS_ATLAS_PACKER_SUCCESS:
      return "success";
    case RIS_ATLAS_PACKER_INVALID_ARGUMENT:
      return "invalid argument";
    case RIS_ATLAS_PACKER_FILE_NOT_FOUND:
      return "file not found";
    case RIS_ATLAS_PACKER_FILE_OPEN_FAILED:
      return "file open failed";
    case RIS_ATLAS_PACKER_FILE_READ_ERROR:
      return "file read error";
    case RIS_ATLAS_PACKER_FILE_WRITE_ERROR:
      return "file write error";
    case RIS_ATLAS_PACKER_UNSUPPORTED_FORMAT:
      return "unsupported format";
    case RIS_ATLAS_PACKER_IMAGE_TOO_LARGE:
      return "image too large";
    case RIS_ATLAS_PACKER_PARSE_ERROR:
      return "parse error";
    case RIS_ATLAS_PACKER_OUT_OF_MEMORY:
      return "out of memory";
    case RIS_ATLAS_PACKER_DUPLICATE_NAME:
      return "duplicate name";
    case RIS_ATLAS_PACKER_NOT_FOUND:
      return "not found";
  }
  return "unknown error";
}

ris_atlas_packer_error ris_atlas_packer_builder_create(const ris_atlas_packer_options* options,
                                                       ris_atlas_packer_builder** out_builder) {
  if (out_builder == nullptr) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  *out_builder = nullptr;

  ris_atlas_packer_options resolved{};
  ris_atlas_packer_options_init(&resolved);
  if (options != nullptr) {
    resolved = *options;
    if (resolved.sheet_name == nullptr || resolved.sheet_name[0] == '\0') {
      resolved.sheet_name = "sprite_sheet";
    }
  }

  if (resolved.max_width < 1 || resolved.max_height < 1 || resolved.max_width > kMaxPageDimension ||
      resolved.max_height > kMaxPageDimension || resolved.padding < 0) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  if (resolved.power_of_two != 0 &&
      (!IsPowerOfTwo(resolved.max_width) || !IsPowerOfTwo(resolved.max_height))) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }

  ris_atlas_packer_builder* builder = new (std::nothrow) ris_atlas_packer_builder();
  if (builder == nullptr) {
    return RIS_ATLAS_PACKER_OUT_OF_MEMORY;
  }
  builder->options = resolved;
  builder->sheet_name = resolved.sheet_name;
  builder->options.sheet_name = builder->sheet_name.c_str();
  *out_builder = builder;
  return RIS_ATLAS_PACKER_SUCCESS;
}

void ris_atlas_packer_builder_destroy(ris_atlas_packer_builder* builder) {
  delete builder;
}

ris_atlas_packer_error ris_atlas_packer_builder_add_png_file(ris_atlas_packer_builder* builder,
                                                             const char* path,
                                                             const char* sprite_name) {
  if (builder == nullptr || path == nullptr || path[0] == '\0') {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  const std::filesystem::path file_path(path);
  if (!HasPngExtension(file_path)) {
    return RIS_ATLAS_PACKER_UNSUPPORTED_FORMAT;
  }

  SourceImage image;
  const ris_atlas_packer_error load_error = ris_atlas_packer_internal::LoadPngFile(path, image);
  if (load_error != RIS_ATLAS_PACKER_SUCCESS) {
    return load_error;
  }
  image.file_name = FileName(file_path);
  if (sprite_name != nullptr && sprite_name[0] != '\0') {
    image.name = sprite_name;
  } else {
    image.name = FileStem(file_path);
  }
  if (image.name.empty()) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  return AddLoadedImage(builder, std::move(image));
}

ris_atlas_packer_error ris_atlas_packer_builder_add_directory(ris_atlas_packer_builder* builder,
                                                              const char* path,
                                                              uint32_t recursive) {
  if (builder == nullptr || path == nullptr || path[0] == '\0') {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  std::error_code ec;
  const std::filesystem::path directory(path);
  if (!std::filesystem::exists(directory, ec) || !std::filesystem::is_directory(directory, ec)) {
    return RIS_ATLAS_PACKER_FILE_NOT_FOUND;
  }

  std::vector<std::filesystem::path> files;
  if (recursive != 0) {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::recursive_directory_iterator(directory, ec)) {
      if (ec) {
        return RIS_ATLAS_PACKER_FILE_READ_ERROR;
      }
      if (entry.is_regular_file() && HasPngExtension(entry.path())) {
        files.push_back(entry.path());
      }
    }
  } else {
    for (const std::filesystem::directory_entry& entry :
         std::filesystem::directory_iterator(directory, ec)) {
      if (ec) {
        return RIS_ATLAS_PACKER_FILE_READ_ERROR;
      }
      if (entry.is_regular_file() && HasPngExtension(entry.path())) {
        files.push_back(entry.path());
      }
    }
  }

  std::sort(files.begin(), files.end());
  for (const std::filesystem::path& file : files) {
    const ris_atlas_packer_error add_error =
        ris_atlas_packer_builder_add_png_file(builder, file.string().c_str(), nullptr);
    if (add_error != RIS_ATLAS_PACKER_SUCCESS) {
      return add_error;
    }
  }
  return RIS_ATLAS_PACKER_SUCCESS;
}

ris_atlas_packer_error ris_atlas_packer_builder_pack(ris_atlas_packer_builder* builder,
                                                     ris_atlas_packer_atlas** out_atlas) {
  if (builder == nullptr || out_atlas == nullptr) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  *out_atlas = nullptr;
  if (builder->images.empty()) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }

  const int32_t padding = builder->options.padding;
  const int32_t max_width = builder->options.max_width;
  const int32_t max_height = builder->options.max_height;
  const bool trim = builder->options.trim != 0;
  const bool allow_rotation = builder->options.allow_rotation != 0;
  const bool power_of_two = builder->options.power_of_two != 0;

  std::vector<PreparedSprite> prepared;
  prepared.reserve(builder->images.size());
  for (size_t i = 0; i < builder->images.size(); ++i) {
    prepared.push_back(PrepareSprite(builder->images[i], static_cast<int32_t>(i), trim));
    const PreparedSprite& sprite = prepared.back();
    const int32_t need_w = sprite.width + padding * 2;
    const int32_t need_h = sprite.height + padding * 2;
    const bool fits = need_w <= max_width && need_h <= max_height;
    const bool fits_rotated = allow_rotation && (sprite.height + padding * 2) <= max_width &&
                              (sprite.width + padding * 2) <= max_height;
    if (!fits && !fits_rotated) {
      return RIS_ATLAS_PACKER_IMAGE_TOO_LARGE;
    }
  }

  std::vector<SkylinePage> skyline_pages;
  std::vector<PlacedSprite> placed;
  placed.resize(prepared.size());

  for (size_t i = 0; i < prepared.size(); ++i) {
    bool placed_ok = false;
    for (size_t page_index = 0; page_index < skyline_pages.size(); ++page_index) {
      if (TryPlace(skyline_pages[page_index], static_cast<int32_t>(page_index), prepared[i],
                   padding, allow_rotation, placed[i])) {
        placed[i].prepared_index = static_cast<int32_t>(i);
        placed_ok = true;
        break;
      }
    }
    if (!placed_ok) {
      SkylinePage page;
      page.width = max_width;
      page.height = max_height;
      skyline_pages.push_back(page);
      const int32_t page_index = static_cast<int32_t>(skyline_pages.size() - 1);
      if (!TryPlace(skyline_pages.back(), page_index, prepared[i], padding, allow_rotation,
                    placed[i])) {
        return RIS_ATLAS_PACKER_IMAGE_TOO_LARGE;
      }
      placed[i].prepared_index = static_cast<int32_t>(i);
    }
  }

  ris_atlas_packer_atlas* atlas = new (std::nothrow) ris_atlas_packer_atlas();
  if (atlas == nullptr) {
    return RIS_ATLAS_PACKER_OUT_OF_MEMORY;
  }

  atlas->pixels.resize(skyline_pages.size());
  atlas->pages.resize(skyline_pages.size());
  for (size_t page_index = 0; page_index < skyline_pages.size(); ++page_index) {
    PagePixels& pixels = atlas->pixels[page_index];
    pixels.name = builder->sheet_name + "_" + std::to_string(page_index);
    pixels.file_name = pixels.name;
    pixels.file_path = pixels.name + ".png";
    pixels.width = max_width;
    pixels.height = max_height;
    pixels.padding = padding;
    const size_t byte_count = static_cast<size_t>(max_width) * static_cast<size_t>(max_height) * 4;
    pixels.rgba.assign(byte_count, 0);
  }

  for (size_t i = 0; i < placed.size(); ++i) {
    const PlacedSprite& item = placed[i];
    const PreparedSprite& sprite = prepared[static_cast<size_t>(item.prepared_index)];
    const SourceImage& image = builder->images[static_cast<size_t>(sprite.source_index)];
    BlitSprite(atlas->pixels[static_cast<size_t>(item.page_index)], image, sprite, item);
    atlas->pixels[static_cast<size_t>(item.page_index)].sprite_count += 1;
  }

  if (power_of_two) {
    for (size_t page_index = 0; page_index < atlas->pixels.size(); ++page_index) {
      int32_t used_w = 1;
      int32_t used_h = 1;
      for (const PlacedSprite& item : placed) {
        if (item.page_index != static_cast<int32_t>(page_index)) {
          continue;
        }
        used_w = std::max(used_w, item.x + item.width + padding);
        used_h = std::max(used_h, item.y + item.height + padding);
      }
      int32_t new_w = std::min(max_width, NextPowerOfTwo(used_w));
      int32_t new_h = std::min(max_height, NextPowerOfTwo(used_h));
      PagePixels& pixels = atlas->pixels[page_index];
      if (new_w != pixels.width || new_h != pixels.height) {
        std::vector<uint8_t> cropped(static_cast<size_t>(new_w) * static_cast<size_t>(new_h) * 4,
                                     0);
        for (int32_t y = 0; y < new_h; ++y) {
          const size_t src = static_cast<size_t>(y) * static_cast<size_t>(pixels.width) * 4;
          const size_t dst = static_cast<size_t>(y) * static_cast<size_t>(new_w) * 4;
          std::copy(pixels.rgba.begin() + static_cast<std::ptrdiff_t>(src),
                    pixels.rgba.begin() +
                        static_cast<std::ptrdiff_t>(src + static_cast<size_t>(new_w) * 4),
                    cropped.begin() + static_cast<std::ptrdiff_t>(dst));
        }
        pixels.rgba.swap(cropped);
        pixels.width = new_w;
        pixels.height = new_h;
      }
    }
  }

  atlas->sprites.reserve(placed.size());
  for (size_t i = 0; i < placed.size(); ++i) {
    const PlacedSprite& item = placed[i];
    const PreparedSprite& sprite = prepared[static_cast<size_t>(item.prepared_index)];
    const SourceImage& image = builder->images[static_cast<size_t>(sprite.source_index)];
    const PagePixels& page = atlas->pixels[static_cast<size_t>(item.page_index)];

    SpriteRecord record;
    record.name = image.name;
    record.file_name = image.file_name;
    record.page_name = page.name;
    record.page_index = item.page_index;
    record.source_rect.x = item.x;
    record.source_rect.y = item.y;
    record.source_rect.width = item.width;
    record.source_rect.height = item.height;
    record.u0 = static_cast<float>(item.x) / static_cast<float>(page.width);
    record.u1 = static_cast<float>(item.x + item.width) / static_cast<float>(page.width);
    record.v0 = static_cast<float>(item.y) / static_cast<float>(page.height);
    record.v1 = static_cast<float>(item.y + item.height) / static_cast<float>(page.height);
    record.rotated = item.rotated;
    record.trimmed = sprite.trimmed;
    record.original_width = image.width;
    record.original_height = image.height;
    record.trim_offset_x = sprite.trim_x;
    record.trim_offset_y = sprite.trim_y;
    atlas->sprites.push_back(std::move(record));
  }

  for (size_t page_index = 0; page_index < atlas->pixels.size(); ++page_index) {
    const PagePixels& pixels = atlas->pixels[page_index];
    PageRecord& page = atlas->pages[page_index];
    page.name = pixels.name;
    page.file_name = pixels.file_name;
    page.file_path = pixels.file_path;
    page.width = pixels.width;
    page.height = pixels.height;
    page.padding = pixels.padding;
    page.format = "PNG";
    page.sprite_count = pixels.sprite_count;
  }

  atlas->has_pixels = true;
  *out_atlas = atlas;
  return RIS_ATLAS_PACKER_SUCCESS;
}

ris_atlas_packer_error ris_atlas_packer_atlas_write(const ris_atlas_packer_atlas* atlas,
                                                    const char* directory,
                                                    const char* bundle_name) {
  if (atlas == nullptr || directory == nullptr || directory[0] == '\0' || bundle_name == nullptr ||
      bundle_name[0] == '\0') {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  if (!atlas->has_pixels) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }

  std::error_code ec;
  std::filesystem::create_directories(directory, ec);
  if (ec) {
    return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
  }

  for (const PagePixels& page : atlas->pixels) {
    const std::filesystem::path png_path = std::filesystem::path(directory) / page.file_path;
    const ris_atlas_packer_error write_error = ris_atlas_packer_internal::WritePngFile(
        png_path.string().c_str(), page.width, page.height, page.rgba.data());
    if (write_error != RIS_ATLAS_PACKER_SUCCESS) {
      return write_error;
    }
  }

  const std::filesystem::path json_path =
      std::filesystem::path(directory) / (std::string(bundle_name) + ".json");
  return ris_atlas_packer_internal::WriteAtlasJson(json_path.string().c_str(), atlas->pages,
                                                   atlas->sprites);
}

ris_atlas_packer_error ris_atlas_packer_atlas_load(const char* json_path,
                                                   ris_atlas_packer_atlas** out_atlas) {
  if (json_path == nullptr || json_path[0] == '\0' || out_atlas == nullptr) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  *out_atlas = nullptr;

  ris_atlas_packer_atlas* atlas = new (std::nothrow) ris_atlas_packer_atlas();
  if (atlas == nullptr) {
    return RIS_ATLAS_PACKER_OUT_OF_MEMORY;
  }
  const ris_atlas_packer_error read_error =
      ris_atlas_packer_internal::ReadAtlasJson(json_path, atlas->pages, atlas->sprites);
  if (read_error != RIS_ATLAS_PACKER_SUCCESS) {
    delete atlas;
    return read_error;
  }
  atlas->has_pixels = false;
  *out_atlas = atlas;
  return RIS_ATLAS_PACKER_SUCCESS;
}

void ris_atlas_packer_atlas_destroy(ris_atlas_packer_atlas* atlas) {
  delete atlas;
}

int32_t ris_atlas_packer_atlas_page_count(const ris_atlas_packer_atlas* atlas) {
  if (atlas == nullptr) {
    return 0;
  }
  return static_cast<int32_t>(atlas->pages.size());
}

ris_atlas_packer_error ris_atlas_packer_atlas_get_page(const ris_atlas_packer_atlas* atlas,
                                                       int32_t page_index,
                                                       ris_atlas_packer_page_info* out_page) {
  if (atlas == nullptr || out_page == nullptr || page_index < 0 ||
      page_index >= static_cast<int32_t>(atlas->pages.size())) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  const PageRecord& page = atlas->pages[static_cast<size_t>(page_index)];
  out_page->name = page.name.c_str();
  out_page->file_name = page.file_name.c_str();
  out_page->file_path = page.file_path.c_str();
  out_page->width = page.width;
  out_page->height = page.height;
  out_page->padding = page.padding;
  out_page->format = page.format.c_str();
  out_page->sprite_count = page.sprite_count;
  return RIS_ATLAS_PACKER_SUCCESS;
}

int32_t ris_atlas_packer_atlas_sprite_count(const ris_atlas_packer_atlas* atlas) {
  if (atlas == nullptr) {
    return 0;
  }
  return static_cast<int32_t>(atlas->sprites.size());
}

ris_atlas_packer_error ris_atlas_packer_atlas_get_sprite(const ris_atlas_packer_atlas* atlas,
                                                         int32_t sprite_index,
                                                         ris_atlas_packer_sprite_info* out_sprite) {
  if (atlas == nullptr || out_sprite == nullptr || sprite_index < 0 ||
      sprite_index >= static_cast<int32_t>(atlas->sprites.size())) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  FillSpriteInfo(atlas, atlas->sprites[static_cast<size_t>(sprite_index)], out_sprite);
  return RIS_ATLAS_PACKER_SUCCESS;
}

ris_atlas_packer_error ris_atlas_packer_atlas_find_sprite(
    const ris_atlas_packer_atlas* atlas, const char* name,
    ris_atlas_packer_sprite_info* out_sprite) {
  if (atlas == nullptr || name == nullptr || out_sprite == nullptr) {
    return RIS_ATLAS_PACKER_INVALID_ARGUMENT;
  }
  for (const SpriteRecord& sprite : atlas->sprites) {
    if (sprite.name == name) {
      FillSpriteInfo(atlas, sprite, out_sprite);
      return RIS_ATLAS_PACKER_SUCCESS;
    }
  }
  return RIS_ATLAS_PACKER_NOT_FOUND;
}

}  // extern "C"
