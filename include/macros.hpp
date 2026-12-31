#pragma once

/**
 * @file macros.hpp
 * @brief API_EXPORT symbol visibility macro used by the public headers.
 *
 * @note AI-generated documentation.
 */

// Symbol visibility.
//  - RIS_ATLAS_PACKER_STATIC   : defined (publicly) when the library is built as a static library.
//  - RIS_ATLAS_PACKER_BUILDING : defined privately while building the shared library itself.
#ifndef API_EXPORT

#if defined(RIS_ATLAS_PACKER_STATIC) && (defined(_WIN32) || defined(_WIN64))
#define API_EXPORT
#elif defined(_WIN32) || defined(_WIN64)
#if defined(RIS_ATLAS_PACKER_BUILDING)
#define API_EXPORT __declspec(dllexport)
#else
#define API_EXPORT __declspec(dllimport)
#endif
#else
// For Linux / macOS using GCC or Clang
#define API_EXPORT __attribute__((visibility("default")))
#endif

#endif  // API_EXPORT
