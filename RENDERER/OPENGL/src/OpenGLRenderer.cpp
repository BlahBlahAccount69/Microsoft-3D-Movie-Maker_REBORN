#include "RebornRenderer.h"

#include <glad/glad.h>
#include <cstddef>
#include <string>

namespace reborn {
namespace {
const char* kVertexShader = R"GLSL(#version 330 core
layout(location=0) in vec3 aPosition;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec4 aColour;
uniform mat4 uViewProjection;
uniform mat4 uModel;
out vec3 vNormal;
out vec4 vColour;
void main() {
    gl_Position = uViewProjection * uModel * vec4(aPosition, 1.0);
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vColour = aColour;
})GLSL";

const char* kFragmentShader = R"GLSL(#version 330 core
in vec3 vNormal;
in vec4 vColour;
uniform vec3 uLightDirection;
uniform vec3 uLightColour;
uniform float uAmbient;
uniform float uDiffuse;
out vec4 FragColour;
void main() {
    float lambert = max(dot(normalize(vNormal), normalize(-uLightDirection)), 0.0);
    float light = uAmbient + uDiffuse * lambert;
    FragColour = vec4(vColour.rgb * uLightColour * light, vColour.a);
})GLSL";

GLuint Compile(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) { glDeleteShader(shader); return 0; }
    return shader;
}
}

OpenGLRenderer::OpenGLRenderer() = default;
OpenGLRenderer::~OpenGLRenderer() { Shutdown(); }

bool OpenGLRenderer::Initialise() {
    if (_initialised) return true;
    const GLuint vertex = Compile(GL_VERTEX_SHADER, kVertexShader);
    const GLuint fragment = Compile(GL_FRAGMENT_SHADER, kFragmentShader);
    if (!vertex || !fragment) {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return false;
    }
    _program = glCreateProgram();
    glAttachShader(_program, vertex);
    glAttachShader(_program, fragment);
    glLinkProgram(_program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint linked = GL_FALSE;
    glGetProgramiv(_program, GL_LINK_STATUS, &linked);
    if (!linked) { glDeleteProgram(_program); _program = 0; return false; }

    glGenVertexArrays(1, &_vao);
    glGenBuffers(1, &_vbo);
    glGenBuffers(1, &_ebo);
    _initialised = _vao != 0 && _vbo != 0 && _ebo != 0;
    if (!_initialised) Shutdown();
    return _initialised;
}

void OpenGLRenderer::Shutdown() {
    if (_ebo) glDeleteBuffers(1, &_ebo);
    if (_vbo) glDeleteBuffers(1, &_vbo);
    if (_vao) glDeleteVertexArrays(1, &_vao);
    if (_program) glDeleteProgram(_program);
    _ebo = _vbo = _vao = _program = 0;
    _indexCount = 0;
    _initialised = false;
}

bool OpenGLRenderer::Upload(const Mesh& mesh) {
    if (!_initialised || mesh.vertices.empty() || mesh.triangles.empty()) return false;
    std::vector<unsigned int> indices;
    indices.reserve(mesh.triangles.size()*3);
    for (const Triangle& tri : mesh.triangles) {
        if (tri.a >= mesh.vertices.size() || tri.b >= mesh.vertices.size() ||
            tri.c >= mesh.vertices.size()) return false;
        indices.push_back(tri.a); indices.push_back(tri.b); indices.push_back(tri.c);
    }
    glBindVertexArray(_vao);
    glBindBuffer(GL_ARRAY_BUFFER, _vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size()*sizeof(Vertex),
                 mesh.vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, _ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size()*sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, colour)));
    glBindVertexArray(0);
    _indexCount = static_cast<int>(indices.size());
    return true;
}

void OpenGLRenderer::Draw(const std::array<float, 16>& viewProjection,
                          const std::array<float, 16>& model,
                          const Lighting& lighting) {
    if (!_initialised || _indexCount == 0) return;
    glUseProgram(_program);
    glUniformMatrix4fv(glGetUniformLocation(_program, "uViewProjection"), 1, GL_FALSE, viewProjection.data());
    glUniformMatrix4fv(glGetUniformLocation(_program, "uModel"), 1, GL_FALSE, model.data());
    glUniform3f(glGetUniformLocation(_program, "uLightDirection"),
                lighting.direction.x, lighting.direction.y, lighting.direction.z);
    glUniform3f(glGetUniformLocation(_program, "uLightColour"),
                lighting.colour[0], lighting.colour[1], lighting.colour[2]);
    glUniform1f(glGetUniformLocation(_program, "uAmbient"), lighting.ambient);
    glUniform1f(glGetUniformLocation(_program, "uDiffuse"), lighting.diffuse);
    glBindVertexArray(_vao);
    glDrawElements(GL_TRIANGLES, _indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    glUseProgram(0);
}

bool OpenGLRenderer::IsInitialised() const { return _initialised; }

} // namespace reborn
