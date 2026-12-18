#pragma once

#include "sceneObject.hpp"
#include "camera/camera.hpp"
#include <vector>
#include <util/ArenaAllocator.hpp>
#include <cassert>

// reason why we don't use smart pointers for the scene objects is to ensure we can control the memory of the objects in each scene. We can use arena allocations to tightly pack them together in memory.
// scene will also handle cameras. we can add cameras and then set which one we want during rendering
namespace Aero::RT::Scene {
	class scene {
	public:
		scene();
		scene(std::vector<sceneObject> objs);
		~scene();

		// Delete copy operations to prevent dangling pointer bugs
		scene(const scene&) = delete;
		scene& operator=(const scene&) = delete;

		// Enable move operations
		scene(scene&& other) noexcept = default;
		scene& operator=(scene&& other) noexcept = default;

		void add_object(sceneObject obj) {
			objs_.push_back(obj);
		}

		Camera::camera add_camera(Camera::camera cam) {
			cams_.push_back(cam);

			return cam;
		}

		void set_current_camera(Camera::camera cam) {
			current_cam_ = cam;
		}
		
		[[nodiscard]] sceneObject getSceneObj(const size_t index) const { return objs_[index];}
		std::vector<sceneObject>& getSceneObjs() { return objs_; }

		[[nodiscard]] Camera::camera& getCurrentCam() {
			return current_cam_;
		}

		void cleanup();

		Camera::camera& getSceneCam(const size_t index) { return cams_[index];}
	private:
		// just this for now
		Utils::ArenaAllocator allocator_;
		std::vector<sceneObject> objs_;
		std::vector<Camera::camera> cams_;
		Camera::camera current_cam_;
		bool isInit_ = false;
		bool isCleaned_ = false;
	};
}