#ifndef RAYTRACER_HPP
#define RAYTRACER_HPP

#include "scene_io_2.h"

struct Ray
{
    Vec3f origin;
    Vec3f direction;

    public: Ray(Vec3f, Vec3f);
};

struct HitRecord
{

    float time = 1e30f; //hit distance/time
    Vec3f point; //intersection coordinate
    Vec3f normal; //surface unit normal at intersection point
    int materialID = -1;

};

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


//I overloaded operator*() as well
//so this function is unnecessary now, I am delegating the decision to remove it to you
Vec3f componentWiseMult(Vec3f v, Vec3f u);

Vec3f Vec3iToVec3f(Vec3i v); //Cast Vec3i into Vec3f

bool intersectScene(const Scene& scene, const Ray& ray, HitRecord& hit, bool isShadowRay);

bool intersectCylinder(const Ray& ray, const Cylinder& cylinder, const std::vector<Vec3f>& vertices, HitRecord& hitRecord);

void preprocessScene(Scene& scene);

bool intersectPlane(const Ray& ray, const Plane& plane, const std::vector<Vec3f>& vertices, HitRecord& hitRecord);

bool intersectSphere(const Ray& ray, const Sphere& sphere, const std::vector<Vec3f>& vertices, HitRecord& hitRecord);

float findDet(float a, float b, float c, float d, float e, float f, float g, float h, float i);

bool intersectTriangle(const Ray& ray, const Triangle& triangle, const std::vector<Vec3f>& vertices, const bool& isShadowRay, HitRecord& hitRecord);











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