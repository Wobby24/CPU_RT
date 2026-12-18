#include "scene/scene.hpp"
#include "scene/sceneObject.hpp"
#include <vector>

// literally nothing to do here for now
// allocate 64kb for testing room
namespace Aero::RT::Scene {
	scene::scene() : allocator_(64000), isCleaned_(false) {
		isInit_ = true;
	}

	scene::scene(std::vector<sceneObject> objs)
		: allocator_(64000), isCleaned_(false), isInit_(false) {

		objs_.reserve(objs.size());
		objs_ = objs;

		isInit_ = true;
	}

	scene::~scene() {
		if (isInit_ && !isCleaned_) {
			cleanup();
		}
		else {
			return;
		}
	}

	void scene::cleanup() {
		// remove everything from arena allocator
		allocator_.release();
	}
}
