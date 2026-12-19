#ifndef RASTERIZER_HPP
#define RASTERIZER_HPP

#include "scene_io_2.h"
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




Vec3f normalize(Vec3f v);

Vec3f cross(Vec3f v, Vec3f u);

//I removed int overload because cpp automatically converts ints to floats anyways

inline Vec3f operator*(float f, Vec3f v){
    Vec3f vector;
    vector.x = v.x*f; vector.y = v.y*f; vector.z = v.z*f;
    return vector;
}

inline Vec3f operator*(Vec3f v, float f) {
    return f * v;
}

inline Vec3f operator*(Vec3f v, Vec3f u) {
    Vec3f vector;
    vector.x = v.x * u.x; vector.y = v.y * u.y; vector.z = v.z * u.z;
    return vector;
}


//need to implement operator+/-(vec3f, int/float)?
Vec3f operator+(Vec3f v, Vec3f i);

Vec3f operator-(Vec3f v, Vec3f i);

float dot(Vec3f v, Vec3f u);

float length(Vec3f v);

Matrix4x4 translateThatHoe(float tx, float ty, float tz);

Matrix4x4 scaleThatHoe(float sx, float sy, float sz);

Matrix4x4 rotateThatHoe(float degrees, Vec3f axis);

Matrix4x4 operator*(const Matrix4x4& M1, const Matrix4x4& M2);

Vec4f normalize(const Vec4f& v);

Vec4f multiplyVec4(const Matrix4x4& M1, const Vec4f& v);

Vec4f perspectiveDivide(const Vec4f& v);

void computeBarycentric(float x, float y, const Triangle& triangle, const std::vector<Vec3f>& vertices, float &alpha, float &beta, float &gamma);

float interpolateThatHoe(float f0, float f1, float interpolationParameter);

Vec3f interpolateThatHoe(const Vec3f& v0, const Vec3f& v1, float interpolationParameter);

Matrix4x4 buildOrthographicMatrix(const Camera& camera);

Matrix4x4 buildPerspectiveMatrix(const Camera& camera);

Matrix4x4 buildViewportMatrix(const Camera& camera, float xmin, float ymin);

float interpolateTriangleDepth(float alpha, float beta, float gamma, const Triangle& triangle, const std::vector<Vec3f>& vertices);

Vec3f interpolateTriangleColor(float alpha, float beta, float gamma, const Triangle& triangle, const std::vector<Vec3f>& vertices);

Matrix4x4 buildViewingMatrix(const Camera& camera);

Matrix4x4 buildModelingMatrix(const Scene& scene, const Instance& instance);

bool isBackfacing(const Vec3f& v0, const Vec3f& v1, const Vec3f& v2, const Camera& camera);
#endif