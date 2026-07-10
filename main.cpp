#include "Framebuffer.h"
#include "Rasterizer.h"
#include "Model.h"
#include "ThreadPool.h"

int main() {
    int width = 800;
    int height = 800;
    Framebuffer fb(width, height);
    Model model("african_head.obj");

    unsigned int hardware_threads = std::thread::hardware_concurrency();
    ThreadPool pool(hardware_threads);
    std::cerr << "Engine starting with " << hardware_threads << " threads.\n";

    int tileSize = 64;

    for (int tileY = 0; tileY < height; tileY += tileSize) {
        for (int tileX = 0; tileX < width; tileX += tileSize) {
            
            pool.enqueue([&fb, &model, width, height, tileX, tileY, tileSize]() {
                
                int tileMaxX = std::min(tileX + tileSize - 1, width - 1);
                int tileMaxY = std::min(tileY + tileSize - 1, height - 1);

                for (size_t i = 0; i < model.faces.size(); i++) {
                    std::array<int, 3> face = model.faces[i];
                    Vec3f screen_coords[3];
                    
                    for (int j = 0; j < 3; j++) {
                        Vec3f world_coords = model.vertices[face[j]];
                        screen_coords[j].x = (world_coords.x + 1.) * width / 2.;
                        screen_coords[j].y = (world_coords.y + 1.) * height / 2.;
                        screen_coords[j].z = world_coords.z;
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

    fb.dumpToPPM("output.ppm");
    return 0;
}
