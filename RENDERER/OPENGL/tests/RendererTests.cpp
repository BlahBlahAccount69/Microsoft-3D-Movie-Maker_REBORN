#include "RebornRenderer.h"
#include <cassert>
#include <cmath>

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
    return 0;
}
