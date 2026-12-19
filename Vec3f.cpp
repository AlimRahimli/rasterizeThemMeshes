#include "raytracer.hpp"
#include <iostream>
#include <cmath>
#include <array>

Ray::Ray(Vec3f o, Vec3f d) : origin(o), direction(d) {}

Vec3f normalize(Vec3f v){
    Vec3f vector;
    float howBig = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    
    if(howBig < 1e-15f){vector.x = 0; vector.y = 0; vector.z = 0; return vector;}
    vector.x = v.x/howBig; vector.y = v.y/howBig; vector.z = v.z/howBig;
    return vector;
    
}

Vec4f normalize(const Vec4f& v){
    Vec4f vector4;
    float howBig = std::sqrt(v.vector[0] * v.vector[0] + v.vector[1] * v.vector[1] + v.vector[2] * v.vector[2] + v.vector[3] * v.vector[3]);
    
    if(howBig < 1e-15f){vector4.vector[0] = 0; vector4.vector[1] = 0; vector4.vector[2] = 0; vector4.vector[3] = 0; return vector4;}
    vector4.vector[0] = v.vector[0]/howBig; vector4.vector[1] = v.vector[1]/howBig; vector4.vector[2] = v.vector[2]/howBig; vector4.vector[3] = v.vector[3]/howBig;
    return vector4;
    
}

Matrix4x4 translateThatHoe(float tx, float ty, float tz){
    Matrix4x4 translationHoe;
    for (int i = 0; i < 4; i++){
        translationHoe.matrix[i][i] = 1;
    }
    
    translationHoe.matrix[0][3] = tx;
    translationHoe.matrix[1][3] = ty;
    translationHoe.matrix[2][3] = tz;

    return translationHoe;
}

Matrix4x4 scaleThatHoe(float sx, float sy, float sz){
    Matrix4x4 sclaingHoe;
    for (int i = 0; i < 4; i++){
        sclaingHoe.matrix[i][i] = 1;
    }
    
    sclaingHoe.matrix[0][0] = sx;
    sclaingHoe.matrix[1][1] = sy;
    sclaingHoe.matrix[2][2] = sz;

    return sclaingHoe;
}


Matrix4x4 rotateThatHoe(float degrees, Vec3f axis){
    Matrix4x4 rotationHoe;
    rotationHoe.matrix[3][3] = 1.0;

    Vec3f k = normalize(axis);
    float radians = degrees * 3.141592 / 180;
    float sin = std::sin(radians);
    float cos = std::cos(radians);
    float t = 1 - cos;

    rotationHoe.matrix[0][0] = t * k.x * k.x + cos;
    rotationHoe.matrix[0][1] = t * k.x * k.y - sin * k.z;
    rotationHoe.matrix[0][2] = t * k.x * k.z + sin * k.y;

    rotationHoe.matrix[1][0] = t * k.x * k.y + sin * k.z;
    rotationHoe.matrix[1][1] = t * k.y * k.y + cos;
    rotationHoe.matrix[1][2] = t * k.y * k.z - sin * k.x;
    
    rotationHoe.matrix[2][0] = t * k.x * k.z - sin * k.y;
    rotationHoe.matrix[2][1] = t * k.y * k.z + sin * k.x;
    rotationHoe.matrix[2][2] = t * k.z * k.z + cos;

    return rotationHoe;
}

Matrix4x4 operator*(const Matrix4x4& M1, const Matrix4x4& M2){
    Matrix4x4 result;

    for (int i = 0; i < 4; i++){
        for (int j = 0; j < 4; j++){
            for (int k = 0; k < 4; k++)
            {
                result.matrix[i][j] += M1.matrix[i][k] * M2.matrix[k][j];
            }    
        }
    }
    return result;
}

Vec4f multiplyVec4(const Matrix4x4& M1, const Vec4f& v){
    Vec4f result;

    for (int i = 0; i < 4; i++){
        for (int k = 0; k < 4; k++)
        {
            result.vector[i] += M1.matrix[i][k] * v.vector[k];
        }
    
    }
    return result;
}


Vec3f cross(Vec3f v, Vec3f u){
    Vec3f vector;
    vector.x = v.y * u.z - v.z * u.y; vector.y = v.z * u.x - v.x * u.z; vector.z = v.x * u.y - v.y * u.x;
    return vector;
}

float length(Vec3f v){
    float howBig = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
    return howBig;
}

Vec3f operator+(Vec3f v, Vec3f i){
    Vec3f vector;
    vector.x = v.x + i.x; vector.y = v.y + i.y; vector.z = v.z + i.z;
    return vector;
}

Vec3f operator-(Vec3f v, Vec3f i){
    Vec3f vector;
    vector.x = v.x - i.x; vector.y = v.y - i.y; vector.z = v.z - i.z;
    return vector;
}

float dot(Vec3f v, Vec3f u){
    return (v.x * u.x) + (v.y * u.y) + (v.z * u.z);
}

Vec3f componentWiseMult(Vec3f v, Vec3f u){
    Vec3f vector;
    vector.x = v.x * u.x; vector.y = v.y * u.y; vector.z = v.z * u.z;
    return vector;
}

Vec3f Vec3iToVec3f(Vec3i v){
    Vec3f vector;
    vector.x = v.r; vector.y = v.g; vector.z = v.b;
    return vector;
}