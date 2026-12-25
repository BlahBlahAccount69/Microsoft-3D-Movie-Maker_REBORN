#include "PaletteConversion.h"

#include <algorithm>
#include <cstddef>
#include <limits>

namespace reborn {
namespace {

int NearestPaletteEntry(int red, int green, int blue,
                        const Rgb8* palette, int paletteSize) {
    std::uint32_t bestDistance = std::numeric_limits<std::uint32_t>::max();
    int bestIndex = 0;
    for (int i = 0; i < paletteSize; ++i) {
        const int dr = red - palette[i].red;
        const int dg = green - palette[i].green;
        const int db = blue - palette[i].blue;
        // Green contributes more to perceived brightness than red or blue.
        const std::uint32_t distance =
            static_cast<std::uint32_t>(dr * dr * 2 + dg * dg * 4 + db * db);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestIndex = i;
            if (distance == 0) break;
        }
    }
    return bestIndex;
}

} // namespace

bool ConvertRgbaToIndexed(const std::uint8_t* rgba,
                          int width,
                          int height,
                          int rgbaStride,
                          const Rgb8* palette,
                          int paletteSize,
                          std::vector<std::uint8_t>& indexed,
                          int indexedStride,
                          const std::uint8_t* backgroundIndices,
                          int backgroundStride) {
    if (!rgba || !palette || width <= 0 || height <= 0 ||
        paletteSize <= 0 || paletteSize > 256)
        return false;

    const std::size_t rowBytes = static_cast<std::size_t>(width);
    if (rowBytes > std::numeric_limits<std::size_t>::max() / 4 ||
        rowBytes > std::numeric_limits<std::size_t>::max() /
                   static_cast<std::size_t>(height))
        return false;
    const std::size_t sourceMinimum = rowBytes * 4;
    const std::size_t destinationMinimum = rowBytes;
    if (rgbaStride == 0) rgbaStride = static_cast<int>(sourceMinimum);
    if (indexedStride == 0) indexedStride = static_cast<int>(destinationMinimum);
    if (backgroundStride == 0) backgroundStride = indexedStride;
    if (rgbaStride < 0 || indexedStride < 0 || backgroundStride < 0 ||
        static_cast<std::size_t>(rgbaStride) < sourceMinimum ||
        static_cast<std::size_t>(indexedStride) < destinationMinimum ||
        (backgroundIndices && static_cast<std::size_t>(backgroundStride) < destinationMinimum))
        return false;

    if (static_cast<std::size_t>(indexedStride) >
        std::numeric_limits<std::size_t>::max() / static_cast<std::size_t>(height))
        return false;
    const std::size_t outputSize =
        static_cast<std::size_t>(indexedStride) * static_cast<std::size_t>(height);
    indexed.assign(outputSize, 0);
    if (backgroundIndices) {
        for (int y = 0; y < height; ++y)
            std::copy(backgroundIndices + static_cast<std::size_t>(y) * backgroundStride,
                      backgroundIndices + static_cast<std::size_t>(y) * backgroundStride + width,
                      indexed.data() + static_cast<std::size_t>(y) * indexedStride);
    }

    for (int y = 0; y < height; ++y) {
        const std::uint8_t* source =
            rgba + static_cast<std::size_t>(y) * static_cast<std::size_t>(rgbaStride);
        std::uint8_t* destination =
            indexed.data() + static_cast<std::size_t>(y) *
                             static_cast<std::size_t>(indexedStride);
        for (int x = 0; x < width; ++x) {
            const std::uint8_t* pixel = source + static_cast<std::size_t>(x) * 4;
            const int alpha = pixel[3];
            if (alpha == 0) continue; // Preserve the existing movie background.
            int backgroundRed = 0, backgroundGreen = 0, backgroundBlue = 0;
            if (backgroundIndices) {
                const int backgroundIndex = backgroundIndices[
                    static_cast<std::size_t>(y) * backgroundStride + x];
                if (backgroundIndex >= paletteSize) return false;
                backgroundRed = palette[backgroundIndex].red;
                backgroundGreen = palette[backgroundIndex].green;
                backgroundBlue = palette[backgroundIndex].blue;
            }
            const int inverseAlpha = 255 - alpha;
            const int red = (pixel[0] * alpha + backgroundRed * inverseAlpha + 127) / 255;
            const int green = (pixel[1] * alpha + backgroundGreen * inverseAlpha + 127) / 255;
            const int blue = (pixel[2] * alpha + backgroundBlue * inverseAlpha + 127) / 255;
            destination[x] = static_cast<std::uint8_t>(
                NearestPaletteEntry(red, green, blue, palette, paletteSize));
        }
    }
    return true;
}

} // namespace reborn
