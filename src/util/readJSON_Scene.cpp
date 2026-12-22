#include <util/readJSON_Scene.hpp>
#include <fstream>
#include <string>
#include <scene/scene.hpp>
#include <scene/sceneObject.hpp>
#include <nlohmann/json.hpp>
#include <renderer/renderOptions.hpp>
#include <geometry/sphere.hpp>
#include <geometry/quad.hpp>
#include <materials/dielectric.hpp>
#include <materials/dielectric.hpp>
#include <materials/diffuse_light.hpp>
#include <materials/isotropic.hpp>
#include <materials/lambertian.hpp>
#include <materials/metal.hpp>
#include "util/Logger.hpp"
#include <util/color.hpp>
#include <math/vec3.hpp>
// replace all of the runtime errors with the aero assert, as it uses our logger and can assert with it

// helper functions for fetching values
template<typename T>
    T getOr(
        const nlohmann::json& obj,
        const std::string& key,
        T defaultValue
    ) {
        if (!obj.is_object() || !obj.contains(key)) {
            return defaultValue;
        }

        try {
            return obj.at(key).get<T>();
        }
        catch (const nlohmann::json::exception&) {
            return defaultValue;
        }
    }

Aero::RT::Math::point3 getPoint3(
    const nlohmann::json& obj,
    const std::string& key,
    Aero::RT::Math::point3 defaultValue = {0, 0, 0}
) {
    if (!obj.is_object() ||
        !obj.contains(key) ||
        !obj[key].is_array() ||
        obj[key].size() != 3) {
        return defaultValue;
    }

    return {
        obj[key][0].get<double>(),
        obj[key][1].get<double>(),
        obj[key][2].get<double>()
    };
}

namespace Aero::RT::Utils {
    Scene::scene sceneJSONReader::extractSceneFromJSON(const std::string &jsonPath, Aero::RT::renderOptions& options) {
        jsonPath_ = jsonPath;
        // first, import file and have json parse it
        std::ifstream file(jsonPath);
        data = nlohmann::json::parse(file);

        if (data.contains("aero_rt_scene") == false) {
            throw std::runtime_error("JSON file does not contain a scene entry! Did you use 'aero_rt_scene'?");
        }

        Scene::scene scene = Scene::scene(extractSceneObjects());
        extractRenderOptions(options);
        extractCameras(scene);

        return scene;
    }

    std::vector<Scene::sceneObject> sceneJSONReader::extractSceneObjects() {
        // loop over objects array in the json and construct proper scene objects
        std::vector<Scene::sceneObject> sceneObjs;
        if (data["aero_rt_scene"].contains("objects")) {
            auto objects = data["aero_rt_scene"]["objects"];

            for (auto obj : objects) {
                // first, we check for the position
                Math::point3 pos(0, 0, 0);

                if (obj.contains("position")) {
                    int i = 0;
                    for (auto& n : obj["position"]) {
                        if (i < 3) {
                            pos[i] = n.get<double>();
                            i++;
                        }
                    }
                }
                // extract mat properties
                std::shared_ptr<Materials::material> mat;
                std::shared_ptr<Geometry::hittable> geo;


                // continue by inside of each parsing function checking if there is a texture or not (depending on if the material's constructor can take one) and continue parsing that way
                // probably need to pass the object to the functions so they can grab the correct materials
                if (obj.contains("material")) {
                    if (obj["material"]["type"].get<std::string>() == "lambertian") {
                        mat = std::make_shared<Materials::lambertian>(parseLambertian(obj));
                    }
                    else if (obj["material"]["type"].get<std::string>() == "diffuse_light") {
                        mat = std::make_shared<Materials::diffuse_light>(parseDiffuseLight(obj));
                    }
                    else if (obj["material"]["type"].get<std::string>() == "metal") {
                        mat = std::make_shared<Materials::metal>(parseMetal(obj));
                    }
                    else if (obj["material"]["type"].get<std::string>() == "isotropic") {
                        mat = std::make_shared<Materials::isotropic>(parseIsotropic(obj));
                    }
                    else if (obj["material"]["type"].get<std::string>() == "dielectric") {
                        mat = std::make_shared<Materials::dielectric>(parseDielectric(obj));
                    }
                }

                // then, we get geo properties
                if (obj.contains("geometry") && obj["geometry"].contains("type")) {
                    // then, we do type checks
                    if (obj["geometry"]["type"].get<std::string>() == "sphere") {
                        geo = parseSphere(obj["geometry"], mat, pos);
                    }
                    else if (obj["geometry"]["type"].get<std::string>() == "quad") {
                        geo = parseQuad(obj["geometry"], mat);
                    }
                    else if (obj["geometry"]["type"].get<std::string>() == "box") {
                        geo = parseBox(obj["geometry"], mat, pos);
                    }
                }

                // parse transformations - apply them to the geo before we finalize it
                // order goes scale -> rotate -> translate (srt)

                // to cleanup all of these if statements, maybe have a function that returns whether or not the key/object is there (return type is a bool)
                // then we can use that to check everything and of course another helper function to extract values and such
                if (obj.contains("transform") && obj["transform"].contains("type")) {
                    if (obj["transform"]["type"].get<std::string>() == "rotate_x") {
                        geo = parseRotateX(obj["transform"], geo);
                    }
                    else if (obj["transform"]["type"].get<std::string>() == "rotate_y") {
                        geo = parseRotateY(obj["transform"], geo);
                    }
                    else if (obj["transform"]["type"].get<std::string>() == "rotate_z") {
                        geo = parseRotateZ(obj["transform"], geo);
                    }
                    else if (obj["transform"]["type"].get<std::string>() == "translate") {
                        geo = parseTranslate(obj["transform"], geo);
                    }
                }

                Scene::sceneObject sceneObj(geo, mat);
                sceneObjs.push_back(sceneObj);
            }
        }

        return sceneObjs;
    }


    // we will also need to add texture handling functions
    Materials::dielectric sceneJSONReader::parseDielectric(nlohmann::json obj) {
        auto matJSON = obj["material"];

        if (matJSON.contains("refraction_index")) {
            return Materials::dielectric(matJSON["refraction_index"].get<double>());
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Dielectric material did not have 'refraction_index'! Defaulting to value of 1.5");
        }

        return Materials::dielectric(1.5);
    }

    Materials::diffuse_light sceneJSONReader::parseDiffuseLight(nlohmann::json obj) {
        auto matJSON = obj["material"];

        Utils::color col;
        if (matJSON.contains("emit")) {
            int i = 0;
            for (auto& n : matJSON["emit"]) {
                col[i] = n.get<double>();
                i++;
            }
            return Materials::diffuse_light(col);
        }
        else if (matJSON.contains("texture")) {
            if (matJSON["texture"].get<std::string>() == "perlin_noise") {
                return Materials::diffuse_light(parseNoiseTexture(matJSON["texture"]));
            }
            else if (matJSON["texture"].get<std::string>() == "image") {
                return Materials::diffuse_light(parseImageTexture(matJSON["image"]));
            }
            else if (matJSON["texture"].get<std::string>() == "checker") {
                return Materials::diffuse_light(parseCheckTexture(matJSON["checker"]));
            }
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Diffuse light material did not have 'emit' or 'texture'! Defaulting to albedo of black");
        }

        return Materials::diffuse_light(Utils::color(0, 0, 0));
    }

    Materials::isotropic sceneJSONReader::parseIsotropic(nlohmann::json obj) {
        auto matJSON = obj["material"];

        Utils::color col;
        if (matJSON.contains("albedo")) {
            int i = 0;
            for (auto& n : matJSON["albedo"]) {
                col[i] = n.get<double>();
                i++;
            }
            return Materials::isotropic(col);
        }
        else if (matJSON.contains("texture")) {
            if (matJSON["texture"].get<std::string>() == "perlin_noise") {
                return Materials::isotropic(parseNoiseTexture(matJSON));
            }
            else if (matJSON["texture"].get<std::string>() == "image") {
                return Materials::isotropic(parseImageTexture(matJSON));
            }
            else if (matJSON["texture"].get<std::string>() == "checker") {
                return Materials::isotropic(parseCheckTexture(matJSON));
            }
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Diffuse light material did not have 'albedo' or 'texture'! Defaulting to albedo of black");
        }

        return Materials::isotropic(Utils::color(0, 0, 0));
    }

    Materials::lambertian sceneJSONReader::parseLambertian(nlohmann::json obj) {
        auto matJSON = obj["material"];

        Utils::color col;
        if (matJSON.contains("albedo")) {
            int i = 0;
            for (auto& n : matJSON["albedo"]) {
                if (i < 3) {
                    col[i] = n.get<double>();
                    i++;
                }
            }
            return Materials::lambertian(col);
        }
        else if (matJSON.contains("texture")) {
            if (matJSON["texture"].get<std::string>() == "perlin_noise") {
                return Materials::lambertian(parseNoiseTexture(matJSON));
            }
            else if (matJSON["texture"].get<std::string>() == "image") {
                return Materials::lambertian(parseImageTexture(matJSON));
            }
            else if (matJSON["texture"].get<std::string>() == "checker") {
                return Materials::lambertian(parseCheckTexture(matJSON));
            }
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Diffuse light material did not have 'albedo' or 'texture'! Defaulting to albedo of black");
        }

        return Materials::lambertian(Utils::color(0, 0, 0));
    }

    Materials::metal sceneJSONReader::parseMetal(nlohmann::json obj) {
        Utils::color col;
        double fuzz;
        if (obj.contains("albedo")) {
            int i = 0;
            for (auto& n : obj["albedo"]) {
                if (i < 3) {
                    col[i] = n.get<double>();
                    i++;
                }
            }
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Dielectric material did not have 'albedo'! Defaulting to albedo of black");
            col = {0, 0 ,0};
        }

        if (obj.contains("fuzz")) {
            fuzz = obj["fuzz"].get<double>();
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Dielectric material did not have 'fuzz'! Defaulting to value of 0.5");
            fuzz = 0.5f;
        }

        return Materials::metal(col, fuzz);
    }

    std::shared_ptr<Textures::checker_texture> sceneJSONReader::parseCheckTexture(nlohmann::json obj) {
        double scale = 0;
        Utils::color color1;
        Utils::color color2;

        if (obj.contains("checker_texture")) {
            if (obj.contains("scale")) {
                scale = obj["scale"];
            }
            if (obj.contains("even")) {
                int i = 0;
                for (auto& n : obj["even"]) {
                    if (i < 3) {
                        color1[i] = n.get<double>();
                        i++;
                    }
                }
            }
            if (obj.contains("odd")) {
                int i = 0;
                for (auto& n : obj["odd"]) {
                    if (i < 3) {
                        color2[i] = n.get<double>();
                        i++;
                    }
                }
            }
            return std::make_shared<Textures::checker_texture>(scale, color1, color2);
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "checker_texture had a missing value! Did you include 'scale', 'even', and 'odd'?");
            return std::make_shared<Textures::checker_texture>(4, Utils::color(0, 0, 0), Utils::color(0, 0, 0));
        }
    }

    std::shared_ptr<Textures::image_texture> sceneJSONReader::parseImageTexture(nlohmann::json obj) {
        if (obj.contains("image_path")) {
            return std::make_shared<Textures::image_texture>(obj["image_path"].get<std::string>());
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Image texture did not have 'image_path'! Material cannot be created!");
            return std::make_shared<Textures::image_texture>("");
        }
    }

    std::shared_ptr<Textures::noise_texture> sceneJSONReader::parseNoiseTexture(nlohmann::json obj) {
        if (obj.contains("noise_scale")) {
            return std::make_shared<Textures::noise_texture>(obj["noise_scale"].get<double>());
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Noise texture did not have 'noise_scale'! Defaulting to value of 4");
            return std::make_shared<Textures::noise_texture>(4);
        }
    }

    std::shared_ptr<Geometry::quad> sceneJSONReader::parseQuad(nlohmann::json obj, std::shared_ptr<Materials::material> mat) {
        Math::point3 origin(0, 0, 0);
        Math::vec3<double> edge_u(1, 1, 1), edge_v(2, 2, 2);
        if (obj["type"].get<std::string>() == "quad") {
            if (obj.contains("origin")) {
                int i = 0;
                for (auto& n : obj["origin"]) {
                    if (i < 3) {
                        origin[i] = n.get<double>();
                        i++;
                    }
                }
            }
            if (obj.contains("edge_u")) {
                int i = 0;
                for (auto& n : obj["edge_u"]) {
                    if (i < 3) {
                        edge_u[i] = n.get<double>();
                        i++;
                    }
                }
            }
            if (obj.contains("edge_v")) {
                int i = 0;
                for (auto& n : obj["edge_v"]) {
                    if (i < 3) {
                        edge_v[i] = n.get<double>();
                        i++;
                    }
                }
            }

            return std::make_shared<Geometry::quad>(origin, edge_u, edge_v, mat);
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "Quad did not contain one or more of the following! 'origin', 'edge_u', 'edge_v'");
            return std::make_shared<Geometry::quad>(origin, edge_u, edge_v, mat);
        }
    }

    std::shared_ptr<Geometry::sphere> sceneJSONReader::parseSphere(nlohmann::json obj, std::shared_ptr<Materials::material> mat, Math::point3& pos) {
        double radius = 1;
        // invalid check. type cannot contain sphere, rather, type equals sphere
        if (obj["type"].get<std::string>() == "sphere") {
            if (obj.contains("radius")) {
                radius = obj["radius"].get<double>();
            }
            return std::make_shared<Geometry::sphere>(pos, radius, mat);
        }
        else {
            Utils::Logger::instance().log(Utils::Logger::Severity::WARNING, "sphere did not contain 'radius'!");
            return std::make_shared<Geometry::sphere>(pos, radius, mat);
        }
    }

    std::shared_ptr<Geometry::rotate_x> sceneJSONReader::parseRotateX(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo) {
        double factor = 0;
        if (obj.contains("offset")) {
            factor = obj["offset"].get<double>();
        }

        return std::make_shared<Geometry::rotate_x>(geo, factor);
    }

    std::shared_ptr<Geometry::rotate_y> sceneJSONReader::parseRotateY(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo) {
        double factor = 0;
        if (obj.contains("offset")) {
            factor = obj["offset"].get<double>();
        }

        return std::make_shared<Geometry::rotate_y>(geo, factor);
    }

    std::shared_ptr<Geometry::rotate_z> sceneJSONReader::parseRotateZ(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo) {
        double factor = 0;
        if (obj.contains("offset")) {
            factor = obj["offset"].get<double>();
        }

        return std::make_shared<Geometry::rotate_z>(geo, factor);
    }

    std::shared_ptr<Geometry::translate> sceneJSONReader::parseTranslate(nlohmann::json obj, std::shared_ptr<Geometry::hittable> geo) {
        Math::vec3<double> offset;
        if (obj.contains("offset")) {
            int i = 0;
            for (auto& n : obj["offset"]) {
                if (i < 3) {
                    offset[i] = n.get<double>();
                    i++;
                }
            }
        }

        return std::make_shared<Geometry::translate>(geo, offset);
    }

    std::shared_ptr<Geometry::hittable_list> sceneJSONReader::parseBox(nlohmann::json obj, std::shared_ptr<Materials::material> mat, Math::point3& pos) {
        Math::point3 a, b;
        if (obj.contains("a")) {
            int i = 0;
            for (auto& n : obj["a"]) {
                if (i < 3) {
                    a[i] = n.get<double>();
                    i++;
                }
            }
        }

        if (obj.contains("b")) {
            int i = 0;
            for (auto& n : obj["b"]) {
                if (i < 3) {
                    b[i] = n.get<double>();
                    i++;
                }
            }
        }

        a += pos;
        b += pos;
        auto box = Geometry::box(a, b, std::move(mat));

        return box;
    }

    void sceneJSONReader::extractRenderOptions(Aero::RT::renderOptions &options) {
        if (!data["aero_rt_scene"].contains("render_options")) {
            throw std::runtime_error("JSON did not contain 'render_options' entry!");
        }

        auto renderOptions = data["aero_rt_scene"]["render_options"];

        if (renderOptions.contains("background")) {
            Utils::color background;

            int i = 0;
            for (auto& n : renderOptions["background"]) {
                background[i] = n.get<float>();
                i++;
            }

            options.background = background;
        }
        else {
            Utils::Logger::instance().log(Logger::Severity::WARNING, "JSON did not contain 'background' entry! defaulting to 50, 50, 50");
            options.background = Utils::color(50, 50, 50);
        }

        if (renderOptions.contains("width")) {
            options.width = renderOptions["width"].get<int>();
        }
        else {
            Utils::Logger::instance().log(Logger::Severity::WARNING, "JSON did not contain 'width' entry! defaulting to 400");
            options.width = 400;
        }

        if (renderOptions.contains("height")) {
            options.height = renderOptions["height"].get<int>();
        }
        else {
            Utils::Logger::instance().log(Logger::Severity::WARNING, "JSON did not contain 'height' entry! defaulting to 225");
            options.width = 225;
        }

        if (renderOptions.contains("samples_per_pixel")) {
            options.samples_per_pixel = renderOptions["samples_per_pixel"].get<int>();
        }
        else {
            Utils::Logger::instance().log(Logger::Severity::WARNING, "JSON did not contain 'samples_per_pixel' entry! defaulting to 100");
            options.samples_per_pixel = 100;
        }

        if (renderOptions.contains("max_depth")) {
            options.max_depth = renderOptions["max_depth"].get<int>();
        }
        else {
            Utils::Logger::instance().log(Logger::Severity::WARNING, "JSON did not contain 'max_depth' entry! defaulting to 50");
            options.max_depth = 50;
        }
    }

    void sceneJSONReader::extractCameras(Scene::scene& scene) {
        if (!data["aero_rt_scene"].contains("cameras")) {
            throw std::runtime_error("JSON did not contain 'cameras' entry! At least 1 camera is required to render a scene!");
        }

        auto cameras = data["aero_rt_scene"]["cameras"];
        int cam_index = 0;

        for (auto& n : cameras) {
            Camera::camera cam;

            if (n.contains("position")) {
                Math::point3 pos;
                int i = 0;
                for (auto& n : n["position"]) {
                    pos[i] = n.get<double>();
                    i++;
                }

                cam.set_lookfrom(pos);
            }
            else {
                Utils::Logger::instance().log(Utils::Logger::Severity::WARNING,
                    "Camera entry " + std::to_string(cam_index) + " did not contain a position entry! Defaulting to origin");
                cam.set_lookfrom({0, 0 ,0});
            }

            if (n.contains("lookAt")) {
                Math::point3 lookAt;
                int i = 0;
                for (auto& n : n["lookAt"]) {
                    lookAt[i] = n.get<double>();
                    i++;
                }

                cam.set_lookat(lookAt);
            }
            else {
                Utils::Logger::instance().log(Utils::Logger::Severity::WARNING,
                    "Camera entry " + std::to_string(cam_index) + " did not contain a lookAt entry! Defaulting to origin");
                cam.set_lookat({0, 0 ,0});
            }

            if (n.contains("fov")) {
                cam.set_fov(n["fov"].get<double>());
            }
            else {
                Utils::Logger::instance().log(Utils::Logger::Severity::WARNING,
                    "Camera entry " + std::to_string(cam_index) + " did not contain a fov entry! Defaulting to 20");
                cam.set_fov(20);
            }

            if (n.contains("vup")) {
                Math::point3 vup;
                int i = 0;
                for (auto& n : n["vup"]) {
                    vup[i] = n.get<double>();
                    i++;
                }

                cam.set_vup(vup);
            }
            else {
                Utils::Logger::instance().log(Utils::Logger::Severity::WARNING,
                    "Camera entry " + std::to_string(cam_index) + " did not contain a vup entry! Defaulting to [0, 1, 0]");
                cam.set_vup({0, 1, 0});
            }

            if (n.contains("defocus_angle")) {
                cam.set_defocus_angle(n["defocus_angle"].get<double>());
            }
            else {
                Utils::Logger::instance().log(Utils::Logger::Severity::WARNING,
                    "Camera entry " + std::to_string(cam_index) + " did not contain a defocus_angle entry! Defaulting to 0");
                cam.set_defocus_angle(0);
            }

            if (n.contains("current_camera") && n["current_camera"].get<bool>()) {
                scene.set_current_camera(cam);
            }
            else {
                scene.add_camera(cam);
                Utils::Logger::instance().log(Utils::Logger::Severity::WARNING,
    "Camera entry " + std::to_string(cam_index) + " did not contain a current_camera entry! Defaulting to false");
            }

            cam_index++;
        }
    }
}
