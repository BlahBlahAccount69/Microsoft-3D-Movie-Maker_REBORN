#include "RebornRenderer.h"

#include <algorithm>
#include <cmath>

namespace reborn {
namespace {
constexpr float kPi = 3.14159265358979323846f;

float Clamp01(float v) { return std::max(0.0f, std::min(1.0f, v)); }

Quaternion NormaliseQuaternion(Quaternion q) {
    const float length = std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
    if (length <= 1.0e-7f) return {};
    q.x /= length; q.y /= length; q.z /= length; q.w /= length;
    return q;
}

Quaternion Slerp(Quaternion a, Quaternion b, float t) {
    a = NormaliseQuaternion(a);
    b = NormaliseQuaternion(b);
    float cosine = a.x*b.x + a.y*b.y + a.z*b.z + a.w*b.w;
    if (cosine < 0.0f) {
        cosine = -cosine;
        b = {-b.x, -b.y, -b.z, -b.w};
    }
    if (cosine > 0.9995f) {
        return NormaliseQuaternion({
            a.x + t*(b.x-a.x), a.y + t*(b.y-a.y),
            a.z + t*(b.z-a.z), a.w + t*(b.w-a.w)
        });
    }
    const float angle = std::acos(std::max(-1.0f, std::min(1.0f, cosine)));
    const float sine = std::sin(angle);
    const float wa = std::sin((1.0f-t)*angle) / sine;
    const float wb = std::sin(t*angle) / sine;
    return {wa*a.x+wb*b.x, wa*a.y+wb*b.y, wa*a.z+wb*b.z, wa*a.w+wb*b.w};
}

Vec3 FaceNormal(const Vertex& a, const Vertex& b, const Vertex& c) {
    return Normalize({
        (b.position.y-a.position.y)*(c.position.z-a.position.z) -
            (b.position.z-a.position.z)*(c.position.y-a.position.y),
        (b.position.z-a.position.z)*(c.position.x-a.position.x) -
            (b.position.x-a.position.x)*(c.position.z-a.position.z),
        (b.position.x-a.position.x)*(c.position.y-a.position.y) -
            (b.position.y-a.position.y)*(c.position.x-a.position.x)
    });
}
}

Vec3 Vec3::operator+(const Vec3& v) const { return {x+v.x, y+v.y, z+v.z}; }
Vec3 Vec3::operator-(const Vec3& v) const { return {x-v.x, y-v.y, z-v.z}; }
Vec3 Vec3::operator*(float s) const { return {x*s, y*s, z*s}; }

float Dot(const Vec3& a, const Vec3& b) { return a.x*b.x + a.y*b.y + a.z*b.z; }

Vec3 Normalize(const Vec3& value) {
    const float length = std::sqrt(Dot(value, value));
    if (length <= 1.0e-7f) return {};
    return value * (1.0f / length);
}

Transform Interpolate(const Transform& previous, const Transform& current, float alpha) {
    const float t = Clamp01(alpha);
    return {
        previous.position + (current.position-previous.position)*t,
        Slerp(previous.rotation, current.rotation, t),
        previous.scale + (current.scale-previous.scale)*t
    };
}

void CalculateSmoothNormals(Mesh& mesh, float smoothingAngleDegrees) {
    if (mesh.vertices.empty()) return;
    const float angle = std::max(0.0f, std::min(180.0f, smoothingAngleDegrees));
    const float threshold = std::cos(angle*kPi/180.0f);
    std::vector<Vec3> faceNormals(mesh.triangles.size());
    std::vector<std::vector<std::size_t>> adjacent(mesh.vertices.size());

    for (std::size_t i=0; i<mesh.triangles.size(); ++i) {
        const Triangle& tri = mesh.triangles[i];
        if (tri.a >= mesh.vertices.size() || tri.b >= mesh.vertices.size() ||
            tri.c >= mesh.vertices.size()) continue;
        faceNormals[i] = FaceNormal(mesh.vertices[tri.a], mesh.vertices[tri.b], mesh.vertices[tri.c]);
        adjacent[tri.a].push_back(i);
        adjacent[tri.b].push_back(i);
        adjacent[tri.c].push_back(i);
    }

    for (std::size_t vertex=0; vertex<mesh.vertices.size(); ++vertex) {
        Vec3 sum{};
        for (std::size_t face : adjacent[vertex]) {
            const Vec3 base = faceNormals[face];
            Vec3 contribution{};
            for (std::size_t candidate : adjacent[vertex]) {
                if (Dot(base, faceNormals[candidate]) >= threshold)
                    contribution = contribution + faceNormals[candidate];
            }
            sum = sum + contribution;
        }
        mesh.vertices[vertex].normal = Normalize(sum);
    }
}

void ApplyLambertShading(Mesh& mesh, const Lighting& lighting) {
    const Vec3 toLight = Normalize(lighting.direction * -1.0f);
    const float ambient = Clamp01(lighting.ambient);
    const float diffuse = std::max(0.0f, lighting.diffuse);
    for (Vertex& vertex : mesh.vertices) {
        const float intensity = std::min(1.0f, ambient +
            diffuse*std::max(0.0f, Dot(Normalize(vertex.normal), toLight)));
        for (int channel=0; channel<3; ++channel)
            vertex.colour[channel] *= intensity * Clamp01(lighting.colour[channel]);
    }
}

} // namespace reborn
