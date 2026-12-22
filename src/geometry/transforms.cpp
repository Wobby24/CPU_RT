 #include "geometry/transforms.hpp"
#include "math/ray.hpp"
#include "math/vec3.hpp"
#include "math/aabb.hpp"
#include "math/interval.hpp"
#include "geometry/hittable.hpp"
#include "util/common.hpp"
#include <memory>
#include <cmath>

namespace Aero::RT::Geometry {

	// Translate //

	translate::translate(std::shared_ptr<hittable> object, const Math::vec3<double>& offset)
		: object_(object), offset_(offset)
	{
		bbox_ = object_->bounding_box() + offset_;
	}

	bool translate::hit(const Math::ray& r, Math::interval ray_t, hit_record& rec) const {
		// Move the ray backwards by the offset ]
		Math::ray offset_r(r.origin() - offset_, r.direction(), r.time());

		// Determine whether an intersection exists along the offset ray (and if so, where)
		if (!object_->hit(offset_r, ray_t, rec))
			return false;

		// Move the intersection point forwards by the offset
		rec.p += offset_;

		return true;
	}

	Math::aabb translate::bounding_box() const {
		return bbox_;
	}

	// Rotate_x //

	rotate_x::rotate_x(std::shared_ptr<hittable> object, double angle) : object_(object) {
		// theta is just the angle btw, often used to show an unknown angle or one that can change
		auto radians = degrees_to_radians(angle);
		sin_theta_ = std::sin(radians);
		cos_theta_ = std::cos(radians);
		bbox_ = object_->bounding_box();

		Math::point3 min(infinity, infinity, infinity);
		Math::point3 max(-infinity, -infinity, -infinity);

		// run loop 8 times for each corner of our box
		for (int i = 0; i < 2; i++) {
			for (int j = 0; j < 2; j++) {
				for (int k = 0; k < 2; k++) {
					// interpolate corner position from min/max bounds using 0/1 flags (i, j, k).
					// we dont just store the coordinates of the corners in aabb, rather, we store a min and max along x, y, and z
					// i picks left or right wall, left = x.min, right x.max
					// j picks top or bottom
					// k picks back or front
					// we interpolate those so that way we can choose what we are rotating
					// so like we just loop over each one, using either the min value of the coordinate, or the max vcalue of it, and mixing all of them together gets you each corner
					// computed
					auto x = i * bbox_.x.max + (1 - i) * bbox_.x.min;
					auto y = j * bbox_.y.max + (1 - j) * bbox_.y.min;
					auto z = k * bbox_.z.max + (1 - k) * bbox_.z.min;

					auto newy = cos_theta_ * y - sin_theta_ * z;
					auto newz = sin_theta_ * y + cos_theta_ * z;

					Math::vec3<double> tester(x, newy, newz);

					for (int c = 0; c < 3; c++) {
						min[c] = std::fmin(min[c], tester[c]);
						max[c] = std::fmax(max[c], tester[c]);
					}
				}
			}
		}

		bbox_ = Math::aabb(min, max);
	}

	bool rotate_x::hit(const Math::ray& r, Math::interval ray_t, hit_record& rec) const {
		// Transform the ray from world space to object space
		// here we are basically undoing the rotation of the object ONTO the ray so it lines up with the original object
		// to undo the rotation math, simply plug in -theta to the normal rotation math
		// to find the inverse, just flip the signs on the sin terms and keep everything the same
		// btw, flipping the sign on sin and plugging in negative theta do the exact same thing, look into their equivalence

		auto origin = Math::point3(r.origin().x(),
			(cos_theta_ * r.origin().y()) + (sin_theta_ * r.origin().z()),
			(-sin_theta_ * r.origin().y()) + (cos_theta_ * r.origin().z())
		);

		auto direction = Math::vec3<double>(r.direction().x(),
			(cos_theta_ * r.direction().y()) + (sin_theta_ * r.direction().z()),
			(-sin_theta_ * r.direction().y()) + (cos_theta_ * r.direction().z())
		);

		Math::ray rotated_r(origin, direction, r.time());

		// Determine whether an intersection exists in object space (and if so, where);

		if (!object_->hit(rotated_r, ray_t, rec))
			return false;

		// Transform the intersection from object space back to world space
		// rotated the ray back to the rotated box to match for hit
		rec.p = Math::point3(rec.p.x(),
			(cos_theta_ * rec.p.y()) - (sin_theta_ * rec.p.z()),
			(sin_theta_ * rec.p.y()) + (cos_theta_ * rec.p.z())
		);

		rec.normal = Math::vec3<double>(rec.normal.x(),
			(cos_theta_ * rec.normal.y()) - (sin_theta_ * rec.normal.z()),
			(sin_theta_ * rec.normal.y()) + (cos_theta_ * rec.normal.z())
		);

		return true;
	}

	Math::aabb rotate_x::bounding_box() const {
		return bbox_;
	}

	// Rotate_y // 

	rotate_y::rotate_y(std::shared_ptr<hittable> object, double angle) : object_(object) {
		// theta is just the angle btw, often used to show an unknown angle or one that can change
		auto radians = degrees_to_radians(angle);
		sin_theta_ = std::sin(radians);
		cos_theta_ = std::cos(radians);
		bbox_ = object_->bounding_box();

		Math::point3 min(infinity, infinity, infinity);
		Math::point3 max(-infinity, -infinity, -infinity);

		// this is the math to compute the new bounding box
		// Basically, we take each point of the bounding box (8), and we do some matrix math
		// the axis coordinate on which we rotate does not have its value change, rather, the other 2 coordinates change.
		// We multiply the rows by the value corresponding with it (top = x, bottom = z), and that is the value
		// column simply tells you what coordinate
		for (int i = 0; i < 2; i++) {
			for (int j = 0; j < 2; j++) {
				for (int k = 0; k < 2; k++) {
					auto x = i * bbox_.x.max + (1 - i) * bbox_.x.min;
					auto y = j * bbox_.y.max + (1 - j) * bbox_.y.min;
					auto z = k * bbox_.z.max + (1 - k) * bbox_.z.min;

					auto newx = cos_theta_ * x + sin_theta_ * z;
					auto newz = -sin_theta_ * x + cos_theta_ * z;

					Math::vec3<double> tester(newx, y, newz);

					for (int c = 0; c < 3; c++) {
						min[c] = std::fmin(min[c], tester[c]);
						max[c] = std::fmax(max[c], tester[c]);
					}
				}
			}
		}

		bbox_ = Math::aabb(min, max);
	}

	bool rotate_y::hit(const Math::ray& r, Math::interval ray_t, hit_record& rec) const {
		// Transform the ray from world space to object space
		// here we are basically undoing the rotation of the object ONTO the ray so it lines up with the original object
		// to undo the rotation math, simply plug in -theta to the normal rotation math
// auto newx = cos_theta_ * x + sin_theta_ * z;
		// auto newz = -sin_theta_ * x + cos_theta_ * z;
		auto origin = Math::point3((cos_theta_ * r.origin().x()) - (sin_theta_ * r.origin().z()),
			r.origin().y(),
			(sin_theta_ * r.origin().x()) + (cos_theta_ * r.origin().z())
		);

		auto direction = Math::vec3<double>((cos_theta_ * r.direction().x()) - (sin_theta_ * r.direction().z()),
			r.direction().y(),
			(sin_theta_ * r.direction().x()) + (cos_theta_ * r.direction().z())
		);

		Math::ray rotated_r(origin, direction, r.time());

		// Determine whether an intersection exists in object space (and if so, where);

		if (!object_->hit(rotated_r, ray_t, rec))
			return false;

		// Transform the intersection from object space back to world space
		// rotated the ray back to the rotated box to match for hit
		rec.p = Math::point3((cos_theta_ * rec.p.x()) + (sin_theta_ * rec.p.z()),
			rec.p.y(),
			(-sin_theta_ * rec.p.x()) + (cos_theta_ * rec.p.z())
		);

		rec.normal = Math::vec3<double>((cos_theta_ * rec.normal.x()) + (sin_theta_ * rec.normal.z()),
			rec.normal.y(),
			(-sin_theta_ * rec.normal.x()) + (cos_theta_ * rec.normal.z())
		);

		return true;
	}

	Math::aabb rotate_y::bounding_box() const {
		return bbox_;
	}

	// Rotate Z //

	rotate_z::rotate_z(std::shared_ptr<hittable> object, double angle) : object_(object) {
		// theta is just the angle btw, often used to show an unknown angle or one that can change
		auto radians = degrees_to_radians(angle);
		sin_theta_ = std::sin(radians);
		cos_theta_ = std::cos(radians);
		bbox_ = object_->bounding_box();

		Math::point3 min(infinity, infinity, infinity);
		Math::point3 max(-infinity, -infinity, -infinity);

		// this is the math to compute the new bounding box
		// Basically, we take each point of the bounding box (8), and we do some matrix math
		// the axis coordinate on which we rotate does not have its value change, rather, the other 2 coordinates change.
		// We multiply the rows by the value corresponding with it (top = x, bottom = z), and that is the value
		// column simply tells you what coordinate
		for (int i = 0; i < 2; i++) {
			for (int j = 0; j < 2; j++) {
				for (int k = 0; k < 2; k++) {
					auto x = i * bbox_.x.max + (1 - i) * bbox_.x.min;
					auto y = j * bbox_.y.max + (1 - j) * bbox_.y.min;
					auto z = k * bbox_.z.max + (1 - k) * bbox_.z.min;

					auto newx = cos_theta_ * x - sin_theta_ * y;
					auto newy = sin_theta_ * x + cos_theta_ * y;

					Math::vec3<double> tester(newx, newy, z);

					for (int c = 0; c < 3; c++) {
						min[c] = std::fmin(min[c], tester[c]);
						max[c] = std::fmax(max[c], tester[c]);
					}
				}
			}
		}

		bbox_ = Math::aabb(min, max);
	}

	bool rotate_z::hit(const Math::ray& r, Math::interval ray_t, hit_record& rec) const {
		// Transform the ray from world space to object space
		// here we are basically undoing the rotation of the object ONTO the ray so it lines up with the original object
		// to undo the rotation math, simply plug in -theta to the normal rotation math
		// cos_theta_ * x - sin_theta_ * y;
		// sin_theta_ * x + cos_theta_ * y;

		auto origin = Math::point3((cos_theta_ * r.origin().x()) + (sin_theta_ * r.origin().y()),
			(-sin_theta_ * r.origin().x()) + (cos_theta_ * r.origin().y()),
			r.origin().z()
		);

		auto direction = Math::vec3<double>((cos_theta_ * r.direction().x()) + (sin_theta_ * r.direction().y()),
			(-sin_theta_ * r.direction().x()) + (cos_theta_ * r.direction().y()),
			r.direction().z()
		);

		Math::ray rotated_r(origin, direction, r.time());

		// Determine whether an intersection exists in object space (and if so, where);

		if (!object_->hit(rotated_r, ray_t, rec))
			return false;

		// Transform the intersection from object space back to world space
		// rotated the ray back to the rotated box to match for hit
		// cos_theta_ * x - sin_theta_ * y;
		// sin_theta_ * x + cos_theta_ * y;

		rec.p = Math::point3((cos_theta_ * rec.p.x()) - (sin_theta_ * rec.p.y()),
			(sin_theta_ * rec.p.x()) + (cos_theta_ * rec.p.y()),
			rec.p.z()
		);

		rec.normal = Math::vec3<double>((cos_theta_ * rec.normal.x()) - (sin_theta_ * rec.normal.y()),
			(sin_theta_ * rec.normal.x()) + (cos_theta_ * rec.normal.y()),
			rec.normal.z()
		);

		return true;
	}

	Math::aabb rotate_z::bounding_box() const {
		return bbox_;
	}
 }

