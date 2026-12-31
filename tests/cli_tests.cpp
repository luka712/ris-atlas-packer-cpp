#include <catch2/catch_test_macros.hpp>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "ris-atlas-packer/ris_atlas_packer.hpp"
#include "test_utilities.hpp"

#ifndef RIS_ATLAS_PACKER_CLI_PATH
#define RIS_ATLAS_PACKER_CLI_PATH "ris-atlas-packer"
#endif

TEST_CASE("CLI packs a folder of PNG files", "[cli]") {
  const std::string dir = MakeTempDir("ris_atlas_cli");
  REQUIRE_FALSE(dir.empty());
  const std::string input = dir + "/in";
  const std::string output = dir + "/out";
  std::filesystem::create_directory(input);
  REQUIRE(WriteSolidPng(input + "/red.png", 6, 6, 255, 0, 0, 255));
  REQUIRE(WriteSolidPng(input + "/green.png", 4, 8, 0, 255, 0, 255));
  REQUIRE(WriteTrimmedPng(input + "/blue.png", 8, 8, 1, 1, 3, 3, 0, 0, 255));

  std::string cli = RIS_ATLAS_PACKER_CLI_PATH;
  for (char& ch : cli) {
    if (ch == '\\') {
      ch = '/';
    }
  }
  std::string command = std::string("\"") + cli + "\" --output \"" + output +
                        "\" --name cli_atlas --max-size 64 --padding 1 --trim \"" + input + "\"";
#ifdef _WIN32
  // cmd.exe strips the first quoted argument unless the whole command is quoted again.
  command = "\"" + command + "\"";
#endif
  const int status = std::system(command.c_str());
  REQUIRE(status == 0);
  REQUIRE(std::filesystem::exists(output + "/cli_atlas.json"));
  REQUIRE(std::filesystem::exists(output + "/sprite_sheet_0.png"));

  ris_atlas_packer::Atlas atlas;
  REQUIRE(atlas.Load((output + "/cli_atlas.json").c_str()) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(atlas.SpriteCount() == 3);

  ris_atlas_packer::Sprite blue;
  REQUIRE(atlas.FindSprite("blue", blue) == ris_atlas_packer::ErrorCode::Success);
  REQUIRE(blue.trimmed);
  REQUIRE(blue.source_rect.width == 3);
  REQUIRE(blue.source_rect.height == 3);
  REQUIRE(blue.trim_offset_x == 1);
  REQUIRE(blue.trim_offset_y == 1);

  RemoveTempDir(dir);
}
