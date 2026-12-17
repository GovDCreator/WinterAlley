#pragma once
#include <string>

// ASSET_DIR is injected by CMake (absolute path to the assets folder).
#ifndef ASSET_DIR
#define ASSET_DIR "assets"
#endif

inline std::string assetPath(const std::string& relative)
{
    return std::string(ASSET_DIR) + "/" + relative;
}
