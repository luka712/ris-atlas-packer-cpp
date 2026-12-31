# Changelog

## [Unreleased]

## [0.1.0] - 2026-12-31

- C API and C++ API for packing PNG images into atlas pages and reading the atlas description.
- Skyline packing with padding, multiple pages, optional trim, optional rotation, and optional power-of-two page sizes.
- Atlas JSON compatible with the RisSpriteToolkit bundle format, plus trim and rotation fields.
- `ris-atlas-packer` CLI for packing PNG files or folders.
- Catch2 tests for packing, description round-trip, and the CLI.
- GitHub Actions publish workflow with prebuilt libraries and the CLI for Linux x64 and arm64, Windows x64 and arm64, and macOS arm64.
