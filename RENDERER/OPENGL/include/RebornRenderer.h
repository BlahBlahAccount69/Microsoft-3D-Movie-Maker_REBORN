#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace reborn {

struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(const Vec3& v) const;
    Vec3 operator-(const Vec3& v) const;
    Vec3 operator*(float s) const;
};

struct Quaternion {
    float x = 0, y = 0, z = 0, w = 1;
};

struct Transform {
    Vec3 position;
    Quaternion rotation;
    Vec3 scale{1, 1, 1};
};

struct Vertex {
    Vec3 position;
    Vec3 normal{0, 1, 0};
    std::array<float, 2> uv{0, 0};
    std::array<float, 4> colour{1, 1, 1, 1};
};

struct Triangle {
    std::uint32_t a = 0, b = 0, c = 0;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    int textureWidth = 0;
    int textureHeight = 0;
    std::vector<std::uint8_t> textureRgba;
};

struct Lighting {
    Vec3 direction{0.35f, -1.0f, 0.25f};
    std::array<float, 3> colour{1, 1, 1};
    float ambient = 0.25f;
    float diffuse = 0.75f;
};

Vec3 Normalize(const Vec3& value);
float Dot(const Vec3& a, const Vec3& b);
Transform Interpolate(const Transform& previous, const Transform& current, float alpha);
void CalculateSmoothNormals(Mesh& mesh, float smoothingAngleDegrees = 60.0f);
void ApplyLambertShading(Mesh& mesh, const Lighting& lighting);

class OpenGLRenderer {
public:
    OpenGLRenderer();
    ~OpenGLRenderer();
    OpenGLRenderer(const OpenGLRenderer&) = delete;
    OpenGLRenderer& operator=(const OpenGLRenderer&) = delete;

    // Call with a current OpenGL 3.3 core context and a loaded GLAD function table.
    bool Initialise();
    void Shutdown();
    bool Upload(const Mesh& mesh);
    void Draw(const std::array<float, 16>& viewProjection,
              const std::array<float, 16>& model,
              const Lighting& lighting);
    bool IsInitialised() const;

private:
    unsigned int _program = 0;
    unsigned int _vao = 0;
    unsigned int _vbo = 0;
    unsigned int _ebo = 0;
    unsigned int _texture = 0;
    bool _hasTexture = false;
    int _indexCount = 0;
    bool _initialised = false;
};

} // namespace reborn
