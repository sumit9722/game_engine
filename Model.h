#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <iostream>
#include <array>
#include <cstdlib>
#include "Math.h"

class Model {
public:
    std::vector<Vec3f> vertices;
    std::vector<std::array<int, 3>> faces; 

    Model(const std::string& filename) {
        std::ifstream in(filename, std::ifstream::in | std::ifstream::ate);
        if (!in.is_open()) {
            std::cerr << "Failed to open model: " << filename << "\n";
            return;
        }

        auto fileSize = in.tellg();
        in.seekg(0, std::ios::beg);

        std::string buffer(static_cast<size_t>(fileSize), '\0');
        in.read(buffer.data(), fileSize);
        in.close();

        const char* ptr = buffer.data();
        const char* end = ptr + buffer.size();

        while (ptr < end) {
            if (*ptr == 'v' && ptr + 1 < end && *(ptr + 1) == ' ') {
                ptr += 2;
                Vec3f v;
                char* next = nullptr;
                v.x = std::strtof(ptr, &next); ptr = next;
                v.y = std::strtof(ptr, &next); ptr = next;
                v.z = std::strtof(ptr, &next); ptr = next;
                vertices.push_back(v);
            }
            else if (*ptr == 'f' && ptr + 1 < end && *(ptr + 1) == ' ') {
                ptr += 2;
                std::array<int, 3> f;
                char* next = nullptr;

                for (int i = 0; i < 3; i++) {
                    while (ptr < end && (*ptr == ' ' || *ptr == '\t')) ++ptr;
                    f[i] = static_cast<int>(std::strtol(ptr, &next, 10)) - 1;
                    ptr = next;
                    while (ptr < end && *ptr != ' ' && *ptr != '\n' && *ptr != '\r') ++ptr;
                }
                faces.push_back(f);
            }

            while (ptr < end && *ptr != '\n') ++ptr;
            if (ptr < end) ++ptr;
        }

        std::cerr << "Loaded " << vertices.size() << " vertices and " << faces.size() << " faces.\n";
    }
};
