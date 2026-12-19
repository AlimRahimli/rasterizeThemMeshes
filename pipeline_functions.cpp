#include "rasterizer.hpp"
#include "scene_io_2.h"

#include <cmath>
#include <iostream>
#include <vector>

Vec4f perspectiveDivide(const Vec4f& v){
    Vec4f vector4;
    float w = v.vector[3];
    if (std::fabs(w) < 1e-15f) {return vector4;}
    vector4.vector[0] = v.vector[0]/w; vector4.vector[1] = v.vector[1]/w; vector4.vector[2] = v.vector[2]/w; vector4.vector[3] = v.vector[3]/w;
    return vector4;
}

void computeBarycentric(float x, float y, const Triangle& triangle, const std::vector<Vec3f>& vertices, float &alpha, float &beta, float &gamma){
    
    float x1 = vertices[triangle.v0].x;
    float x2 = vertices[triangle.v1].x;
    float x3 = vertices[triangle.v2].x;
    float y1 = vertices[triangle.v0].y;
    float y2 = vertices[triangle.v1].y;
    float y3 = vertices[triangle.v2].y;

    float det = (x1 - x3) * (y2 - y3) - (x2 - x3) * (y1 - y3);
    
    if(std::fabs(det) < 1e-15f){
        alpha = -1; beta = -1; gamma = -1;
        return;
    }

    alpha = ((y2 - y3) * (x - x3) + (x3 - x2) * (y - y3))/det;
    beta = ((y3 - y1) * (x - x3) + (x1 - x3) * (y - y3))/det;
    gamma = 1 - alpha - beta;
}

float interpolateThatHoe(float f0, float f1, float interpolationParameter){
    return (1 - interpolationParameter) * f0 + interpolationParameter * f1;
}

float interpolateTriangleDepth(float alpha, float beta, float gamma, const Triangle& triangle, const std::vector<Vec3f>& vertices){
    return alpha * vertices[triangle.v0].z + beta * vertices[triangle.v1].z + gamma * vertices[triangle.v2].z;
}

Vec3f interpolateTriangleColor(float alpha, float beta, float gamma, const Triangle& triangle, const std::vector<Vec3f>& vertices){
    Vec3f color;
    ///color.x = alpha * vertices[triangle.v0].color[0] + beta * vertices[triangle.v1].color[0] + gamma * vertices[triangle.v2].color[0];
    ///color.y = alpha * vertices[triangle.v0].color[1] + beta * vertices[triangle.v1].color[1] + gamma * vertices[triangle.v2].color[1];
    ///color.z = alpha * vertices[triangle.v0].color[2] + beta * vertices[triangle.v1].color[2] + gamma * vertices[triangle.v2].color[2];
    return color;
}

Vec3f interpolateThatHoe(const Vec3f& v0, const Vec3f& v1, float interpolationParameter){
    Vec3f vector;
    vector.x = (1 - interpolationParameter) * v0.x + interpolationParameter * v1.x;
    vector.y = (1 - interpolationParameter) * v0.y + interpolationParameter * v1.y;
    vector.z = (1 - interpolationParameter) * v0.z + interpolationParameter * v1.z;
    return vector;
}

Matrix4x4 buildOrthographicMatrix(const Camera& camera){
    Matrix4x4 Morth;

    Morth.matrix[0][0] = 2/(camera.r - camera.l);
    Morth.matrix[1][1] = 2/(camera.t - camera.b);
    Morth.matrix[2][2] = -2/(camera.f - camera.n);
    Morth.matrix[3][3] = 1;
    Morth.matrix[0][3] = -(camera.r + camera.l) / (camera.r - camera.l);
    Morth.matrix[1][3] = -(camera.t + camera.b) / (camera.t - camera.b);
    Morth.matrix[2][3] = -(camera.f + camera.n) / (camera.f - camera.n);

   return Morth;
}

Matrix4x4 buildPerspectiveMatrix(const Camera& camera){
    Matrix4x4 Mper;

    Mper.matrix[0][0] = 2 * camera.n/(camera.r - camera.l);
    Mper.matrix[1][1] = 2 * camera.n/(camera.t - camera.b);
    Mper.matrix[2][2] = -(camera.f + camera.n)/(camera.f - camera.n);
    Mper.matrix[0][2] = (camera.r + camera.l) / (camera.r - camera.l);
    Mper.matrix[1][2] = (camera.t + camera.b) / (camera.t - camera.b);
    Mper.matrix[2][3] = -2 * camera.f * camera.n / (camera.f - camera.n);
    Mper.matrix[3][2] = -1;
    
   return Mper;
}

Matrix4x4 buildViewportMatrix(const Camera& camera, float xmin, float ymin){
    Matrix4x4 Mvp;

    ///Just in case
    float nx = static_cast<float>(camera.horRes);
    float ny = static_cast<float>(camera.verRes);
    
    Mvp.matrix[0][0] = nx/2;
    Mvp.matrix[1][1] = ny/2;
    Mvp.matrix[2][2] = 1.0f/2.0f;
    Mvp.matrix[3][3] = 1.0f;
    Mvp.matrix[0][3] = (nx - 1) / 2.0f + xmin;
    Mvp.matrix[1][3] = (ny - 1) / 2.0f + ymin;
    Mvp.matrix[2][3] = 1.0f/2.0f;
    
    return Mvp;
}

Matrix4x4 buildViewingMatrix(const Camera& camera){
    Vec3f g = normalize(camera.gaze);
    Vec3f u = normalize(cross(g, camera.up));
    Vec3f v = normalize(cross(u, g));
    Vec3f w = -1 * g;

    Matrix4x4 cameraMatrix;
    for (int i = 0; i < 4; i++){
        cameraMatrix.matrix[i][i] = 1;
    }

    Matrix4x4 intermediateMatrix;
    for (int i = 0; i < 4; i++){
        intermediateMatrix.matrix[i][i] = 1;
    }

    intermediateMatrix.matrix[0][0] = u.x;
    intermediateMatrix.matrix[0][1] = u.y;
    intermediateMatrix.matrix[0][2] = u.z;

    intermediateMatrix.matrix[1][0] = v.x;
    intermediateMatrix.matrix[1][1] = v.y;
    intermediateMatrix.matrix[1][2] = v.z;

    intermediateMatrix.matrix[2][0] = w.x;
    intermediateMatrix.matrix[2][1] = w.y;
    intermediateMatrix.matrix[2][2] = w.z;
    
    cameraMatrix = translateThatHoe(-1.0f * camera.position.x,-1.0f * camera.position.y,-1.0f * camera.position.z) * cameraMatrix;
    cameraMatrix = intermediateMatrix * cameraMatrix;
    return cameraMatrix;
}

Matrix4x4 buildModelingMatrix(const Scene& scene, const Instance& instance){
    Matrix4x4 modelingMatrix;
    for (int i = 0; i < 4; i++){
        modelingMatrix.matrix[i][i] = 1;
    }

    for (const auto& transformation : instance.transformations){
        if(transformation.type == TransformType::Translation){
            float tx = scene.translations[transformation.id].tx;
            float ty = scene.translations[transformation.id].ty;
            float tz = scene.translations[transformation.id].tz;
            modelingMatrix = translateThatHoe(tx, ty, tz) * modelingMatrix;
        } else if(transformation.type == TransformType::Scaling){
            float sx = scene.scalings[transformation.id].sx;
            float sy = scene.scalings[transformation.id].sy;
            float sz = scene.scalings[transformation.id].sz;
            modelingMatrix = scaleThatHoe(sx, sy, sz) * modelingMatrix;
        }else if(transformation.type == TransformType::Rotation){
            float degrees = scene.rotations[transformation.id].angle;
            Vec3f axis = scene.rotations[transformation.id].axis;
            modelingMatrix = rotateThatHoe(degrees, axis) * modelingMatrix;
        }else{
            continue;
        }
    }
    
    return modelingMatrix;
}
/*vertices in camera space*/
bool isBackfacing(const Vec3f& v0, const Vec3f& v1, const Vec3f& v2, const Camera& camera){
    Vec3f normal = cross((v1-v0), (v2-v0));
    Vec3f v;

    if(camera.isPerspective){
        v.x = (v0.x + v1.x + v2.x)/3.0f;
        v.y = (v0.y + v1.y + v2.y)/3.0f;
        v.z = (v0.z + v1.z + v2.z)/3.0f;
    }else{
        v.x = 0.0f; v.y = 0.0f; v.z = -1.0f;
    }

    if(dot(normal, v) <= 0.0f){
        return false;
    }else{
        return true;
    }
}
