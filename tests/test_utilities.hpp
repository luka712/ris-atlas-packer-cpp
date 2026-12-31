#pragma once

#include <stdint.h>

#include <string>

// Writes a solid RGBA PNG. Returns false on failure.
bool WriteSolidPng(const std::string& path, int32_t width, int32_t height, uint8_t r, uint8_t g,
                   uint8_t b, uint8_t a);

// Writes a PNG that is fully transparent except for an opaque rectangle.
bool WriteTrimmedPng(const std::string& path, int32_t width, int32_t height, int32_t rect_x,
                     int32_t rect_y, int32_t rect_w, int32_t rect_h, uint8_t r, uint8_t g,
                     uint8_t b);

// Creates a unique temporary directory and returns its path.
std::string MakeTempDir(const std::string& prefix);

// Removes a directory tree. Failures are ignored.
void RemoveTempDir(const std::string& path);
