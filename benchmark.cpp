#include <benchmark/benchmark.h>
#include <thread>
#include <algorithm>
#include <array>
#include <vector>
#include "Framebuffer.h"
#include "Rasterizer.h"
#include "Model.h"
#include "ThreadPool.h"

const int WIDTH = 800;
const int HEIGHT = 800;
Model testModel("african_head.obj");

static void BM_SingleThreadedRasterizer(benchmark::State& state) {
    Framebuffer fb(WIDTH, HEIGHT);
    
    for (auto _ : state) {
        for (size_t i = 0; i < testModel.faces.size(); i++) {
            std::array<int, 3> face = testModel.faces[i];
            Vec3f screen_coords[3];
            
            for (int j = 0; j < 3; j++) {
                Vec3f w = testModel.vertices[(size_t)face[j]];
                screen_coords[j] = Vec3f((w.x + 1.0f) * WIDTH / 2.0f, (w.y + 1.0f) * HEIGHT / 2.0f, w.z);
            }

            Rasterizer::drawTriangle(screen_coords[0], screen_coords[1], screen_coords[2], fb, 0xFFFFFF);
        }
        
        benchmark::DoNotOptimize(fb);
    }
}
BENCHMARK(BM_SingleThreadedRasterizer)->Unit(benchmark::kMillisecond);


static void BM_MultiThreadedRasterizer(benchmark::State& state) {
    Framebuffer fb(WIDTH, HEIGHT);
    unsigned int hardware_threads = std::thread::hardware_concurrency();
    ThreadPool pool(hardware_threads);
    int tileSize = 64;
    
    for (auto _ : state) {
        for (int tileY = 0; tileY < HEIGHT; tileY += tileSize) {
            for (int tileX = 0; tileX < WIDTH; tileX += tileSize) {
                
                pool.enqueue([&fb, tileX, tileY, tileSize]() {
                    int tileMaxX = std::min(tileX + tileSize - 1, WIDTH - 1);
                    int tileMaxY = std::min(tileY + tileSize - 1, HEIGHT - 1);

                    for (size_t i = 0; i < testModel.faces.size(); i++) {
                        std::array<int, 3> face = testModel.faces[i];
                        Vec3f screen_coords[3];
                        for (int j = 0; j < 3; j++) {
                            Vec3f w = testModel.vertices[(size_t)face[j]];
                            screen_coords[j] = Vec3f((w.x + 1.0f) * WIDTH / 2.0f, (w.y + 1.0f) * HEIGHT / 2.0f, w.z);
                        }

                        Rasterizer::drawTriangleTiled(
                            screen_coords[0], screen_coords[1], screen_coords[2], 
                            fb, 0xFFFFFF, tileX, tileMaxX, tileY, tileMaxY
                        );
                    }
                });
            }
        }
        pool.waitFinished();
        benchmark::DoNotOptimize(fb);
    }
}
BENCHMARK(BM_MultiThreadedRasterizer)->Unit(benchmark::kMillisecond);

static void BM_MultiThreadedSIMDRasterizer(benchmark::State& state) {
    Framebuffer fb(WIDTH, HEIGHT);
    unsigned int hardware_threads = std::thread::hardware_concurrency();
    ThreadPool pool(hardware_threads);
    int tileSize = 64;
    
    for (auto _ : state) {
        for (int tileY = 0; tileY < HEIGHT; tileY += tileSize) {
            for (int tileX = 0; tileX < WIDTH; tileX += tileSize) {
                
                pool.enqueue([&fb, tileX, tileY, tileSize]() {
                    int tileMaxX = std::min(tileX + tileSize - 1, WIDTH - 1);
                    int tileMaxY = std::min(tileY + tileSize - 1, HEIGHT - 1);

                    for (size_t i = 0; i < testModel.faces.size(); i++) {
                        std::array<int, 3> face = testModel.faces[i];
                        Vec3f screen_coords[3];
                        for (int j = 0; j < 3; j++) {
                            Vec3f w = testModel.vertices[(size_t)face[j]];
                            screen_coords[j] = Vec3f((w.x + 1.0f) * WIDTH / 2.0f, (w.y + 1.0f) * HEIGHT / 2.0f, w.z);
                        }

                        Rasterizer::drawTriangleSIMD(
                            screen_coords[0], screen_coords[1], screen_coords[2], 
                            fb, 0xFFFFFF, tileX, tileMaxX, tileY, tileMaxY
                        );
                    }
                });
            }
        }
        pool.waitFinished();
        benchmark::DoNotOptimize(fb);
    }
}
BENCHMARK(BM_MultiThreadedSIMDRasterizer)->Unit(benchmark::kMillisecond);

BENCHMARK_MAIN();
