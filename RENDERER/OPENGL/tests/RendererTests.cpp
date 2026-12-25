#include "RebornRenderer.h"
#include "PaletteConversion.h"
#include <cassert>
#include <cmath>
#include <cstdint>
#include <vector>

int main() {
    using namespace reborn;
    Transform a, b;
    a.position = {0, 0, 0};
    b.position = {10, 4, -2};
    b.scale = {3, 3, 3};
    const Transform middle = Interpolate(a, b, 0.5f);
    assert(std::fabs(middle.position.x - 5.0f) < 0.001f);
    assert(std::fabs(middle.position.y - 2.0f) < 0.001f);
    assert(std::fabs(middle.scale.x - 2.0f) < 0.001f);

    Mesh mesh;
    mesh.vertices = {
        {{0,0,0}}, {{1,0,0}}, {{0,1,0}}, {{0,0,1}}
    };
    mesh.triangles = {{0,1,2}, {0,3,1}};
    CalculateSmoothNormals(mesh, 180.0f);
    for (const Vertex& vertex : mesh.vertices)
        assert(std::isfinite(vertex.normal.x) &&
               std::isfinite(vertex.normal.y) &&
               std::isfinite(vertex.normal.z));

    Lighting light;
    light.direction = {0, -1, 0};
    ApplyLambertShading(mesh, light);
    for (const Vertex& vertex : mesh.vertices)
        assert(vertex.colour[0] >= 0.0f && vertex.colour[0] <= 1.0f);

    const Rgb8 palette[] = {
        {0, 0, 0}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {255, 255, 255}
    };
    const std::uint8_t rgba[] = {
        255,0,0,255, 0,255,0,255, 0,0,255,255,
        255,255,255,255, 0,0,0,255, 255,0,0,0
    };
    std::vector<std::uint8_t> indexed;
    assert(ConvertRgbaToIndexed(rgba, 3, 2, 12, palette, 5, indexed));
    assert(indexed.size() == 6);
    assert(indexed[0] == 1 && indexed[1] == 2 && indexed[2] == 3);
    assert(indexed[3] == 4 && indexed[4] == 0 && indexed[5] == 0);

    const std::uint8_t existingBackground[] = {2, 2, 2, 2, 2, 2};
    assert(ConvertRgbaToIndexed(rgba, 3, 2, 12, palette, 5, indexed, 3,
                                existingBackground, 3));
    assert(indexed[5] == 2); // A transparent renderer pixel preserves the scene background.

    const std::uint8_t paddedRgba[] = {
        255,0,0,255, 0,0,255,255, 99,99,99,99,
        0,255,0,255, 255,255,255,255, 99,99,99,99
    };
    assert(ConvertRgbaToIndexed(paddedRgba, 2, 2, 12, palette, 5,
                                indexed, 3));
    assert(indexed.size() == 6);
    assert(indexed[0] == 1 && indexed[1] == 3 && indexed[2] == 0);
    assert(indexed[3] == 2 && indexed[4] == 4 && indexed[5] == 0);

    assert(!ConvertRgbaToIndexed(nullptr, 2, 2, 8, palette, 5, indexed));
    assert(!ConvertRgbaToIndexed(rgba, 3, 2, 8, palette, 5, indexed));
    assert(!ConvertRgbaToIndexed(rgba, 3, 2, 12, palette, 0, indexed));
    return 0;
}
