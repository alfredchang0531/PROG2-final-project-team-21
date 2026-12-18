#include "Pickup.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../shapes/Circle.h"
#include <algorithm>
#include <cmath>

// fixed settings
namespace PickupSetting {
	/**
	 * @brief A pickup starts flying to the hero when the hero is this close (center to center).
	 */
	constexpr double magnet_range = 110;
	/**
	 * @brief Flying speed when the pickup starts moving, its acceleration, and its top speed (pixels per second).
	 */
	constexpr double start_speed = 150;
	constexpr double acceleration = 1800;
	constexpr double max_speed = 900;
	/**
	 * @brief Pickups that disappear by themselves blink during this many last frames.
	 */
	constexpr int blink_frames = 180;
	constexpr double bob_height = 3;
}

Pickup::Pickup(const Point &pos, double radius) :
	bob_phase(GameMath::random_real(0, 2 * GameMath::PI)) {
	shape.reset(new Circle{pos.x, pos.y, radius});
}

Point
Pickup::get_position() const {
	return Point{shape->center_x(), shape->center_y()};
}

/**
 * @details A pickup that is flying to the hero never disappears, so the hero always gets it.
 */
void
Pickup::update() {
	using namespace PickupSetting;
	if(finished) return;
	++age;
	const int life = lifetime();
	if(life >= 0 && age >= life && !attracted) {
		finished = true;
		return;
	}
	DataCenter *DC = DataCenter::get_instance();
	Hero *hero = DC->hero;
	if(hero == nullptr || hero->is_dead()) return;
	if(!wanted_by(*hero)) {
		attracted = false;
		return;
	}
	Point p = get_position();
	const Point h = hero->get_position();
	const double d = Point::dist(p, h);
	if(!attracted && d <= magnet_range) {
		attracted = true;
		speed = start_speed;
	}
	if(attracted) {
		speed = std::min(max_speed, speed + acceleration / DC->FPS);
		const double step = speed / DC->FPS;
		p = (d <= step) ? h : GameMath::offset(p, GameMath::angle_to(p, h), step);
		shape->update_center_x(p.x);
		shape->update_center_y(p.y);
	}
	const double touch = hero->get_radius() + static_cast<const Circle*>(shape.get())->r;
	if(Point::dist(p, h) <= touch) {
		on_collect(*hero);
		finished = true;
	}
}

double
Pickup::bob() const {
	return std::sin(age * 0.08 + bob_phase) * PickupSetting::bob_height;
}

bool
Pickup::visible() const {
	const int life = lifetime();
	if(life < 0 || attracted || life - age > PickupSetting::blink_frames) return true;
	return (age / 6) % 2 == 0;
}
