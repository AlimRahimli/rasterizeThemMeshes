#ifndef RASTERIZER_HPP
#define RASTERIZER_HPP

#include "raytracer.hpp"
#include <string>
#include <vector>

using namespace std;

struct RasterVertex {
    Vec4f pos;
    Vec3f color;
};

class Framebuffer {
public:
    Framebuffer(int width, int height, const Vec3i& backgroundColor);

    void clear(const Vec3i& backgroundColor);
    void setPixel(int x, int y, float z, const Vec3f& color);
    bool writePPM(const string& filename) const;

    int getWidth() const { return width; }
    int getHeight() const { return height; }

private:
    int width;
    int height;
    vector<Vec3i> colorBuffer;
    vector<float> depthBuffer;
};

void clipAndDrawEdge(Framebuffer& fb, RasterVertex v0, RasterVertex v1, const Matrix4x4& viewport);
void rasterizeTriangle(Framebuffer& fb, const RasterVertex& v0, const RasterVertex& v1, const RasterVertex& v2);

#endif