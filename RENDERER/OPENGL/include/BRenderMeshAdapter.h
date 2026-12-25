#pragma once

#include "RebornRenderer.h"
#include <cstddef>

extern "C" {
#include "brender.h"
}

namespace reborn {

// Converts one BRender model into the renderer's triangle-list format.
// Face materials override the actor's inherited material. Texture maps are
// intentionally not flattened here; this adapter preserves material colour
// and vertex normals while the texture bridge is developed separately.
bool BuildMeshFromBRender(const br_model* model,
                          const br_material* inheritedMaterial,
                          Mesh& output);

// Converts a BRender 3x4 affine transform into an OpenGL column-major 4x4
// matrix. The matrix is kept separate so the caller can retain actor hierarchy.
void BRenderMatrix34ToOpenGL(const br_matrix34& source,
                             float destination[16]);

} // namespace reborn
