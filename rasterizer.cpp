#include "rasterizer.hpp"
#include "scene_io_2.h"

#include <iostream>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>

using namespace std;

bool Framebuffer::writePPM(const string& filename) const{return ::writePPM(filename, width, height, colorBuffer);}

int clampAndTruncate(float channel)
{
    if(channel < 0.0f) return 0;
    if(channel > 255.0f) return 255;
    return static_cast<int>(channel); // truncates the decimal
}

int clampAndTruncate(int channel)
{
    if(channel < 0) return 0;
    if(channel > 255) return 255;
    return channel;
}

bool clipTest(float p, float q, float& tE, float& tL)
{
    if(p == 0.0f) return q >= 0.0f; // parallel to the plane

    float t = q / p;
    if(p < 0.0f) // potentially entering
    {
        if(t > tL) return false;
        if(t > tE) tE = t;
    }
    else
    {
        if(t < tE) return false;
        if(t < tL) tL = t;
    }

    return true;
}

RasterVertex lerpVertex(const RasterVertex& a, const RasterVertex& b, float t)
{
    RasterVertex out;
    out.pos.vector[0] = a.pos.vector[0] + t * (b.pos.vector[0] - a.pos.vector[0]);
    out.pos.vector[1] = a.pos.vector[1] + t * (b.pos.vector[1] - a.pos.vector[1]);
    out.pos.vector[2] = a.pos.vector[2] + t * (b.pos.vector[2] - a.pos.vector[2]);
    out.pos.vector[3] = 1.0f;
    out.color = (1.0f - t) * a.color + t * b.color;
    return out;
}

float edgeFunc(float xa, float ya, float xb, float yb, float x, float y)
{
    return (xa - xb) * y + (yb - ya) * x - xa * yb + xb * ya;
}

Framebuffer::Framebuffer(int width, int height, const Vec3i& backgroundColor)
    : colorBuffer((long)width * height),
      depthBuffer((long)width * height)
{
    this->width = width;
    this->height = height;

    clear(backgroundColor);
}

void Framebuffer::clear(const Vec3i& backgroundColor)
{
    Vec3i bg
    {
        clampAndTruncate(backgroundColor.r),
        clampAndTruncate(backgroundColor.g),
        clampAndTruncate(backgroundColor.b)
    };
    fill(colorBuffer.begin(), colorBuffer.end(), bg);
    fill(depthBuffer.begin(), depthBuffer.end(), numeric_limits<float>::infinity());
}

void Framebuffer::setPixel(int x, int y, float z, const Vec3f& color)
{
    if(x < 0 || x >= width || y < 0 || y >= height)
        return;

    size_t idx = (long)y * width + x;
    if(z < depthBuffer[idx]) {
        depthBuffer[idx] = z;
        colorBuffer[idx] = Vec3i
        {
            clampAndTruncate(color.x),
            clampAndTruncate(color.y),
            clampAndTruncate(color.z)
        };
    }
}

void plot(Framebuffer& fb,
    int x, int y, int step, int steps,
    float z0, float z1,
    const Vec3f& color0,
    const Vec3f& color1)
{
    float t = (steps == 0) ? 0.0f :
              static_cast<float>(step) / static_cast<float>(steps);

    float z = (1.0f - t) * z0 + t * z1;

    Vec3f color = (1.0f - t) * color0 + t * color1;

    fb.setPixel(x, y, z, color);
}

void drawLine(Framebuffer& fb, const RasterVertex& v0, const RasterVertex& v1)
{
    int x0 = static_cast<int>(round(v0.pos.vector[0]));
    int y0 = static_cast<int>(round(v0.pos.vector[1]));
    int x1 = static_cast<int>(round(v1.pos.vector[0]));
    int y1 = static_cast<int>(round(v1.pos.vector[1]));

    float z0 = v0.pos.vector[2];
    float z1 = v1.pos.vector[2];

    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x1 >= x0) ? 1 : -1;
    int sy = (y1 >= y0) ? 1 : -1;

    int steps = max(dx, dy);

    int x = x0;
    int y = y0;

    if(dx >= dy)
    {
        int d = 2 * dy - dx;
        for(int i = 0; i <= dx; i++)
        {
            plot(fb, x, y, i, steps, z0, z1, v0.color, v1.color);
            x += sx;
            if(d > 0)
            {
                y += sy;
                d += 2 * (dy - dx);
            }
            else
            {
                d += 2 * dy;
            }
        }
    }
    else
    {
        int d = 2 * dx - dy;
        for(int i = 0; i <= dy; i++)
        {
            plot(fb, x, y, i, steps, z0, z1,v0.color, v1.color);
            y += sy;
            if(d > 0)
            {
                x += sx;
                d += 2 * (dx - dy);
            }
            else
            {
                d += 2 * dx;
            }
        }
    }
}

bool clipLineNDC(RasterVertex& v0, RasterVertex& v1)
{
    float x0 = v0.pos.vector[0];
    float y0 = v0.pos.vector[1];
    float z0 = v0.pos.vector[2];

    float dx = v1.pos.vector[0] - x0;
    float dy = v1.pos.vector[1] - y0;
    float dz = v1.pos.vector[2] - z0;

    float tE = 0.0f;
    float tL = 1.0f;

    if (!clipTest(-dx, x0 + 1.0f, tE, tL)) return false; // left   (x >= -1)
    if (!clipTest( dx, 1.0f - x0, tE, tL)) return false; // right  (x <= +1)
    if (!clipTest(-dy, y0 + 1.0f, tE, tL)) return false; // bottom (y >= -1)
    if (!clipTest( dy, 1.0f - y0, tE, tL)) return false; // top    (y <= +1)
    if (!clipTest(-dz, z0 + 1.0f, tE, tL)) return false; // near   (z >= -1)
    if (!clipTest( dz, 1.0f - z0, tE, tL)) return false; // far    (z <= +1)

    RasterVertex org0 = v0;
    RasterVertex org1 = v1;

    if(tE > 0.0f)
        v0 = lerpVertex(org0, org1, tE);
    if(tL < 1.0f)
        v1 = lerpVertex(org0, org1, tL);

    return true;
}

void clipAndDrawEdge(Framebuffer& fb, RasterVertex v0, RasterVertex v1, const Matrix4x4& viewport)
{
    if(!clipLineNDC(v0, v1)) return;

    v0.pos = multiplyVec4(viewport, v0.pos);
    v1.pos = multiplyVec4(viewport, v1.pos);

    drawLine(fb, v0, v1);
}

void rasterizeTriangle(Framebuffer& fb, const RasterVertex& v0, const RasterVertex& v1, const RasterVertex& v2)
{
    float x0 = v0.pos.vector[0]; float y0 = v0.pos.vector[1]; float z0 = v0.pos.vector[2];
    float x1 = v1.pos.vector[0]; float y1 = v1.pos.vector[1]; float z1 = v1.pos.vector[2];
    float x2 = v2.pos.vector[0]; float y2 = v2.pos.vector[1]; float z2 = v2.pos.vector[2];

    float area = edgeFunc(x1, y1, x2, y2, x0, y0);
    if(fabs(area) < 1e-12f) return; // collinear triangle
    float invArea = 1 / area;

    int minX = max(0, (int)(floor(min({x0, x1, x2}))));
    int maxX = min(fb.getWidth() - 1, (int)(ceil(max({x0, x1, x2}))));
    int minY = max(0, (int)(floor(min({y0, y1, y2}))));
    int maxY = min(fb.getHeight() - 1, (int)(ceil(max({y0, y1, y2}))));

    for(int y = minY; y <= maxY; y++)
    {
        float py = (float)(y);
        for(int x = minX; x <= maxX; x++)
        {
            float px = (float)(x);

            float alpha = edgeFunc(x1, y1, x2, y2, px, py) * invArea;
            float beta  = edgeFunc(x2, y2, x0, y0, px, py) * invArea;
            float gamma = 1.0f - alpha - beta;

            if (alpha >= -1e-12f && beta >= -1e-12f && gamma >= -1e-12f) {
                float z = alpha * z0 + beta * z1 + gamma * z2;
                Vec3f color = alpha * v0.color + beta * v1.color + gamma * v2.color;
                fb.setPixel(x, y, z, color);
            }
        }
    }
}



int main(int argc, char* argv[])
{
    if(argc != 2)
    {
        std::cout << "Please specify only one (1) scene file." << std::endl;
        return 0;
    }
    
    Scene scene;
    //int camNo = 1;
    loadSceneFromJson(argv[1], scene);
    
    for(const Camera& cam : scene.cameras)
    {
        Framebuffer framebuffer = Framebuffer(cam.horRes, cam.verRes, scene.backgroundColor);
        Matrix4x4 M_cam = buildViewingMatrix(cam);
        Matrix4x4 projection;
        if(cam.isPerspective){
            projection = buildPerspectiveMatrix(cam);
        }else{
            projection = buildOrthographicMatrix(cam);
        }
        Matrix4x4 M_vp = buildViewportMatrix(cam, 0.0f, 0.0f);
        for(const Instance& inst : scene.instances){
            Matrix4x4 M_model = buildModelingMatrix(scene, inst);
            Matrix4x4 M_cam_model = M_cam * M_model;
            const Mesh& mesh = scene.meshes[inst.meshId];
            
            for(const Triangle& tri : mesh.triangles){
                Vertex v0 = scene.vertices[tri.v0];
                Vertex v1 = scene.vertices[tri.v1];
                Vertex v2 = scene.vertices[tri.v2];
                Vec4f vector0; Vec4f vector1; Vec4f vector2;
                vector0.vector[0] = scene.vertices[tri.v0].position.x;
                vector0.vector[1] = scene.vertices[tri.v0].position.y;
                vector0.vector[2] = scene.vertices[tri.v0].position.z;
                vector0.vector[3] = 1.0f;

                vector1.vector[0] = scene.vertices[tri.v1].position.x;
                vector1.vector[1] = scene.vertices[tri.v1].position.y;
                vector1.vector[2] = scene.vertices[tri.v1].position.z;
                vector1.vector[3] = 1.0f;

                vector2.vector[0] = scene.vertices[tri.v2].position.x;
                vector2.vector[1] = scene.vertices[tri.v2].position.y;
                vector2.vector[2] = scene.vertices[tri.v2].position.z;
                vector2.vector[3] = 1.0f;

                Vec4f cam0 = multiplyVec4(M_cam_model, vector0);
                Vec4f cam1 = multiplyVec4(M_cam_model, vector1);
                Vec4f cam2 = multiplyVec4(M_cam_model, vector2);
            
                if (scene.cullingEnabled) {
                    Vec3f c0 = {cam0.vector[0], cam0.vector[1], cam0.vector[2]};
                    Vec3f c1 = {cam1.vector[0], cam1.vector[1], cam1.vector[2]};
                    Vec3f c2 = {cam2.vector[0], cam2.vector[1], cam2.vector[2]};
                    if (isBackfacing(c0, c1, c2, cam)) {
                        continue;
                    }
                }
            
                RasterVertex rv0, rv1, rv2;
                rv0.pos = perspectiveDivide(multiplyVec4(projection, cam0));
                rv1.pos = perspectiveDivide(multiplyVec4(projection, cam1));
                rv2.pos = perspectiveDivide(multiplyVec4(projection, cam2));
                rv0.color = v0.color;
                rv1.color = v1.color;
                rv2.color = v2.color;
            
                if (inst.type == RenderMode::Wireframe) {
                    clipAndDrawEdge(framebuffer, rv0, rv1, M_vp);
                    clipAndDrawEdge(framebuffer, rv1, rv2, M_vp);
                    clipAndDrawEdge(framebuffer, rv2, rv0, M_vp);
                } else {
                    rv0.pos = multiplyVec4(M_vp, rv0.pos);
                    rv1.pos = multiplyVec4(M_vp, rv1.pos);
                    rv2.pos = multiplyVec4(M_vp, rv2.pos);
                    rasterizeTriangle(framebuffer, rv0, rv1, rv2);
                }

            }
        }

        

        framebuffer.writePPM(cam.outputName);
    }
}