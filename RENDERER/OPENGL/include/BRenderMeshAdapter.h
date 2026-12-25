#pragma once

#include "RebornRenderer.h"
#include <vector>

extern "C" {
#include "BRENDER.H"
}

namespace reborn {

// One drawable model instance from a BRender actor tree. The transform maps
// model-space vertices into the supplied sceneRoot's coordinate space.
struct BRenderSceneMesh {
    const br_actor* actor = nullptr;
    const br_model* model = nullptr;
    Mesh mesh;
    std::array<float, 16> modelMatrix{};
};

// Extracts model instances while resolving BRender's nearest-ancestor model
// and material inheritance. BRender must already be initialised.
bool CollectBRenderScene(const br_actor* sceneRoot,
                         std::vector<BRenderSceneMesh>& output);

// Builds an OpenGL view-projection matrix from a BRender camera actor.
bool BRenderCameraViewProjection(const br_actor* sceneRoot,
                                 const br_actor* cameraActor,
                                 const br_camera* camera,
                                 float aspectOverride,
                                 std::array<float, 16>& output);

// Converts one BRender model into the renderer's triangle-list format.
// Face materials override the actor's inherited material.
bool BuildMeshFromBRender(const br_model* model,
                          const br_material* inheritedMaterial,
                          Mesh& output);

// Converts a BRender 3x4 affine transform into an OpenGL column-major 4x4.
void BRenderMatrix34ToOpenGL(const br_matrix34& source,
                             float destination[16]);

} // namespace reborn
