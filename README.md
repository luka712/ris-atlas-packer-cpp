# ris-atlas-packer-cpp

A C++ library and command-line tool that pack PNG images into texture atlas pages and read the atlas description back.

It has two layers:

- **C API** (`include/ris_atlas_packer*.hpp`, `ris_atlas_packer_*` functions): a stable C ABI for C# P/Invoke and other languages with C interop.
- **C++ API** (`include/ris-atlas-packer/`, namespace `ris_atlas_packer`): a thin layer over the C API. Fallible calls return `ErrorCode` and do not throw.

The CLI target is `ris-atlas-packer`. It links the library.

Version 0.1.0 reads and writes **PNG only**. The image load and save calls sit behind `LoadPngFile` and `WritePngFile` in the library sources so another format can be added later. That path is not built out in this version.

## Atlas file format

The description file is the JSON bundle written by [RisSpriteToolkit](https://github.com/luka712/RisSpriteToolkit). A reader that understands that bundle can read files from this tool. This library also accepts those files.

```json
{
  "version": "0.1.0",
  "app": "ris-atlas-packer",
  "sprite_sheets": [
    {
      "name": "sprite_sheet_0",
      "file_name": "sprite_sheet_0",
      "file_path": "sprite_sheet_0.png",
      "padding": 1,
      "format": "PNG",
      "width": 2048,
      "height": 2048,
      "sprites": [
        {
          "name": "hero",
          "file_name": "hero.png",
          "source_rect": { "x": 1, "y": 1, "width": 32, "height": 32 },
          "u0": 0.00048828,
          "u1": 0.01611328,
          "v0": 0.00048828,
          "v1": 0.01611328,
          "rotated": false,
          "trimmed": false,
          "original_width": 32,
          "original_height": 32,
          "trim_offset_x": 0,
          "trim_offset_y": 0
        }
      ]
    }
  ]
}
```

Fields kept from RisSpriteToolkit:

| Field | Meaning |
| --- | --- |
| `version`, `app` | File version and the tool that wrote it. This tool writes `ris-atlas-packer`. |
| `sprite_sheets[].name` | Page name, `sprite_sheet_0`, `sprite_sheet_1`, ... |
| `file_name` | Page name without an extension, matching the toolkit writer. |
| `file_path` | Page image file name, `sprite_sheet_0.png`. |
| `padding` | Padding used while packing. |
| `format` | `PNG`. |
| `sprites[].name` | Source file name without the extension. |
| `sprites[].file_name` | Source file name with the extension. |
| `source_rect` | Pixel rectangle on the page. Origin is the top-left. |
| `u0`, `u1`, `v0`, `v1` | Texture coordinates of that rectangle. |

Fields added by this library. RisSpriteToolkit ignores unknown JSON properties, so its loader can still read these files:

| Field | Meaning |
| --- | --- |
| `width`, `height` | Page size in pixels. When a toolkit file omits them, the reader recovers the size from the sprite rectangle and its UVs. |
| `rotated` | `true` if the sprite was rotated 90 degrees clockwise. `source_rect` then stores the swapped width and height. |
| `trimmed` | `true` if fully transparent borders were cropped. |
| `original_width`, `original_height` | Source image size before trimming. |
| `trim_offset_x`, `trim_offset_y` | Offset of the packed pixels inside the original image. |

Packing uses the same skyline algorithm as RisSpriteToolkit. Each sprite reserves `padding` pixels on every side, so the first sprite is placed at `(padding, padding)` and the gap between two sprites is `2 * padding`. By default every page is written at the maximum page size, which is what the toolkit does with its fixed sheet size.

Differences from RisSpriteToolkit:

- PNG is the only image format.
- Optional trim, optional 90 degree rotation, and optional power-of-two page sizes.
- When `--power-of-two` is set, the page is shrunk to the smallest power-of-two size that still holds the packed sprites. The maximum page size must itself be a power of two.
- The C++ API returns error codes. It does not throw.

## C++ API

```cpp
#include <ris-atlas-packer/ris_atlas_packer.hpp>

ris_atlas_packer::PackOptions options;
options.max_width = 1024;
options.max_height = 1024;
options.padding = 1;
options.trim = true;

ris_atlas_packer::AtlasBuilder builder(options);
builder.AddDirectory("sprites");

ris_atlas_packer::Atlas atlas;
if (builder.Pack(atlas) != ris_atlas_packer::ErrorCode::Success) {
  return;
}
atlas.Write("out", "atlas");

ris_atlas_packer::Atlas loaded;
loaded.Load("out/atlas.json");
ris_atlas_packer::Sprite sprite;
loaded.FindSprite("hero", sprite);
```

`PackOptions` defaults: page size 2048x2048, padding 1, no power-of-two shrink, no trim, no rotation, sheet name `sprite_sheet`.

## C API

```c
#include <ris_atlas_packer.hpp>

ris_atlas_packer_options options;
ris_atlas_packer_options_init(&options);
options.max_width = 1024;
options.max_height = 1024;

ris_atlas_packer_builder* builder = NULL;
ris_atlas_packer_builder_create(&options, &builder);
ris_atlas_packer_builder_add_directory(builder, "sprites", 0);

ris_atlas_packer_atlas* atlas = NULL;
ris_atlas_packer_builder_pack(builder, &atlas);
ris_atlas_packer_atlas_write(atlas, "out", "atlas");

ris_atlas_packer_atlas_destroy(atlas);
ris_atlas_packer_builder_destroy(builder);
```

Bool-like fields on the C structs are `uint32_t` (`0` or `1`).

## CLI

```
ris-atlas-packer --output <dir> [options] <png-or-folder>...
```

| Option | Default | Meaning |
| --- | --- | --- |
| `--output <dir>` | required | Directory for the page PNGs and the JSON file. |
| `--name <bundle>` | `atlas` | JSON file name without `.json`. |
| `--max-size <n>` | 2048 | Maximum page width and height. |
| `--max-width <n>` | 2048 | Maximum page width. |
| `--max-height <n>` | 2048 | Maximum page height. |
| `--padding <n>` | 1 | Padding in pixels. |
| `--power-of-two` | off | Shrink each page to a power-of-two size. |
| `--trim` | off | Crop fully transparent borders. |
| `--rotate` | off | Allow 90 degree clockwise rotation. |
| `--recursive` | off | Recurse into input folders. |
| `--sheet-name <name>` | `sprite_sheet` | Page base name. |

Folder inputs add every `.png` file, sorted by path. Other files in the folder are skipped.

## Build

- CMake 3.30 or newer
- A C++20 compiler
- vcpkg

Catch2 is the only vcpkg dependency, and only when tests are enabled. PNG read and write use vendored stb headers in `vendor/stb/`.

Copy `CMakeUserPresets.template.json` to `CMakeUserPresets.json` and set `VCPKG_ROOT`. Then:

```
cmake --preset debug
cmake --build --preset debug
```

Or use a script copied from `scripts/build_linux.template.sh`.

| Option | Default | Meaning |
| --- | --- | --- |
| `BUILD_SHARED_LIBS` | ON | Shared library, for P/Invoke. |
| `RIS_ATLAS_PACKER_BUILD_TESTS` | ON when this is the top-level project | Catch2 tests. |
| `RIS_ATLAS_PACKER_BUILD_CLI` | ON | Build `ris-atlas-packer`. |
| `RIS_ATLAS_PACKER_INSTALL` | ON | Install rules. |

Run the tests from the build directory:

```
./ris_atlas_packer_tests --order decl
```

## Download

Prebuilt archives for Linux x64 and ARM64, Windows x64 and ARM64, and macOS Apple Silicon are attached to every [GitHub release](https://github.com/luka712/ris-atlas-packer-cpp/releases). See [RELEASING.md](./RELEASING.md).

Windows builds use the dynamic MSVC runtime. Install the Visual C++ Redistributable on the target machine.
