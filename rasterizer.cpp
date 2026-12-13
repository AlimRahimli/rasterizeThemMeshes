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