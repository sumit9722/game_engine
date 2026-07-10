#pragma once
#include <vector>
#include <cstdint>
#include <limits>
#include <fstream>
#include <iostream>

class Framebuffer {
private:
    int width, height;
    std::vector<uint32_t> pixels;
    std::vector<float> zBuffer;

public:
    Framebuffer(int w, int h) : width(w), height(h) {
        pixels.resize(w * h + 8, 0xFF000000);
        zBuffer.resize(w * h + 8, -std::numeric_limits<float>::max());
    }

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    float* getZBuffer() { return zBuffer.data(); }
    uint32_t* getPixels() { return pixels.data(); }

    inline void setPixel(int x, int y, uint32_t color, float depth) {
        if (x < 0 || x >= width || y < 0 || y >= height) return;
        
        int index = y * width + x;
        
        if (depth > zBuffer[index]) {
            zBuffer[index] = depth;
            pixels[index] = color;
        }
    }
    
    void dumpToPPM(const std::string& filename) const {
        std::ofstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "Error: Could not open file for writing.\n";
            return;
        }

        file << "P6\n" << width << " " << height << "\n255\n";

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                uint32_t color = pixels[y * width + x];
                
                uint8_t r = (color >> 16) & 0xFF;
                uint8_t g = (color >> 8) & 0xFF;
                uint8_t b = color & 0xFF;

                file.write(reinterpret_cast<const char*>(&r), 1);
                file.write(reinterpret_cast<const char*>(&g), 1);
                file.write(reinterpret_cast<const char*>(&b), 1);
            }
        }
        file.close();
    }
};
