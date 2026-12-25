#include "BRenderMeshAdapter.h"

#include <cstdint>
#include <cmath>
#include <utility>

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
    return {
        static_cast<float>(BR_RED(material->colour)) / 255.0f,
        static_cast<float>(BR_GRN(material->colour)) / 255.0f,
        static_cast<float>(BR_BLU(material->colour)) / 255.0f,
        static_cast<float>(material->opacity) / 255.0f
    };
}

Vec3 VertexNormal(const br_vertex& vertex) {
    return Normalize({
        Fraction(vertex.n.v[0]),
        Fraction(vertex.n.v[1]),
        Fraction(vertex.n.v[2])
    });
}

bool CollectActor(const br_actor* actor,
                  const br_actor* sceneRoot,
                  const br_model* inheritedModel,
                  const br_material* inheritedMaterial,
                  std::vector<BRenderSceneMesh>& output,
                  unsigned int depth) {
    // A malformed actor tree must not recurse forever.
    if (!actor || depth > 1024) return depth <= 1024;

    const br_model* model = actor->model ? actor->model : inheritedModel;
    const br_material* material = actor->material ? actor->material : inheritedMaterial;

    if (actor->type == BR_ACTOR_MODEL && model &&
        actor->render_style != BR_RSTYLE_NONE) {
        BRenderSceneMesh instance;
        instance.actor = actor;
        instance.model = model;

        br_matrix34 actorToRoot;
        BrMatrix34Identity(&actorToRoot);
        // The actor is already known to be in this tree. The legacy API's
        // return value is a status byte, so do not treat it as a C++ bool.
        BrActorToActorMatrix34(&actorToRoot,
                               const_cast<br_actor*>(actor),
                               const_cast<br_actor*>(sceneRoot));
        if (!BuildMeshFromBRender(model, material, instance.mesh))
            return false;
        BRenderMatrix34ToOpenGL(actorToRoot, instance.modelMatrix.data());
        output.push_back(std::move(instance));
    }

    for (const br_actor* child = actor->children; child; child = child->next) {
        if (!CollectActor(child, sceneRoot, model, material, output, depth + 1))
            return false;
    }
    return true;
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

    // BRender's 4x3 affine rows are transposed into OpenGL's column-major
    // storage. The fourth BRender row is translation.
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


bool BRenderCameraViewProjection(const br_actor* sceneRoot,
                                 const br_actor* cameraActor,
                                 const br_camera* camera,
                                 float aspectOverride,
                                 std::array<float, 16>& output) {
    if (!sceneRoot || !cameraActor || !camera ||
        camera->hither_z <= 0 || camera->yon_z <= camera->hither_z)
        return false;

    br_matrix34 cameraToWorld;
    br_matrix34 worldToCamera;
    BrMatrix34Identity(&cameraToWorld);
    BrActorToActorMatrix34(&cameraToWorld,
                           const_cast<br_actor*>(cameraActor),
                           const_cast<br_actor*>(sceneRoot));
    BrMatrix34Inverse(&worldToCamera, &cameraToWorld);

    float view[16];
    BRenderMatrix34ToOpenGL(worldToCamera, view);

    const float nearPlane = Scalar(camera->hither_z);
    const float farPlane = Scalar(camera->yon_z);
    const float aspect = aspectOverride > 0.0f
        ? aspectOverride
        : Scalar(camera->aspect);
    if (nearPlane <= 0.0f || farPlane <= nearPlane || aspect <= 0.0f)
        return false;

    float projection[16] = {};
    if (camera->type == BR_CAMERA_PERSPECTIVE_FOV) {
        const float fov = Scalar(BrAngleToRadian(camera->field_of_view));
        if (fov <= 0.0f || fov >= 3.14159265f) return false;
        const float focal = 1.0f / std::tan(fov * 0.5f);
        projection[0] = focal / aspect;
        projection[5] = focal;
        projection[10] = (farPlane + nearPlane) / (farPlane - nearPlane);
        projection[11] = 1.0f;
        projection[14] = -(2.0f * farPlane * nearPlane) /
                         (farPlane - nearPlane);
    } else if (camera->type == BR_CAMERA_PERSPECTIVE_WHD) {
        const float width = Scalar(camera->width);
        const float height = Scalar(camera->height);
        const float distance = Scalar(camera->distance);
        if (width <= 0.0f || height <= 0.0f || distance <= 0.0f)
            return false;
        projection[0] = (2.0f * distance) / width;
        projection[5] = (2.0f * distance) / height;
        projection[10] = (farPlane + nearPlane) / (farPlane - nearPlane);
        projection[11] = 1.0f;
        projection[14] = -(2.0f * farPlane * nearPlane) /
                         (farPlane - nearPlane);
    } else if (camera->type == BR_CAMERA_PARALLEL) {
        const float width = Scalar(camera->width);
        const float height = Scalar(camera->height);
        if (width <= 0.0f || height <= 0.0f) return false;
        projection[0] = 2.0f / width;
        projection[5] = 2.0f / height;
        projection[10] = 2.0f / (farPlane - nearPlane);
        projection[14] = -(farPlane + nearPlane) /
                         (farPlane - nearPlane);
        projection[15] = 1.0f;
    } else {
        return false;
    }

    // Column-major multiplication: projection * view.
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float value = 0.0f;
            for (int k = 0; k < 4; ++k)
                value += projection[k * 4 + row] * view[column * 4 + k];
            output[column * 4 + row] = value;
        }
    }
    return true;
}

bool CollectBRenderScene(const br_actor* sceneRoot,
                         std::vector<BRenderSceneMesh>& output) {
    output.clear();
    if (!sceneRoot) return false;
    return CollectActor(sceneRoot, sceneRoot, nullptr, nullptr, output, 0);
}

} // namespace reborn
