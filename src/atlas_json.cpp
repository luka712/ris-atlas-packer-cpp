#include "atlas_internal.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

namespace ris_atlas_packer_internal {

namespace {

constexpr const char* kSchemaUrl =
    "https://raw.githubusercontent.com/luka712/ris-atlas-packer-cpp/develop/schema/"
    "ris-atlas.schema.json";

bool ParseColorSpace(const std::string& text, ris_atlas_packer_color_space& out) {
  if (text == "srgb") {
    out = RIS_ATLAS_PACKER_COLOR_SPACE_SRGB;
    return true;
  }
  if (text == "linear") {
    out = RIS_ATLAS_PACKER_COLOR_SPACE_LINEAR;
    return true;
  }
  return false;
}

bool ReadRect(const nlohmann::json& value, ris_atlas_packer_rect& rect) {
  if (!value.is_object()) {
    return false;
  }
  rect.x = value.at("x").get<int32_t>();
  rect.y = value.at("y").get<int32_t>();
  rect.width = value.at("width").get<int32_t>();
  rect.height = value.at("height").get<int32_t>();
  return rect.width > 0 && rect.height > 0;
}

bool ReadSpriteV1(const nlohmann::json& value, SpriteRecord& sprite) {
  sprite.name = value.at("name").get<std::string>();
  if (!ReadRect(value.at("rect"), sprite.rect)) {
    return false;
  }
  sprite.rotated = value.value("rotated", false);
  sprite.hash = value.value("hash", std::string());
  if (value.contains("trim")) {
    const nlohmann::json& trim = value.at("trim");
    sprite.trimmed = true;
    sprite.trim_x = trim.at("x").get<int32_t>();
    sprite.trim_y = trim.at("y").get<int32_t>();
    sprite.original_width = trim.at("original_width").get<int32_t>();
    sprite.original_height = trim.at("original_height").get<int32_t>();
  } else {
    sprite.original_width = sprite.rotated ? sprite.rect.height : sprite.rect.width;
    sprite.original_height = sprite.rotated ? sprite.rect.width : sprite.rect.height;
  }
  if (value.contains("pivot")) {
    sprite.pivot_x = value.at("pivot").at("x").get<float>();
    sprite.pivot_y = value.at("pivot").at("y").get<float>();
  }
  if (value.contains("nine_slice")) {
    const nlohmann::json& slice = value.at("nine_slice");
    sprite.nine_slice_set = true;
    sprite.nine_left = slice.at("left").get<int32_t>();
    sprite.nine_top = slice.at("top").get<int32_t>();
    sprite.nine_right = slice.at("right").get<int32_t>();
    sprite.nine_bottom = slice.at("bottom").get<int32_t>();
  }
  return !sprite.name.empty();
}

bool ReadPageV1(const nlohmann::json& value, PageRecord& page, std::vector<SpriteRecord>& sprites,
                int32_t page_index) {
  page.name = value.at("name").get<std::string>();
  page.image = value.at("image").get<std::string>();
  page.width = value.at("width").get<int32_t>();
  page.height = value.at("height").get<int32_t>();
  page.padding = value.value("padding", 0);
  page.premultiplied_alpha = value.value("premultiplied_alpha", false);
  const std::string space = value.value("color_space", std::string("srgb"));
  if (!ParseColorSpace(space, page.color_space) || page.width <= 0 || page.height <= 0) {
    return false;
  }
  for (const nlohmann::json& sprite_json : value.at("sprites")) {
    SpriteRecord sprite;
    if (!ReadSpriteV1(sprite_json, sprite)) {
      return false;
    }
    sprite.page_name = page.name;
    sprite.page_index = page_index;
    sprites.push_back(sprite);
    ++page.sprite_count;
  }
  return true;
}

bool ReadLegacyPage(const nlohmann::json& value, PageRecord& page, std::vector<SpriteRecord>& sprites,
                    int32_t page_index) {
  page.name = value.at("name").get<std::string>();
  if (value.contains("file_path") && value.at("file_path").is_string()) {
    page.image = value.at("file_path").get<std::string>();
  } else if (value.contains("file_name")) {
    page.image = value.at("file_name").get<std::string>();
    if (page.image.size() < 4 || page.image.substr(page.image.size() - 4) != ".png") {
      page.image += ".png";
    }
  }
  page.padding = value.value("padding", 0);
  page.width = value.value("width", 0);
  page.height = value.value("height", 0);

  float first_u0 = 0;
  float first_u1 = 0;
  float first_v0 = 0;
  float first_v1 = 0;
  bool have_uv = false;
  for (const nlohmann::json& sprite_json : value.at("sprites")) {
    SpriteRecord sprite;
    sprite.name = sprite_json.at("name").get<std::string>();
    if (!ReadRect(sprite_json.at("source_rect"), sprite.rect)) {
      return false;
    }
    const float u0 = sprite_json.at("u0").get<float>();
    const float u1 = sprite_json.at("u1").get<float>();
    const float v0 = sprite_json.at("v0").get<float>();
    const float v1 = sprite_json.at("v1").get<float>();
    if (!have_uv) {
      first_u0 = u0;
      first_u1 = u1;
      first_v0 = v0;
      first_v1 = v1;
      have_uv = true;
    }
    sprite.original_width = sprite.rect.width;
    sprite.original_height = sprite.rect.height;
    sprite.page_name = page.name;
    sprite.page_index = page_index;
    sprites.push_back(sprite);
    ++page.sprite_count;
  }
  if ((page.width <= 0 || page.height <= 0) && have_uv && page.sprite_count > 0) {
    const SpriteRecord& sprite = sprites.back();
    if (page.width <= 0 && first_u1 > first_u0) {
      page.width = static_cast<int32_t>(
          std::lround(static_cast<double>(sprite.rect.width) / (first_u1 - first_u0)));
    }
    if (page.height <= 0 && first_v1 > first_v0) {
      page.height = static_cast<int32_t>(
          std::lround(static_cast<double>(sprite.rect.height) / (first_v1 - first_v0)));
    }
  }
  return !page.name.empty() && page.width > 0 && page.height > 0;
}

void ReadOptions(const nlohmann::json& value, OptionsRecord& options) {
  options.present = true;
  options.max_width = value.value("max_width", options.max_width);
  options.max_height = value.value("max_height", options.max_height);
  options.padding = value.value("padding", options.padding);
  options.power_of_two = value.value("power_of_two", options.power_of_two);
  options.trim = value.value("trim", options.trim);
  options.allow_rotation = value.value("allow_rotation", options.allow_rotation);
  options.sheet_name = value.value("sheet_name", options.sheet_name);
  options.pivot_x = value.value("pivot_x", options.pivot_x);
  options.pivot_y = value.value("pivot_y", options.pivot_y);
  options.premultiply_alpha = value.value("premultiply_alpha", options.premultiply_alpha);
  options.group_animations = value.value("group_animations", options.group_animations);
  if (value.contains("color_space")) {
    ParseColorSpace(value.at("color_space").get<std::string>(), options.color_space);
  }
}

nlohmann::json SpriteToJson(const SpriteRecord& sprite) {
  nlohmann::json value;
  value["name"] = sprite.name;
  value["rect"] = {{"x", sprite.rect.x},
                   {"y", sprite.rect.y},
                   {"width", sprite.rect.width},
                   {"height", sprite.rect.height}};
  value["rotated"] = sprite.rotated;
  value["hash"] = sprite.hash;
  if (sprite.trimmed) {
    value["trim"] = {{"x", sprite.trim_x},
                     {"y", sprite.trim_y},
                     {"original_width", sprite.original_width},
                     {"original_height", sprite.original_height}};
  }
  if (sprite.pivot_x != 0.5f || sprite.pivot_y != 0.5f) {
    value["pivot"] = {{"x", sprite.pivot_x}, {"y", sprite.pivot_y}};
  }
  if (sprite.nine_slice_set) {
    value["nine_slice"] = {{"left", sprite.nine_left},
                           {"top", sprite.nine_top},
                           {"right", sprite.nine_right},
                           {"bottom", sprite.nine_bottom}};
  }
  return value;
}

}  // namespace

void BuildAnimations(const std::vector<SpriteRecord>& sprites,
                     std::vector<AnimationRecord>& animations) {
  animations.clear();
  struct Frame {
    std::string base;
    int32_t number = 0;
    std::string name;
  };
  std::vector<Frame> frames;
  for (const SpriteRecord& sprite : sprites) {
    const size_t split = sprite.name.find_last_of('_');
    if (split == std::string::npos || split == 0 || split + 1 >= sprite.name.size()) {
      continue;
    }
    const std::string suffix = sprite.name.substr(split + 1);
    bool digits = !suffix.empty();
    for (char ch : suffix) {
      if (!std::isdigit(static_cast<unsigned char>(ch))) {
        digits = false;
        break;
      }
    }
    if (!digits) {
      continue;
    }
    Frame frame;
    frame.base = sprite.name.substr(0, split);
    frame.number = static_cast<int32_t>(std::strtol(suffix.c_str(), nullptr, 10));
    frame.name = sprite.name;
    frames.push_back(frame);
  }
  std::sort(frames.begin(), frames.end(), [](const Frame& a, const Frame& b) {
    if (a.base != b.base) {
      return a.base < b.base;
    }
    if (a.number != b.number) {
      return a.number < b.number;
    }
    return a.name < b.name;
  });
  for (const Frame& frame : frames) {
    if (animations.empty() || animations.back().name != frame.base) {
      AnimationRecord animation;
      animation.name = frame.base;
      animations.push_back(animation);
    }
    animations.back().frames.push_back(frame.name);
  }
}

ris_atlas_packer_error WriteAtlasJson(const char* path, const AtlasDocument& document) {
  try {
    nlohmann::json root;
    root["$schema"] = kSchemaUrl;
    root["format_version"] = RIS_ATLAS_PACKER_FORMAT_VERSION;
    root["app"] = {{"name", "ris-atlas-packer"}, {"version", "0.1.0"}};
    root["options"] = {{"max_width", document.options.max_width},
                       {"max_height", document.options.max_height},
                       {"padding", document.options.padding},
                       {"power_of_two", document.options.power_of_two},
                       {"trim", document.options.trim},
                       {"allow_rotation", document.options.allow_rotation},
                       {"sheet_name", document.options.sheet_name},
                       {"pivot_x", document.options.pivot_x},
                       {"pivot_y", document.options.pivot_y},
                       {"premultiply_alpha", document.options.premultiply_alpha},
                       {"color_space", ColorSpaceName(document.options.color_space)},
                       {"group_animations", document.options.group_animations}};
    root["pages"] = nlohmann::json::array();
    for (size_t page_index = 0; page_index < document.pages.size(); ++page_index) {
      const PageRecord& page = document.pages[page_index];
      nlohmann::json page_json;
      page_json["name"] = page.name;
      page_json["image"] = page.image;
      page_json["width"] = page.width;
      page_json["height"] = page.height;
      page_json["padding"] = page.padding;
      page_json["premultiplied_alpha"] = page.premultiplied_alpha;
      page_json["color_space"] = ColorSpaceName(page.color_space);
      page_json["sprites"] = nlohmann::json::array();
      for (const SpriteRecord& sprite : document.sprites) {
        if (sprite.page_index == static_cast<int32_t>(page_index)) {
          page_json["sprites"].push_back(SpriteToJson(sprite));
        }
      }
      root["pages"].push_back(page_json);
    }
    if (!document.animations.empty()) {
      nlohmann::json animations = nlohmann::json::object();
      for (const AnimationRecord& animation : document.animations) {
        animations[animation.name] = animation.frames;
      }
      root["animations"] = animations;
    }

    std::ofstream file(path, std::ios::binary);
    if (!file) {
      return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
    }
    file << root.dump(2) << '\n';
    if (!file) {
      return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
    }
    return RIS_ATLAS_PACKER_SUCCESS;
  } catch (const nlohmann::json::exception&) {
    return RIS_ATLAS_PACKER_PARSE_ERROR;
  } catch (const std::exception&) {
    return RIS_ATLAS_PACKER_FILE_WRITE_ERROR;
  }
}

ris_atlas_packer_error ReadAtlasJson(const char* path, AtlasDocument& document) {
  document = AtlasDocument{};
  std::ifstream input(path, std::ios::binary);
  if (!input) {
    return RIS_ATLAS_PACKER_FILE_NOT_FOUND;
  }
  try {
    nlohmann::json root = nlohmann::json::parse(input);
    if (!root.is_object()) {
      return RIS_ATLAS_PACKER_PARSE_ERROR;
    }
    const bool have_format = root.contains("format_version");
    if (have_format) {
      const int32_t format_version = root.at("format_version").get<int32_t>();
      if (format_version > RIS_ATLAS_PACKER_FORMAT_VERSION) {
        return RIS_ATLAS_PACKER_UNSUPPORTED_VERSION;
      }
      if (format_version != RIS_ATLAS_PACKER_FORMAT_VERSION || !root.contains("pages")) {
        return RIS_ATLAS_PACKER_PARSE_ERROR;
      }
      if (root.contains("options")) {
        ReadOptions(root.at("options"), document.options);
      }
      int32_t page_index = 0;
      for (const nlohmann::json& page_json : root.at("pages")) {
        PageRecord page;
        if (!ReadPageV1(page_json, page, document.sprites, page_index)) {
          return RIS_ATLAS_PACKER_PARSE_ERROR;
        }
        document.pages.push_back(page);
        ++page_index;
      }
      if (root.contains("animations") && root.at("animations").is_object()) {
        for (auto it = root.at("animations").begin(); it != root.at("animations").end(); ++it) {
          AnimationRecord animation;
          animation.name = it.key();
          animation.frames = it.value().get<std::vector<std::string>>();
          document.animations.push_back(animation);
        }
      }
      return RIS_ATLAS_PACKER_SUCCESS;
    }

    if (!root.contains("sprite_sheets")) {
      return RIS_ATLAS_PACKER_PARSE_ERROR;
    }
    int32_t page_index = 0;
    for (const nlohmann::json& page_json : root.at("sprite_sheets")) {
      PageRecord page;
      if (!ReadLegacyPage(page_json, page, document.sprites, page_index)) {
        return RIS_ATLAS_PACKER_PARSE_ERROR;
      }
      document.pages.push_back(page);
      ++page_index;
    }
    return RIS_ATLAS_PACKER_SUCCESS;
  } catch (const nlohmann::json::exception&) {
    return RIS_ATLAS_PACKER_PARSE_ERROR;
  } catch (const std::exception&) {
    return RIS_ATLAS_PACKER_FILE_READ_ERROR;
  }
}

}  // namespace ris_atlas_packer_internal
