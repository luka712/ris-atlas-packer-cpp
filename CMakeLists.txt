cmake_minimum_required(VERSION 3.30)

project(ris_atlas_packer
        VERSION 0.1.0
        DESCRIPTION "C++ library and CLI for packing PNG images into texture atlases"
        HOMEPAGE_URL "https://github.com/luka712/ris-atlas-packer-cpp"
        LANGUAGES CXX)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
if(NOT DEFINED BUILD_SHARED_LIBS)
    # The library is primarily consumed through P/Invoke, so default to shared.
    set(BUILD_SHARED_LIBS ON)
endif()

option(RIS_ATLAS_PACKER_BUILD_TESTS "Build the Catch2 test executable" ${PROJECT_IS_TOP_LEVEL})
option(RIS_ATLAS_PACKER_BUILD_CLI "Build the ris-atlas-packer command-line tool" ON)
option(RIS_ATLAS_PACKER_INSTALL "Generate install rules" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
# This project does not use C++ modules. Clang builds otherwise require clang-scan-deps.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# ---------------------------------------------------------------------------
# Library
# ---------------------------------------------------------------------------
set(TARGET_NAME ris_atlas_packer)

file(GLOB_RECURSE LIB_SRC_FILES CONFIGURE_DEPENDS src/*.cpp)
add_library(${TARGET_NAME} ${LIB_SRC_FILES})
add_library(ris_atlas_packer::ris_atlas_packer ALIAS ${TARGET_NAME})

target_compile_features(${TARGET_NAME} PUBLIC cxx_std_20)

target_include_directories(${TARGET_NAME}
        PUBLIC
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>"
            "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/vendor"
)

if(BUILD_SHARED_LIBS)
    target_compile_definitions(${TARGET_NAME} PRIVATE RIS_ATLAS_PACKER_BUILDING)
else()
    target_compile_definitions(${TARGET_NAME} PUBLIC RIS_ATLAS_PACKER_STATIC)
endif()

set_target_properties(${TARGET_NAME} PROPERTIES EXPORT_NAME ris_atlas_packer)
set_target_properties(${TARGET_NAME} PROPERTIES
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR})

configure_file(
        cmake/ris_atlas_packer_config.hpp.in
        "${CMAKE_CURRENT_BINARY_DIR}/include/ris-atlas-packer/ris_atlas_packer_config.hpp"
        @ONLY)

# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
if(RIS_ATLAS_PACKER_BUILD_CLI)
    add_executable(ris-atlas-packer cli/main.cpp)
    target_link_libraries(ris-atlas-packer PRIVATE ${TARGET_NAME})
    set_target_properties(ris-atlas-packer PROPERTIES
            BUILD_RPATH "$<TARGET_FILE_DIR:${TARGET_NAME}>"
            INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}")
    if(WIN32 AND BUILD_SHARED_LIBS)
        add_custom_command(TARGET ris-atlas-packer POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:${TARGET_NAME}>"
                        "$<TARGET_FILE_DIR:ris-atlas-packer>")
    endif()
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(RIS_ATLAS_PACKER_BUILD_TESTS)
    find_package(Catch2 CONFIG REQUIRED)

    set(TESTS_NAME ${TARGET_NAME}_tests)
    file(GLOB TEST_SRC_FILES CONFIGURE_DEPENDS tests/*.cpp)

    add_executable(${TESTS_NAME} ${TEST_SRC_FILES})
    target_include_directories(${TESTS_NAME} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tests"
            "${CMAKE_CURRENT_SOURCE_DIR}/vendor")
    target_link_libraries(${TESTS_NAME} PRIVATE
            ${TARGET_NAME}
            Catch2::Catch2
            Catch2::Catch2WithMain
    )

    if(RIS_ATLAS_PACKER_BUILD_CLI)
        add_dependencies(${TESTS_NAME} ris-atlas-packer)
        target_compile_definitions(${TESTS_NAME} PRIVATE
                RIS_ATLAS_PACKER_CLI_PATH="$<TARGET_FILE:ris-atlas-packer>")
    endif()

    if(WIN32 AND BUILD_SHARED_LIBS)
        add_custom_command(TARGET ${TESTS_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "$<TARGET_FILE:${TARGET_NAME}>"
                        "$<TARGET_FILE_DIR:${TESTS_NAME}>")
    endif()

    # Tests load their input files relative to the working directory.
    file(COPY test_files DESTINATION ${CMAKE_BINARY_DIR})
endif()

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
if(RIS_ATLAS_PACKER_INSTALL)
    install(TARGETS ${TARGET_NAME}
            EXPORT ris_atlas_packerTargets
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )

    if(RIS_ATLAS_PACKER_BUILD_CLI)
        install(TARGETS ris-atlas-packer
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()

    # Public headers live in <prefix>/include/ris_atlas_packer/.
    install(DIRECTORY include/
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ris_atlas_packer
            FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/include/ris-atlas-packer/ris_atlas_packer_config.hpp"
            DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/ris_atlas_packer/ris-atlas-packer)

    install(EXPORT ris_atlas_packerTargets
            NAMESPACE ris_atlas_packer::
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ris_atlas_packer)

    configure_package_config_file(
            cmake/ris_atlas_packerConfig.cmake.in
            "${CMAKE_CURRENT_BINARY_DIR}/ris_atlas_packerConfig.cmake"
            INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ris_atlas_packer)
    write_basic_package_version_file(
            "${CMAKE_CURRENT_BINARY_DIR}/ris_atlas_packerConfigVersion.cmake"
            VERSION ${PROJECT_VERSION}
            COMPATIBILITY SameMajorVersion)

    install(FILES
            "${CMAKE_CURRENT_BINARY_DIR}/ris_atlas_packerConfig.cmake"
            "${CMAKE_CURRENT_BINARY_DIR}/ris_atlas_packerConfigVersion.cmake"
            DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/ris_atlas_packer)

    install(FILES LICENSE THIRD_PARTY_NOTICES.md
            DESTINATION ${CMAKE_INSTALL_DATADIR}/ris_atlas_packer)
endif()
