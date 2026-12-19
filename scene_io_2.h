#ifndef SCENE_IO_2_H
#define SCENE_IO_2_H

#include <array>
#include <string>
#include <vector>

// Pure data containers only (no math operators).

struct Vec3f {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

struct Vec4f {
    std::array<float, 4> vector{};
};

struct Matrix4x4 {
    std::array<std::array<float, 4>, 4> matrix{};
};

struct Vec3i {
    int r = 0, g = 0, b = 0;
};

struct Vertex {
    int id = 0;      // 1-based id from JSON
    Vec3f position;
    Vec3f color;     // RGB in [0, 255] (x=R, y=G, z=B)
};

struct Camera {
    int id = 0;
    std::string type;          // "perspective" or "orthographic"
    bool isPerspective = true;
    Vec3f position;
    Vec3f gaze;
    Vec3f up;
    float l = 0.0f, r = 0.0f, b = 0.0f, t = 0.0f;
    float n = 0.0f, f = 0.0f;
    int horRes = 0, verRes = 0;
    std::string outputName;
};

struct Translation {
    int id = 0;
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
};

struct Scaling {
    int id = 0;
    float sx = 1.0f, sy = 1.0f, sz = 1.0f;
};

struct Rotation {
    int id = 0;
    float angle = 0.0f; // degrees
    Vec3f axis;
};

struct Triangle {
    int v0 = 0, v1 = 0, v2 = 0; // 0-based indices into Scene::vertices
};

struct Mesh {
    int id = 0;
    std::vector<Triangle> triangles;
};

enum class TransformType {
    Translation,
    Scaling,
    Rotation
};

struct InstanceTransform {
    TransformType type = TransformType::Translation;
    int id = 0; // 0-based index into Scene::translations / scalings / rotations
};

enum class RenderMode {
    Wireframe,
    Solid
};

struct Instance {
    int id = 0;
    int meshId = 0; // 0-based index into Scene::meshes
    RenderMode type = RenderMode::Solid;
    std::vector<InstanceTransform> transformations;
};

struct Scene {
    Vec3i backgroundColor;
    bool cullingEnabled = false;

    std::vector<Camera> cameras;
    std::vector<Vertex> vertices;
    std::vector<Translation> translations;
    std::vector<Scaling> scalings;
    std::vector<Rotation> rotations;
    std::vector<Mesh> meshes;
    std::vector<Instance> instances;
};

// Parses an HW2 JSON scene file into the Scene struct.
bool loadSceneFromJson(const std::string& filepath, Scene& scene);

// Writes a pixel buffer (where (0, 0) is bottom-left) of RGB integers to an ASCII PPM (P3) file.
bool writePPM(const std::string& filename, int width, int height, const std::vector<Vec3i>& pixels);

#endif // SCENE_IO_2_H
