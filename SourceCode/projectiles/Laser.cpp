#include "Laser.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include <allegro5/allegro_primitives.h>

// fixed settings
namespace LaserSetting {
	constexpr double length = 700;
	/**
	 * @brief Half of the width that hurts.
	 */
	constexpr double half_width = 7;
	/**
	 * @brief Frames the beam stays (0.3 s).
	 */
	constexpr int duration = 18;
	constexpr double glow_width = 18;
	constexpr double core_width = 4;
}

Laser::Laser(const Point &origin, double angle, int damage) :
	Projectile(origin, angle, 0, LaserSetting::length, damage, Faction::ENEMY, LaserSetting::half_width, 0),
	timer(LaserSetting::duration) {}

double
Laser::length() {
	return LaserSetting::length;
}

Point
Laser::get_end() const {
	return GameMath::offset(get_position(), angle, LaserSetting::length);
}

void
Laser::update() {
	if(--timer <= 0) destroy();
}

bool
Laser::hits(const Entity &target) const {
	const double d = GameMath::dist_to_segment(target.get_position(), get_position(), get_end());
	return d <= target.get_radius() + LaserSetting::half_width;
}

void
Laser::after_hit(const Entity &target, HitResult result) {
	// The beam stays; it just never hurts the same target twice.
	if(result != HitResult::IGNORED) remember_hit(target);
}

void
Laser::draw() {
	using namespace LaserSetting;
	const Point a = get_position();
	const Point b = get_end();
	// 1 when fired, 0 when gone. Colors are premultiplied by alpha.
	const float t = static_cast<float>(timer) / duration;
	const float glow = 0.55f * t;
	al_draw_line(a.x, a.y, b.x, b.y, al_map_rgba_f(1 * glow, 0.2f * glow, 0.35f * glow, glow), glow_width * (0.5 + 0.5 * t));
	al_draw_line(a.x, a.y, b.x, b.y, al_map_rgba_f(t, t, t, t), core_width);
	al_draw_filled_circle(a.x, a.y, glow_width * 0.6, al_map_rgba_f(t, 0.5f * t, 0.6f * t, t));
	if(DataCenter::get_instance()->debug_mode) {
		const double side = angle + GameMath::PI / 2;
		const Point a1 = GameMath::offset(a, side, half_width), a2 = GameMath::offset(a, side, -half_width);
		const Point b1 = GameMath::offset(b, side, half_width), b2 = GameMath::offset(b, side, -half_width);
		al_draw_line(a1.x, a1.y, b1.x, b1.y, al_map_rgb(255, 0, 0), 1);
		al_draw_line(a2.x, a2.y, b2.x, b2.y, al_map_rgb(255, 0, 0), 1);
	}
}
