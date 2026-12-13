#include "rasterizer.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>

using namespace std;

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