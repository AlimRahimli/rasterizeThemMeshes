#include "scene_io_2.h"
#include "json.hpp"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>

using json = nlohmann::json;

namespace {

Vec3f parseVec3f(const json& arr) {
    Vec3f v;
    v.x = arr.at(0).get<float>();
    v.y = arr.at(1).get<float>();
    v.z = arr.at(2).get<float>();
    return v;
}

Vec3i parseVec3i(const json& arr) {
    Vec3i v;
    v.r = arr.at(0).get<int>();
    v.g = arr.at(1).get<int>();
    v.b = arr.at(2).get<int>();
    return v;
}

std::string extractBasename(const std::string& path) {
    std::size_t pos = path.find_last_of("/\\");
    if (pos == std::string::npos) {
        return path;
    }
    return path.substr(pos + 1);
}

} // anonymous namespace

bool loadSceneFromJson(const std::string& filepath, Scene& scene) {
    scene = Scene{};

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open scene file: " << filepath << "\n";
        return false;
    }

    json root;
    try {
        file >> root;
    } catch (const std::exception& e) {
        std::cerr << "Error parsing JSON: " << e.what() << "\n";
        return false;
    }

    try {
        scene.backgroundColor = parseVec3i(root.at("backgroundColor"));
        scene.cullingEnabled = root.at("culling_enabled").get<bool>();

        // Cameras
        const json& camerasJson = root.at("cameras");
        scene.cameras.reserve(camerasJson.size());
        for (const auto& camNode : camerasJson) {
            Camera cam;
            cam.id = camNode.at("id").get<int>();
            cam.type = camNode.at("type").get<std::string>();
            if (cam.type == "perspective") {
                cam.isPerspective = true;
            } else if (cam.type == "orthographic") {
                cam.isPerspective = false;
            } else {
                std::cerr << "Error: Unknown camera type '" << cam.type << "' in " << filepath << "\n";
                return false;
            }

            cam.position = parseVec3f(camNode.at("position"));
            cam.gaze = parseVec3f(camNode.at("gaze"));
            cam.up = parseVec3f(camNode.at("up"));

            const json& ip = camNode.at("imagePlane");
            cam.l = ip.at("left").get<float>();
            cam.r = ip.at("right").get<float>();
            cam.b = ip.at("bottom").get<float>();
            cam.t = ip.at("top").get<float>();
            cam.n = ip.at("near").get<float>();
            cam.f = ip.at("far").get<float>();
            cam.horRes = ip.at("horRes").get<int>();
            cam.verRes = ip.at("verRes").get<int>();

            cam.outputName = camNode.at("outputName").get<std::string>();
            scene.cameras.push_back(cam);
        }

        // Vertices
        const json& verticesJson = root.at("vertices");
        scene.vertices.reserve(verticesJson.size());
        for (const auto& vNode : verticesJson) {
            Vertex v;
            v.id = vNode.at("id").get<int>();
            v.position = parseVec3f(vNode.at("position"));
            v.color = parseVec3f(vNode.at("color"));
            scene.vertices.push_back(v);
        }

        // Translations
        const json& translationsJson = root.at("translations");
        scene.translations.reserve(translationsJson.size());
        for (const auto& trNode : translationsJson) {
            Translation tr;
            tr.id = trNode.at("id").get<int>();
            const json& val = trNode.at("value");
            tr.tx = val.at(0).get<float>();
            tr.ty = val.at(1).get<float>();
            tr.tz = val.at(2).get<float>();
            scene.translations.push_back(tr);
        }

        // Scalings
        const json& scalingsJson = root.at("scalings");
        scene.scalings.reserve(scalingsJson.size());
        for (const auto& scNode : scalingsJson) {
            Scaling sc;
            sc.id = scNode.at("id").get<int>();
            const json& val = scNode.at("value");
            sc.sx = val.at(0).get<float>();
            sc.sy = val.at(1).get<float>();
            sc.sz = val.at(2).get<float>();
            scene.scalings.push_back(sc);
        }

        // Rotations
        const json& rotationsJson = root.at("rotations");
        scene.rotations.reserve(rotationsJson.size());
        for (const auto& rotNode : rotationsJson) {
            Rotation rot;
            rot.id = rotNode.at("id").get<int>();
            rot.angle = rotNode.at("angle").get<float>();
            rot.axis = parseVec3f(rotNode.at("axis"));
            scene.rotations.push_back(rot);
        }

        // Meshes
        const std::size_t vertexCount = scene.vertices.size();
        const json& meshesJson = root.at("meshes");
        scene.meshes.reserve(meshesJson.size());
        for (const auto& meshNode : meshesJson) {
            Mesh mesh;
            mesh.id = meshNode.at("id").get<int>();
            const json& trisJson = meshNode.at("triangles");
            mesh.triangles.reserve(trisJson.size());
            for (const auto& triNode : trisJson) {
                Triangle tri;
                tri.v0 = triNode.at(0).get<int>() - 1;
                tri.v1 = triNode.at(1).get<int>() - 1;
                tri.v2 = triNode.at(2).get<int>() - 1;
                if (tri.v0 < 0 || static_cast<std::size_t>(tri.v0) >= vertexCount ||
                    tri.v1 < 0 || static_cast<std::size_t>(tri.v1) >= vertexCount ||
                    tri.v2 < 0 || static_cast<std::size_t>(tri.v2) >= vertexCount) {
                    std::cerr << "Error: Triangle vertex index out of bounds in mesh " << mesh.id << "\n";
                    return false;
                }
                mesh.triangles.push_back(tri);
            }
            scene.meshes.push_back(std::move(mesh));
        }

        // Instances
        const std::size_t meshCount = scene.meshes.size();
        const std::size_t translationCount = scene.translations.size();
        const std::size_t scalingCount = scene.scalings.size();
        const std::size_t rotationCount = scene.rotations.size();

        const json& instancesJson = root.at("instances");
        scene.instances.reserve(instancesJson.size());
        for (const auto& instNode : instancesJson) {
            Instance inst;
            inst.id = instNode.at("id").get<int>();
            inst.meshId = instNode.at("meshId").get<int>() - 1;
            if (inst.meshId < 0 || static_cast<std::size_t>(inst.meshId) >= meshCount) {
                std::cerr << "Error: Instance " << inst.id << " meshId out of bounds.\n";
                return false;
            }

            const std::string modeStr = instNode.at("type").get<std::string>();
            if (modeStr == "solid") {
                inst.type = RenderMode::Solid;
            } else if (modeStr == "wireframe") {
                inst.type = RenderMode::Wireframe;
            } else {
                std::cerr << "Error: Unknown instance type '" << modeStr << "' in instance " << inst.id << "\n";
                return false;
            }

            const json& trListJson = instNode.at("transformations");
            inst.transformations.reserve(trListJson.size());
            for (const auto& trNode : trListJson) {
                InstanceTransform tr;
                const std::string trType = trNode.at("type").get<std::string>();
                tr.id = trNode.at("id").get<int>() - 1;

                if (trType == "translation") {
                    tr.type = TransformType::Translation;
                    if (tr.id < 0 || static_cast<std::size_t>(tr.id) >= translationCount) {
                        std::cerr << "Error: Translation id out of bounds in instance " << inst.id << "\n";
                        return false;
                    }
                } else if (trType == "scaling") {
                    tr.type = TransformType::Scaling;
                    if (tr.id < 0 || static_cast<std::size_t>(tr.id) >= scalingCount) {
                        std::cerr << "Error: Scaling id out of bounds in instance " << inst.id << "\n";
                        return false;
                    }
                } else if (trType == "rotation") {
                    tr.type = TransformType::Rotation;
                    if (tr.id < 0 || static_cast<std::size_t>(tr.id) >= rotationCount) {
                        std::cerr << "Error: Rotation id out of bounds in instance " << inst.id << "\n";
                        return false;
                    }
                } else {
                    std::cerr << "Error: Unknown transformation type '" << trType << "' in instance " << inst.id << "\n";
                    return false;
                }

                inst.transformations.push_back(tr);
            }

            scene.instances.push_back(std::move(inst));
        }
    } catch (const std::exception& e) {
        std::cerr << "Error reading scene fields from " << filepath << ": " << e.what() << "\n";
        return false;
    }

    return true;
}

bool writePPM(const std::string& filename, int width, int height, const std::vector<Vec3i>& pixels) {
    if (width <= 0 || height <= 0) {
        std::cerr << "Error: Invalid PPM dimensions: " << width << "x" << height << "\n";
        return false;
    }
    const std::size_t expectedSize = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    if (pixels.size() != expectedSize) {
        std::cerr << "Error: Pixel buffer size does not match width * height.\n";
        return false;
    }

    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cerr << "Error: Could not open output PPM file: " << filename << "\n";
        return false;
    }

    // 4-line ASCII PPM (P3) header required by HW2
    out << "P3\n";
    out << "# " << extractBasename(filename) << "\n";
    out << width << " " << height << "\n";
    out << "255\n";

    // (0, 0) is bottom-left: write rows from top (height - 1) down to bottom (0)
    for (int y = height - 1; y >= 0; --y) {
        for (int x = 0; x < width; ++x) {
            const Vec3i& p = pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(width) + static_cast<std::size_t>(x)];
            const int r = std::clamp(p.r, 0, 255);
            const int g = std::clamp(p.g, 0, 255);
            const int b = std::clamp(p.b, 0, 255);
            out << r << ' ' << g << ' ' << b << (x + 1 == width ? '\n' : ' ');
        }
    }

    if (!out.good()) {
        std::cerr << "Error: Failed while writing PPM file: " << filename << "\n";
        return false;
    }

    return true;
}
