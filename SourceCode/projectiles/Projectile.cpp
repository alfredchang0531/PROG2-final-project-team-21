#include "Projectile.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../shapes/Circle.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace ProjectileSetting {
	/**
	 * @brief A reflected shot flies back this many times faster.
	 */
	constexpr double reflect_speed_factor = 2;
}

Projectile::Projectile(const Point &pos, double angle, double speed, double range,
	int damage, Faction faction, double radius, int pierce) :
	angle(angle), vx(std::cos(angle) * speed), vy(std::sin(angle) * speed),
	full_range(range), remaining_range(range), damage(damage), pierce_left(pierce), faction(faction), alive(true) {
	shape.reset(new Circle{pos.x, pos.y, radius});
}

void
Projectile::update() {
	if(!alive) return;
	DataCenter *DC = DataCenter::get_instance();
	const double dx = vx / DC->FPS;
	const double dy = vy / DC->FPS;
	shape->update_center_x(shape->center_x() + dx);
	shape->update_center_y(shape->center_y() + dy);
	remaining_range -= std::sqrt(dx * dx + dy * dy);
	// gone after its range, or once it leaves the world
	const Point p = get_position();
	const bool outside = p.x < 0 || p.y < 0 || p.x > DC->world_width || p.y > DC->world_height;
	if(remaining_range <= 0 || outside) destroy();
}

bool
Projectile::hits(const Entity &target) const {
	return shape->overlap(*target.shape);
}

Point
Projectile::get_source() const {
	return GameMath::offset(get_position(), angle, -100);
}

void
Projectile::after_hit(const Entity &target, HitResult result) {
	switch(result) {
		case HitResult::IGNORED: return;
		case HitResult::BLOCKED: destroy(); return;
		case HitResult::HIT: break;
	}
	remember_hit(target);
	if(pierce_left > 0) --pierce_left;
	else destroy();
}

void
Projectile::reflect(const Entity &blocker, int new_damage) {
	(void)blocker;
	faction = Faction::PLAYER;
	damage = new_damage;
	vx *= -ProjectileSetting::reflect_speed_factor;
	vy *= -ProjectileSetting::reflect_speed_factor;
	angle = std::atan2(vy, vx);
	remaining_range = full_range;
	hit_ids.clear();
}

Point
Projectile::get_position() const {
	return Point{shape->center_x(), shape->center_y()};
}

bool
Projectile::can_hit(const Entity &target) const {
	return alive && std::find(hit_ids.begin(), hit_ids.end(), target.get_id()) == hit_ids.end();
}

void
Projectile::remember_hit(const Entity &target) {
	hit_ids.push_back(target.get_id());
}

void
Projectile::destroy() {
	if(!alive) return;
	alive = false;
	on_destroy();
}

void
Projectile::draw_hitbox() const {
	const Circle *c = static_cast<const Circle*>(shape.get());
	al_draw_circle(c->x, c->y, c->r, al_map_rgb(255, 0, 0), 1);
}
