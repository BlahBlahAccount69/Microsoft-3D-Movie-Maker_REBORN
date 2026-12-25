#pragma once

#include <cstdint>
#include <vector>

namespace reborn {

struct Rgb8 {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
};

// Converts top-down RGBA8 pixels to indices in the caller's active palette.
// rgbaStride and indexedStride are byte counts; zero selects tightly packed rows.
// The palette is not modified and its ordering is preserved exactly.
bool ConvertRgbaToIndexed(const std::uint8_t* rgba,
                          int width,
                          int height,
                          int rgbaStride,
                          const Rgb8* palette,
                          int paletteSize,
                          std::vector<std::uint8_t>& indexed,
                          int indexedStride = 0,
                          const std::uint8_t* backgroundIndices = nullptr,
                          int backgroundStride = 0);

} // namespace reborn
