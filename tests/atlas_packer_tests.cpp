#include <stdio.h>

#include <catch2/catch_test_macros.hpp>
#include <filesystem>
#include <string>
#include <vector>

#include "ris-atlas-packer/ris_atlas_packer.hpp"
#include "ris_atlas_packer.hpp"
#include "test_utilities.hpp"

namespace {

bool RectsOverlap(const ris_atlas_packer::Rect& a, const ris_atlas_packer::Rect& b) {
  return a.x < b.x + b.width && a.x + a.width > b.x && a.y < b.y + b.height && a.y + a.height > b.y;
}

}  // namespace

TEST_CASE("Padding places the first sprite inset from the page edge", "[pack]") {
  const std::string dir = MakeTempDir("ris_atlas_pad");
  REQUIRE_FALSE(dir.empty());
  const std::string png = dir + "/hero.png";
  REQUIRE(WriteSolidPng(png, 8, 6, 255, 0, 0, 255));

  ris_atlas_packer::PackOptions options;
  options.max_width = 64;
  options.max_height = 64;
  options.padding = 2;
  ris_atlas_packer::AtlasBuilder builder(options);
  REQUIRE(builder.IsValid());
  REQUIRE(builder.AddPngFile(png.c_str()) == ris_atlas_packer::ErrorCode::Success);

  ris_atlas_packer::Atlas atlas;
  REQUIRE(builder.Pack(atlas) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(atlas.SpriteCount() == 1);

  ris_atlas_packer::Sprite sprite;
  REQUIRE(atlas.FindSprite("hero", sprite) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(sprite.source_rect.x == 2);
  REQUIRE(sprite.source_rect.y == 2);
  REQUIRE(sprite.source_rect.width == 8);
  REQUIRE(sprite.source_rect.height == 6);

  RemoveTempDir(dir);
}

TEST_CASE("Packed sprites do not overlap and keep padding between them", "[pack]") {
  const std::string dir = MakeTempDir("ris_atlas_overlap");
  REQUIRE_FALSE(dir.empty());

  ris_atlas_packer::PackOptions options;
  options.max_width = 64;
  options.max_height = 64;
  options.padding = 2;
  ris_atlas_packer::AtlasBuilder builder(options);
  REQUIRE(builder.IsValid());

  const int sizes[][2] = {{10, 8}, {6, 12}, {14, 5}, {7, 7}, {9, 4}};
  for (int i = 0; i < 5; ++i) {
    const std::string png = dir + "/s" + std::to_string(i) + ".png";
    REQUIRE(WriteSolidPng(png, sizes[i][0], sizes[i][1], 10, 20, 30, 255));
    REQUIRE(builder.AddPngFile(png.c_str()) == ris_atlas_packer::ErrorCode::Success);
  }

  ris_atlas_packer::Atlas atlas;
  REQUIRE(builder.Pack(atlas) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(atlas.PageCount() == 1);
  REQUIRE(atlas.SpriteCount() == 5);

  ris_atlas_packer::Page page;
  REQUIRE(atlas.GetPage(0, page) == ris_atlas_packer::ErrorCode::Success);

  std::vector<ris_atlas_packer::Sprite> sprites;
  for (int32_t i = 0; i < atlas.SpriteCount(); ++i) {
    ris_atlas_packer::Sprite sprite;
    REQUIRE(atlas.GetSprite(i, sprite) == ris_atlas_packer::ErrorCode::Success);
    REQUIRE(sprite.source_rect.x >= options.padding);
    REQUIRE(sprite.source_rect.y >= options.padding);
    REQUIRE(sprite.source_rect.x + sprite.source_rect.width + options.padding <= page.width);
    REQUIRE(sprite.source_rect.y + sprite.source_rect.height + options.padding <= page.height);
    sprites.push_back(sprite);
  }

  for (size_t i = 0; i < sprites.size(); ++i) {
    for (size_t j = i + 1; j < sprites.size(); ++j) {
      REQUIRE_FALSE(RectsOverlap(sprites[i].source_rect, sprites[j].source_rect));
      const ris_atlas_packer::Rect& a = sprites[i].source_rect;
      const ris_atlas_packer::Rect& b = sprites[j].source_rect;
      const bool separated_x =
          a.x + a.width + options.padding <= b.x || b.x + b.width + options.padding <= a.x;
      const bool separated_y =
          a.y + a.height + options.padding <= b.y || b.y + b.height + options.padding <= a.y;
      // Each sprite reserves padding on every side, so neighbours are at least padding apart.
      // The reserved bands touch, so the clear gap is at least padding (2 * padding between
      // the opaque pixels when both sides contribute their padding).
      REQUIRE((separated_x || separated_y));
      if (separated_x) {
        const int32_t gap = a.x < b.x ? b.x - (a.x + a.width) : a.x - (b.x + b.width);
        REQUIRE(gap >= options.padding);
      }
      if (separated_y) {
        const int32_t gap = a.y < b.y ? b.y - (a.y + a.height) : a.y - (b.y + b.height);
        REQUIRE(gap >= options.padding);
      }
    }
  }

  RemoveTempDir(dir);
}

TEST_CASE("Sprites that do not fit open a second page", "[pack]") {
  const std::string dir = MakeTempDir("ris_atlas_pages");
  REQUIRE_FALSE(dir.empty());

  ris_atlas_packer::PackOptions options;
  options.max_width = 32;
  options.max_height = 32;
  options.padding = 0;
  ris_atlas_packer::AtlasBuilder builder(options);
  REQUIRE(builder.IsValid());

  for (int i = 0; i < 3; ++i) {
    const std::string png = dir + "/tile" + std::to_string(i) + ".png";
    REQUIRE(WriteSolidPng(png, 20, 20, 1, 2, 3, 255));
    REQUIRE(builder.AddPngFile(png.c_str()) == ris_atlas_packer::ErrorCode::Success);
  }

  ris_atlas_packer::Atlas atlas;
  REQUIRE(builder.Pack(atlas) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(atlas.PageCount() == 3);
  REQUIRE(atlas.SpriteCount() == 3);

  RemoveTempDir(dir);
}

TEST_CASE("Trim records the original size and the crop offset", "[pack]") {
  const std::string dir = MakeTempDir("ris_atlas_trim");
  REQUIRE_FALSE(dir.empty());
  const std::string png = dir + "/gem.png";
  REQUIRE(WriteTrimmedPng(png, 10, 8, 2, 3, 4, 2, 0, 255, 0));

  ris_atlas_packer::PackOptions options;
  options.max_width = 32;
  options.max_height = 32;
  options.padding = 1;
  options.trim = true;
  ris_atlas_packer::AtlasBuilder builder(options);
  REQUIRE(builder.AddPngFile(png.c_str()) == ris_atlas_packer::ErrorCode::Success);

  ris_atlas_packer::Atlas atlas;
  REQUIRE(builder.Pack(atlas) == ris_atlas_packer::ErrorCode::Success);

  ris_atlas_packer::Sprite sprite;
  REQUIRE(atlas.FindSprite("gem", sprite) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(sprite.trimmed);
  REQUIRE(sprite.original_width == 10);
  REQUIRE(sprite.original_height == 8);
  REQUIRE(sprite.trim_offset_x == 2);
  REQUIRE(sprite.trim_offset_y == 3);
  REQUIRE(sprite.source_rect.width == 4);
  REQUIRE(sprite.source_rect.height == 2);

  RemoveTempDir(dir);
}

TEST_CASE("Write then read round-trips the atlas description", "[io]") {
  const std::string dir = MakeTempDir("ris_atlas_roundtrip");
  REQUIRE_FALSE(dir.empty());
  const std::string png_a = dir + "/alpha.png";
  const std::string png_b = dir + "/beta.png";
  REQUIRE(WriteSolidPng(png_a, 5, 4, 255, 128, 0, 255));
  REQUIRE(WriteSolidPng(png_b, 3, 7, 0, 128, 255, 255));

  ris_atlas_packer::PackOptions options;
  options.max_width = 32;
  options.max_height = 32;
  options.padding = 1;
  ris_atlas_packer::AtlasBuilder builder(options);
  REQUIRE(builder.AddPngFile(png_a.c_str()) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(builder.AddPngFile(png_b.c_str()) == ris_atlas_packer::ErrorCode::Success);

  ris_atlas_packer::Atlas packed;
  REQUIRE(builder.Pack(packed) == ris_atlas_packer::ErrorCode::Success);
  const std::string out_dir = dir + "/out";
  REQUIRE(packed.Write(out_dir.c_str(), "bundle") == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(std::filesystem::exists(out_dir + "/bundle.json"));
  REQUIRE(std::filesystem::exists(out_dir + "/sprite_sheet_0.png"));

  ris_atlas_packer::Atlas loaded;
  REQUIRE(loaded.Load((out_dir + "/bundle.json").c_str()) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(loaded.PageCount() == packed.PageCount());
  REQUIRE(loaded.SpriteCount() == packed.SpriteCount());

  for (int32_t i = 0; i < packed.SpriteCount(); ++i) {
    ris_atlas_packer::Sprite before;
    ris_atlas_packer::Sprite after;
    REQUIRE(packed.GetSprite(i, before) == ris_atlas_packer::ErrorCode::Success);
    REQUIRE(loaded.FindSprite(before.name.c_str(), after) == ris_atlas_packer::ErrorCode::Success);
    REQUIRE(after.file_name == before.file_name);
    REQUIRE(after.page_name == before.page_name);
    REQUIRE(after.source_rect.x == before.source_rect.x);
    REQUIRE(after.source_rect.y == before.source_rect.y);
    REQUIRE(after.source_rect.width == before.source_rect.width);
    REQUIRE(after.source_rect.height == before.source_rect.height);
    REQUIRE(after.rotated == before.rotated);
    REQUIRE(after.trimmed == before.trimmed);
    REQUIRE(after.original_width == before.original_width);
    REQUIRE(after.original_height == before.original_height);
    REQUIRE(after.u0 == before.u0);
    REQUIRE(after.v1 == before.v1);
  }

  RemoveTempDir(dir);
}

TEST_CASE("Reader accepts a RisSpriteToolkit bundle without the extra fields", "[io]") {
  ris_atlas_packer::Atlas atlas;
  REQUIRE(atlas.Load("test_files/toolkit_bundle.json") == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(atlas.PageCount() == 1);
  REQUIRE(atlas.SpriteCount() == 1);

  ris_atlas_packer::Sprite sprite;
  REQUIRE(atlas.FindSprite("hero", sprite) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(sprite.source_rect.x == 1);
  REQUIRE(sprite.source_rect.y == 1);
  REQUIRE(sprite.source_rect.width == 4);
  REQUIRE(sprite.source_rect.height == 4);
  REQUIRE_FALSE(sprite.rotated);
  REQUIRE_FALSE(sprite.trimmed);
  REQUIRE(sprite.page_name == "sprite_sheet_0");
}

TEST_CASE("Non-PNG input is rejected", "[pack]") {
  const std::string dir = MakeTempDir("ris_atlas_reject");
  REQUIRE_FALSE(dir.empty());
  const std::string path = dir + "/note.txt";
  {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    REQUIRE(file != nullptr);
    std::fputs("not a png", file);
    std::fclose(file);
  }

  ris_atlas_packer::AtlasBuilder builder;
  REQUIRE(builder.AddPngFile(path.c_str()) == ris_atlas_packer::ErrorCode::UnsupportedFormat);
  RemoveTempDir(dir);
}

TEST_CASE("C API packs and finds a sprite", "[capi]") {
  const std::string dir = MakeTempDir("ris_atlas_capi");
  REQUIRE_FALSE(dir.empty());
  const std::string png = dir + "/icon.png";
  REQUIRE(WriteSolidPng(png, 4, 4, 9, 9, 9, 255));

  ris_atlas_packer_options options;
  ris_atlas_packer_options_init(&options);
  options.max_width = 16;
  options.max_height = 16;
  options.padding = 1;

  ris_atlas_packer_builder* builder = nullptr;
  REQUIRE(ris_atlas_packer_builder_create(&options, &builder) == RIS_ATLAS_PACKER_SUCCESS);
  REQUIRE(ris_atlas_packer_builder_add_png_file(builder, png.c_str(), nullptr) ==
          RIS_ATLAS_PACKER_SUCCESS);

  ris_atlas_packer_atlas* atlas = nullptr;
  REQUIRE(ris_atlas_packer_builder_pack(builder, &atlas) == RIS_ATLAS_PACKER_SUCCESS);
  REQUIRE(ris_atlas_packer_atlas_sprite_count(atlas) == 1);

  ris_atlas_packer_sprite_info sprite{};
  REQUIRE(ris_atlas_packer_atlas_find_sprite(atlas, "icon", &sprite) == RIS_ATLAS_PACKER_SUCCESS);
  REQUIRE(sprite.source_rect.x == 1);
  REQUIRE(sprite.source_rect.y == 1);

  ris_atlas_packer_atlas_destroy(atlas);
  ris_atlas_packer_builder_destroy(builder);
  RemoveTempDir(dir);
}
