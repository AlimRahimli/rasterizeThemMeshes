
///#include "scene_io.h"
#include "raytracer.hpp"
#include "scene_io_2.h"

#include <cmath>
#include <iostream>
#include <vector>

void preprocessScene(Scene& scene){
    for (Cylinder& cylinder : scene.cylinders){
        cylinder.axis = normalize(cylinder.axis);
    }
    for(Plane& plane : scene.planes){
        plane.normal = normalize(plane.normal);
    }

    for(Triangle& triangle : scene.triangles){
        Vec3f v0 = scene.vertices[triangle.v0];
        Vec3f v1 = scene.vertices[triangle.v1];
        Vec3f v2 = scene.vertices[triangle.v2];
        triangle.normal = normalize(cross((v1-v0), (v2-v0)));
    }

    for(Mesh& mesh : scene.meshes){
        for(Triangle& triangle : mesh.faces){
            Vec3f v0 = scene.vertices[triangle.v0];
            Vec3f v1 = scene.vertices[triangle.v1];
            Vec3f v2 = scene.vertices[triangle.v2];
            triangle.normal = normalize(cross((v1-v0), (v2-v0)));
        }
    }
}

bool intersectPlane(const Ray& ray, const Plane& plane, const std::vector<Vec3f>& vertices, HitRecord& hitRecord){
    Vec3f center = vertices[plane.centerVertexId];
    float dirSimilarity = dot(ray.direction, plane.normal);
    if(std::fabs(dirSimilarity) < 1e-15f){
        return false;
    }

    float t = (dot((center - ray.origin), plane.normal))/dirSimilarity;
    if((t > 0) && (t < hitRecord.time)){
        hitRecord.time = t;
        hitRecord.materialID = plane.materialId;
        hitRecord.normal = plane.normal;
        hitRecord.point = ray.origin + ray.direction * hitRecord.time;
        return true;
    }
    return false;
}

bool intersectSphere(const Ray& ray, const Sphere& sphere, const std::vector<Vec3f>& vertices, HitRecord& hitRecord){
    Vec3f center = vertices[sphere.centerVertexId];
    Vec3f D = ray.direction;
    Vec3f O = ray.origin;
    Vec3f OminC = O - center;
    float r = sphere.radius;

    float A1 = dot(D, D);
    float A2 = 2.0f * dot(D, OminC);
    float A3 = dot(OminC, OminC) - r*r;
    float t = 0.0f;

    float discriminant = A2*A2 - 4.0f*A1*A3;
    if(discriminant < 0){
        //imaginary intersection? :/
        return false;   
    }

    t = (-A2 - std::sqrt(discriminant))/(2.0f*A1);
    if((t > 0) && (t < hitRecord.time)){
        Vec3f Pt = O + D*t;

        hitRecord.time = t;
        hitRecord.normal =  (Pt - center)*(1.0f / r);
        hitRecord.materialID = sphere.materialId;
        hitRecord.point = Pt;
        return true;
    }
    return false;
}


/*
   | a, d, g |
   | b, e, h |
   | c, f, i |
*/

float findDet(float a, float b, float c, float d, float e, float f, float g, float h, float i){
                return a*(e*i-h*f)+b*(g*f-d*i)+c*(d*h-e*g);
}

bool intersectTriangle(const Ray& ray, const Triangle& triangle, const std::vector<Vec3f>& vertices, const bool& isShadowRay, HitRecord& hitRecord){
    Vec3f D = ray.direction;
    Vec3f O = ray.origin;
    Vec3f n = triangle.normal;

    Vec3f a = vertices[triangle.v0];
    Vec3f b = vertices[triangle.v1];
    Vec3f c = vertices[triangle.v2];
    
    float gamma;
    float beta;
    float detA;
    float t;

    if(!isShadowRay){
        if(dot(D, n) > 0){
            return false;
        }
    }

    detA = findDet(a.x-b.x, a.y-b.y, a.z-b.z, a.x-c.x, a.y-c.y, a.z-c.z, D.x, D.y, D.z);
    if(std::fabs(detA) < 1e-15f){
        return false;
    }

    beta = findDet(a.x-O.x, a.y-O.y, a.z-O.z, a.x-c.x, a.y-c.y, a.z-c.z, D.x, D.y, D.z) / detA;
    if(beta < -1e-15f){
        return false;
    }

    gamma = findDet(a.x-b.x, a.y-b.y, a.z-b.z, a.x-O.x, a.y-O.y, a.z-O.z, D.x, D.y, D.z) / detA;
    if(gamma < -1e-15f){
        return false;
    }

    if(gamma+beta > 1.0f + 1e-15f){
        return false;
    }

    t = findDet(a.x-b.x, a.y-b.y, a.z-b.z, a.x-c.x, a.y-c.y, a.z-c.z, a.x-O.x, a.y-O.y, a.z-O.z) / detA;

    if((t > 0.0f) && (t < hitRecord.time)){
        Vec3f Pt = O + D*t;

        hitRecord.time = t;
        hitRecord.normal =  triangle.normal;
        hitRecord.materialID = triangle.materialId;
        hitRecord.point = Pt;
        return true;
    }
    return false;
}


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
    return 0.0f; ///alpha * vertices[triangle.v0].z + beta * vertices[triangle.v1].z + gamma * vertices[triangle.v2].z;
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
    /*
    * uncomment when new scene_io is ready
    Morth.matrix[0][0] = 2/(camera.r - camera.l);
    Morth.matrix[1][1] = 2/(camera.t - camera.b);
    Morth.matrix[2][2] = -2/(camera.f - camera.n);
    Morth.matrix[3][3] = 1;
    Morth.matrix[0][3] = -(camera.r + camera.l) / (camera.r - camera.l);
    Morth.matrix[1][3] = -(camera.t + camera.b) / (camera.t - camera.b);
    Morth.matrix[2][3] = -(camera.f + camera.n) / (camera.f - camera.n);
    */
   return Morth;
}

Matrix4x4 buildPerspectiveMatrix(const Camera& camera){
    Matrix4x4 Mper;
    /*
    * uncomment when new scene_io is ready
    Mper.matrix[0][0] = 2 * camera.n/(camera.r - camera.l);
    Mper.matrix[1][1] = 2 * camera.n/(camera.t - camera.b);
    Mper.matrix[2][2] = -(camera.f + camera.n)/(camera.f - camera.n);
    Mper.matrix[0][2] = (camera.r + camera.l) / (camera.r - camera.l);
    Mper.matrix[1][2] = (camera.t + camera.b) / (camera.t - camera.b);
    Mper.matrix[2][3] = -2 * camera.f * camera.n / (camera.f - camera.n);
    Mper.matrix[3][2] = -1;
    */
   return Mper;
}

Matrix4x4 buildViewportMatrix(const Camera& camera, float xmin, float ymin){
    Matrix4x4 Mvp;
    /*
    * uncomment when new scene_io is ready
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
    */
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

bool intersectCylinder(const Ray& ray, const Cylinder& cylinder, const std::vector<Vec3f>& vertices, HitRecord& hitRecord){
    Vec3f O = ray.origin;
    Vec3f D = ray.direction;

    Vec3f axis = cylinder.axis;
    Vec3f center = vertices[cylinder.centerVertexId];
    Vec3f delta = O - center;
    float radius = cylinder.radius; 
    float height = cylinder.height;

    float bestT = hitRecord.time;
    Vec3f bestNormal = hitRecord.normal;
    bool hit = false;

    Vec3f DPerp = D - (dot(D, axis))*axis;
    Vec3f deltaperp = delta - (dot(delta, axis))*axis;

    float A1 = dot(DPerp, DPerp);
    float A2 = 2.0f* dot(DPerp, deltaperp);
    float A3 = dot(deltaperp, deltaperp) - radius*radius;
    float halfHeight = height/2;
    float tTop;
    float tBot;
    Vec3f Pt;
    float y;

    float discriminant = A2*A2 - 4.0f*A1*A3;
    if(A1 > 1e-15f && discriminant >= 0.0f){
        float t1 = (-A2 - std::sqrt(discriminant))/(2.0f*A1);
        float t2 = (-A2 + std::sqrt(discriminant))/(2.0f*A1);

        if(t1 > 0){
            Pt = O + t1 * D;
            y = dot((Pt-center), axis);
            if((-halfHeight <= y) && (y <= halfHeight)){
                if(t1 < bestT){
                    bestT = t1;
                    bestNormal = ((Pt - center) - axis * y) * (1.0f / radius);
                    hit = true;
                }

            }
    }
        if(t2 > 0){
            Pt = O + t2 * D;
            y = dot((Pt-center), axis);
            if((-halfHeight <= y) && (y <= halfHeight)){
                if(t2 < bestT){
                    bestT = t2;
                    bestNormal = ((Pt - center) - axis * y) * (1.0f / radius);
                    hit = true;
                }
            }
        }
    }
    

    Vec3f centerTop = center + halfHeight * axis;
    Vec3f centerBot = center - halfHeight * axis;
    
    float dirSimilarity = dot(D, axis);
    if(std::fabs(dirSimilarity) < 1e-15f){
        tTop = 0;
        tBot = 0;
    }else{
        tTop = (dot((centerTop - O), axis))/dirSimilarity;
        tBot = (dot((centerBot - O), axis))/dirSimilarity;
        Pt = O + tTop * D;
        if((tTop > 0.0f) && (dot(Pt - centerTop, Pt - centerTop) <= radius * radius) && (tTop < bestT)){
            bestT = tTop;
            bestNormal = axis;
            hit = true;
        }
        Pt = O + tBot * D;
        if((tBot > 0.0f) && (dot(Pt - centerBot, Pt - centerBot) <= radius * radius) && (tBot < bestT)){
            bestT = tBot;
            bestNormal = -1 * axis;
            hit = true;
        }
    }

    if(hit){
        hitRecord.time = bestT;
        hitRecord.normal = bestNormal;
        hitRecord.point = O + D * bestT;
        hitRecord.materialID = cylinder.materialId;
        return true;
    }else{
        return false;
    }
}



bool intersectScene(const Scene& scene, const Ray& ray, HitRecord& hitRecord, bool isShadowRay){
    bool hit = false;
    if(!isShadowRay){
        hitRecord.time = 1e30f;
    }

    for (const Cylinder& cylinder : scene.cylinders){
        if(intersectCylinder(ray, cylinder, scene.vertices, hitRecord)){
            if(isShadowRay){
                return true;
            }
            hit = true;
        };
    }

    for(const Plane& plane : scene.planes){
        if(intersectPlane(ray, plane, scene.vertices, hitRecord)){
            if(isShadowRay){
                return true;
            }
            hit = true;
        };
    }

    for(const Triangle& triangle : scene.triangles){
        if(intersectTriangle(ray, triangle, scene.vertices, isShadowRay, hitRecord)){
            if(isShadowRay){
                return true;
            }
            hit = true;
        };
    }

    for(const Mesh& mesh : scene.meshes){
        for(const Triangle& triangle : mesh.faces){
            if(intersectTriangle(ray, triangle, scene.vertices, isShadowRay, hitRecord)){
                if(isShadowRay){
                    return true;
                }
                hit = true;
            };
        }
    }

    for(const Sphere& Sphere : scene.spheres){
        if(intersectSphere(ray, Sphere, scene.vertices, hitRecord)){
            if(isShadowRay){
                return true;
            }
            hit = true;
        };
    }

    return hit;
}