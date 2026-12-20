#include "DarkOrb.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>

// fixed settings
namespace DarkOrbSetting {
	constexpr double speed = 240;
	constexpr double range = 900;
	constexpr double radius = 10;
	/**
	 * @brief The trail is this many fading circles behind the orb, this far apart.
	 */
	constexpr int trail_count = 3;
	constexpr double trail_gap = 9;
}

DarkOrb::DarkOrb(const Point &pos, double angle, int damage) :
	Projectile(pos, angle, DarkOrbSetting::speed, DarkOrbSetting::range, damage, Faction::ENEMY, DarkOrbSetting::radius, 0) {}

void
DarkOrb::update() {
	Projectile::update();
	++age;
}

void
DarkOrb::draw() {
	using namespace DarkOrbSetting;
	const Point p = get_position();
	// purple for the boss, blue once the hero sent it back (colors are premultiplied by alpha)
	const bool mine = (faction == Faction::PLAYER);
	const float r = mine ? 0.35f : 0.7f, g = mine ? 0.7f : 0.3f, b = 1;
	const float pulse = 0.85f + 0.15f * static_cast<float>(std::sin(age * 0.4));
	for(int i = trail_count; i >= 1; --i) {
		const Point t = GameMath::offset(p, angle, -trail_gap * i);
		const float a = 0.35f * (1 - static_cast<float>(i) / (trail_count + 1));
		al_draw_filled_circle(t.x, t.y, radius * (1 - 0.18 * i), al_map_rgba_f(r * a, g * a, b * a, a));
	}
	const float glow = 0.35f * pulse;
	al_draw_filled_circle(p.x, p.y, radius + 7, al_map_rgba_f(r * glow, g * glow, b * glow, glow));
	al_draw_filled_circle(p.x, p.y, radius, al_map_rgba_f(r, g, b, 1));
	al_draw_filled_circle(p.x, p.y, radius * 0.45, al_map_rgb(255, 255, 255));
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}
