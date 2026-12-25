#include "BRenderMeshAdapter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace reborn {
namespace {

float Scalar(br_scalar value) {
    return BrScalarToFloat(value);
}

float Fraction(br_fraction value) {
    return BrScalarToFloat(BrFractionToScalar(value));
}

std::array<float, 4> MaterialColour(const br_material* material) {
    if (!material) return {1.0f, 1.0f, 1.0f, 1.0f};
    const float alpha = static_cast<float>(material->opacity) / 255.0f;
    return {
        static_cast<float>(BR_RED(material->colour)) / 255.0f,
        static_cast<float>(BR_GRN(material->colour)) / 255.0f,
        static_cast<float>(BR_BLU(material->colour)) / 255.0f,
        alpha
    };
}

Vec3 VertexNormal(const br_vertex& vertex) {
    return Normalize({
        Fraction(vertex.n.v[0]),
        Fraction(vertex.n.v[1]),
        Fraction(vertex.n.v[2])
    });
}

} // namespace

bool BuildMeshFromBRender(const br_model* model,
                          const br_material* inheritedMaterial,
                          Mesh& output) {
    output.vertices.clear();
    output.triangles.clear();

    if (!model || !model->vertices || !model->faces ||
        model->nvertices == 0 || model->nfaces == 0)
        return false;

    // Duplicate vertices per face. This permits per-face material colours
    // and preserves BRender's hard edges without relying on vertex welding.
    output.vertices.reserve(static_cast<std::size_t>(model->nfaces) * 3);
    output.triangles.reserve(model->nfaces);

    for (std::size_t faceIndex = 0; faceIndex < model->nfaces; ++faceIndex) {
        const br_face& face = model->faces[faceIndex];
        const br_material* material = face.material ? face.material : inheritedMaterial;
        const auto colour = MaterialColour(material);

        Triangle triangle;
        std::uint32_t* indices[3] = { &triangle.a, &triangle.b, &triangle.c };

        for (int corner = 0; corner < 3; ++corner) {
            const std::uint16_t vertexIndex = face.vertices[corner];
            if (vertexIndex >= model->nvertices) {
                output.vertices.clear();
                output.triangles.clear();
                return false;
            }

            const br_vertex& sourceVertex = model->vertices[vertexIndex];
            Vertex vertex;
            vertex.position = {
                Scalar(sourceVertex.p.v[0]),
                Scalar(sourceVertex.p.v[1]),
                Scalar(sourceVertex.p.v[2])
            };
            vertex.normal = VertexNormal(sourceVertex);
            if (Dot(vertex.normal, vertex.normal) < 1.0e-8f) {
                vertex.normal = Normalize({
                    Fraction(face.n.v[0]),
                    Fraction(face.n.v[1]),
                    Fraction(face.n.v[2])
                });
            }
            vertex.colour = colour;

            *indices[corner] = static_cast<std::uint32_t>(output.vertices.size());
            output.vertices.push_back(vertex);
        }
        output.triangles.push_back(triangle);
    }

    return !output.vertices.empty() && !output.triangles.empty();
}

void BRenderMatrix34ToOpenGL(const br_matrix34& source,
                             float destination[16]) {
    if (!destination) return;

    // BRender stores its affine matrix as four rows of three values.
    // OpenGL consumes a column-major 4x4 matrix.
    destination[0]  = Scalar(source.m[0][0]);
    destination[1]  = Scalar(source.m[1][0]);
    destination[2]  = Scalar(source.m[2][0]);
    destination[3]  = 0.0f;

    destination[4]  = Scalar(source.m[0][1]);
    destination[5]  = Scalar(source.m[1][1]);
    destination[6]  = Scalar(source.m[2][1]);
    destination[7]  = 0.0f;

    destination[8]  = Scalar(source.m[0][2]);
    destination[9]  = Scalar(source.m[1][2]);
    destination[10] = Scalar(source.m[2][2]);
    destination[11] = 0.0f;

    destination[12] = Scalar(source.m[3][0]);
    destination[13] = Scalar(source.m[3][1]);
    destination[14] = Scalar(source.m[3][2]);
    destination[15] = 1.0f;
}

} // namespace reborn
