#pragma once
#include <scene/scene.hpp>
#include <renderer/renderOptions.hpp>

// geometry
#include <geometry//quad.hpp>
#include <geometry/sphere.hpp>
#include <geometry/triangle.hpp>

// materials
#include <materials/diffuse_light.hpp>
#include <materials/isotropic.hpp>
#include <materials/lambertian.hpp>
#include <materials/metal.hpp>
#include <materials/dielectric.hpp>

// textures
#include <textures/checker_texture.hpp>
#include <textures/noise_texture.hpp>
#include <textures/image_texture.hpp>

// transforms
#include <geometry/transforms.hpp>

#include <nlohmann/json.hpp>
#include <string>
#include <memory>

namespace Aero::RT::Utils {
    class sceneJSONReader {
    public:
        sceneJSONReader() = default;
        ~sceneJSONReader() = default;

        Scene::scene extractSceneFromJSON(const std::string& jsonPath, Aero::RT::renderOptions& options);
    private:
        std::string jsonPath_;
        std::vector<Scene::sceneObject> extractSceneObjects();
        // parse each geometry implementation
        std::shared_ptr<Geometry::quad> parseQuad(nlohmann::json obj, std::shared_ptr<Materials::material> mat);
        std::shared_ptr<Geometry::sphere> parseSphere(nlohmann::json obj, std::shared_ptr<Materials::material> mat, Math::point3& pos);
        std::shared_ptr<Geometry::hittable_list> parseBox(nlohmann::json obj, std::shared_ptr<Materials::material> mat, Math::point3& pos);
       // std::shared_ptr<Geometry::triangle> parseTriangle(nlohmann::json obj);

        // parse each material implementation
        // probably should make all of these shared pointers
        Materials::dielectric parseDielectric(nlohmann::json obj);
        Materials::metal parseMetal(nlohmann::json obj);
        Materials::diffuse_light parseDiffuseLight(nlohmann::json obj);
        Materials::lambertian parseLambertian(nlohmann::json obj);
        Materials::isotropic parseIsotropic(nlohmann::json obj);

        std::shared_ptr<Textures::checker_texture> parseCheckTexture(nlohmann::json obj);
        std::shared_ptr<Textures::noise_texture> parseNoiseTexture(nlohmann::json obj);
        std::shared_ptr<Textures::image_texture> parseImageTexture(nlohmann::json obj);

        std::shared_ptr<Geometry::translate> parseTranslate(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo);
        std::shared_ptr<Geometry::rotate_x> parseRotateX(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo);
        std::shared_ptr<Geometry::rotate_y> parseRotateY(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo);
        std::shared_ptr<Geometry::rotate_z> parseRotateZ(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo);

        void extractRenderOptions(Aero::RT::renderOptions& options);
        void extractCameras(Scene::scene& scene);
        nlohmann::json data;
    };
}