#include <iostream>
#include <fstream>
#include <vector>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <filesystem>
#include <atomic>
#include <sstream>

#include "demo_scenes/bouncing_spheres.hpp"
#include "demo_scenes/checkered_spheres.hpp"
#include "demo_scenes/earth.hpp"
#include "demo_scenes/perlin_spheres.hpp"
#include "demo_scenes/quads.hpp"
#include "demo_scenes/simple_light.hpp"
#include "demo_scenes/cornell_box.hpp"
#include "demo_scenes/cornell_smoke_boxes.hpp"
#include "demo_scenes/book_2_final_scene.hpp"
#include "demo_scenes/sceneClassTest.hpp"

#include "OGL_RT_TextureView.hpp"
#include "math/ray.hpp"
#include "math/vec3.hpp"
#include "CPU_Raytracer.hpp"
#include "renderer/renderOptions.hpp"
#include "renderer/tile.hpp"
#include "util/color.hpp"
#include "util/readJSON_Scene.hpp"

#include "math/vec4.hpp"
#include <chrono>

int main(int argc, char* argv[]) {
    /*bool live_output_enabled = true;

        for (int i = 1; i < argc; i++) {
            std::string arg = argv[i];

            if (arg == "-v" || arg == "--verbose") {
                std::cout << "Verbose mode enabled\n";
            }
            else if (arg == "--help") {
                std::cout << "Usage: myapp [-v] [--help]\n";
            }
        }*/

    // get our data setup
    Aero::RT::Aero_CPU_RT renderer;
    Aero::RT::renderOptions options;
    Aero::RT::Geometry::hittable_list world;
    Aero::GL::OGL_RT_TextureViewer texViewer;
    Aero::RT::Scene::scene scene;
    Aero::RT::Utils::sceneJSONReader reader;

#ifdef _DEV_RES_DIR
    std::filesystem::path resPath = std::filesystem::path(_DEV_RES_DIR) / "scenes/testScene.json";
    scene = reader.extractSceneFromJSON(resPath.string(), options);
#endif

    // on the init line (or the scene line) the camera values get fucked
    scene.getCurrentCam().initialize(options.width, options.height);

    std::vector<Aero::RT::Renderer::tile> tiles = Aero::RT::Renderer::dispatchTiles(options.width, options.height, options.tile_size);

    // eventually we wont need this and can just move it onto threadpool
    std::thread tracerThread([&, tiles]() {
        renderer.render(scene, options);
    });

    // pre-allocate our framebuffer that the output viewer displays
    const size_t pixelCount =
    static_cast<size_t>(options.width) *
    static_cast<size_t>(options.height);

    std::vector<uint32_t> bufferCopy(pixelCount);

    // Interactive responsive execution window loop
    while (!texViewer.shouldWindowClose()) {
        renderer.copy_framebuffer(bufferCopy);

        texViewer.renderToTexture(bufferCopy, options.width, options.height);

        // Frame limiter rest slice to avoid maxing out a full primary thread pipeline state
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    renderer.stop_rendering();

    if (tracerThread.joinable()) {
        tracerThread.join();
    }

    scene.cleanup();

    return 0;
}