# Releasing

Releases are built and published to [GitHub Releases](https://github.com/luka712/ris-atlas-packer-cpp/releases)
by [`publish.yml`](./.github/workflows/publish.yml).

| Push to | GitHub release | Tag |
| --- | --- | --- |
| `develop` | pre-release | `v<version>-dev.<run number>` |
| `main` | release | `v<version>` |

Every release contains one archive per platform plus `SHA256SUMS.txt`:

| Asset | Platform |
| --- | --- |
| `ris_atlas_packer-v<version>-linux-x64.tar.gz` | Linux x64 |
| `ris_atlas_packer-v<version>-linux-arm64.tar.gz` | Linux ARM64 |
| `ris_atlas_packer-v<version>-win-x64.zip` | Windows x64 |
| `ris_atlas_packer-v<version>-win-arm64.zip` | Windows ARM64 |
| `ris_atlas_packer-v<version>-osx-arm64.tar.gz` | macOS Apple Silicon |

The Windows DLL uses the dynamic MSVC runtime, so the target machine needs the [Microsoft Visual C++ Redistributable](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) (x64 or ARM64). The archive layout is:

```
ris_atlas_packer-v<version>-<rid>/
  bin/      ris-atlas-packer | ris-atlas-packer.exe, and ris_atlas_packer.dll on Windows
  lib/      libris_atlas_packer.so | libris_atlas_packer.dylib | ris_atlas_packer.lib (import lib, Windows)
  include/ris_atlas_packer/*.h(pp)
  share/ris_atlas_packer/LICENSE, THIRD_PARTY_NOTICES.md
```

The workflow builds and runs the tests on every platform before anything is published.

## Cutting a release

1. Bump the version in `CMakeLists.txt` (`project(... VERSION x.y.z)`) and `vcpkg.json`; they must match (the workflow checks this). Update `CHANGELOG.md`.
2. Merge your branch into `develop`: a pre-release is published. Download and try it.
3. Merge `develop` into `main`: the release `v<version>` is published. The workflow fails if that tag already exists, so always bump first.

## Using a release

- **C# (P/Invoke):** take the library from the archive for the platform (`bin/ris_atlas_packer.dll`, `lib/libris_atlas_packer.so`, `lib/libris_atlas_packer.dylib`) and ship it as `runtimes/<rid>/native/`. On Windows, install the Visual C++ Redistributable on the target machine.
- **C / C++:** add `include/` to the include path (headers are in `ris_atlas_packer/`) and link against `lib/`.
- **CLI:** `bin/ris-atlas-packer` (or `ris-atlas-packer.exe`). On Linux and macOS the binary looks for the shared library next to the install layout via its runtime path.
