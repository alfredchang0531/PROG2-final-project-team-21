#include "SwordWave.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>

// fixed settings
namespace SwordWaveSetting {
	constexpr double speed = 520;
	constexpr double range = 420;
	constexpr double radius = 26;
	/**
	 * @brief Number of extra enemies it passes through: enough to never stop.
	 */
	constexpr int pierce = 1000;
	/**
	 * @brief The crescent covers twice this angle, like the slash.
	 */
	constexpr double half_angle_deg = 55;
	/**
	 * @brief The arcs are centered this far behind the hit box, so they bulge forward.
	 */
	constexpr double arc_back = 16;
	constexpr double arc_radius = 36;
	/**
	 * @brief The wave fades out during its last this many pixels.
	 */
	constexpr double fade_distance = 120;
}

SwordWave::SwordWave(const Point &pos, double angle, int damage) :
	Projectile(pos, angle, SwordWaveSetting::speed, SwordWaveSetting::range, damage,
		Faction::PLAYER, SwordWaveSetting::radius, SwordWaveSetting::pierce) {}

void
SwordWave::draw() {
	using namespace SwordWaveSetting;
	const Point c = GameMath::offset(get_position(), angle, -arc_back);
	const double half = GameMath::deg_to_rad(half_angle_deg);
	const double start = angle - half;
	// 1 while flying, falling to 0 over the last part of the range. Colors are premultiplied by alpha.
	const float a = static_cast<float>(std::max(0.0, std::min(1.0, remaining_range / fade_distance)));
	al_draw_arc(c.x, c.y, arc_radius, start, 2 * half, al_map_rgba_f(0.35f * a, 0.6f * a, 0.9f * a, 0.45f * a), 12);
	al_draw_arc(c.x, c.y, arc_radius, start, 2 * half, al_map_rgba_f(0.9f * a, 0.97f * a, a, a), 5);
	al_draw_arc(c.x, c.y, arc_radius - 9, start + half * 0.25, 1.5 * half, al_map_rgba_f(0.6f * a, 0.8f * a, a, 0.7f * a), 3);
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}
