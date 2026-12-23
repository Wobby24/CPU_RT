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
        std::shared_ptr<Geometry::quad> parseQuad(const nlohmann::json& obj, const std::shared_ptr<Materials::material>& mat);
        std::shared_ptr<Geometry::sphere> parseSphere(const nlohmann::json& obj, const std::shared_ptr<Materials::material>& mat, Math::point3& pos);
        std::shared_ptr<Geometry::hittable_list> parseBox(const nlohmann::json& obj, std::shared_ptr<Materials::material> mat, const Math::point3& pos);
       // std::shared_ptr<Geometry::triangle> parseTriangle(nlohmann::json obj);

        // parse each material implementation
        // probably should make all of these shared pointers
        Materials::dielectric parseDielectric(const nlohmann::json& obj);
        Materials::metal parseMetal(const nlohmann::json& obj);
        Materials::diffuse_light parseDiffuseLight(const nlohmann::json& obj);
        Materials::lambertian parseLambertian(const nlohmann::json& obj);
        Materials::isotropic parseIsotropic(const nlohmann::json& obj);

        std::shared_ptr<Textures::checker_texture> parseCheckTexture(const nlohmann::json& obj);
        std::shared_ptr<Textures::noise_texture> parseNoiseTexture(const nlohmann::json& obj);
        std::shared_ptr<Textures::image_texture> parseImageTexture(const nlohmann::json& obj);

        std::shared_ptr<Geometry::translate> parseTranslate(const nlohmann::json& obj, const std::shared_ptr<Geometry::hittable>& geo);
        std::shared_ptr<Geometry::rotate_x> parseRotateX(const nlohmann::json& obj, const std::shared_ptr<Geometry::hittable>& geo);
        std::shared_ptr<Geometry::rotate_y> parseRotateY(const nlohmann::json& obj, const std::shared_ptr<Geometry::hittable>& geo);
        std::shared_ptr<Geometry::rotate_z> parseRotateZ(const nlohmann::json& obj, const std::shared_ptr<Geometry::hittable>& geo);

        void extractRenderOptions(Aero::RT::renderOptions& options);
        void extractCameras(Scene::scene& scene);
        nlohmann::json data;
    };
}