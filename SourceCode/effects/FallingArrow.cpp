#include "FallingArrow.h"
#include "../core/GameMath.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace FallingArrowSetting {
	constexpr int fall_frames = 10;
	constexpr int stuck_frames = 30;
	/**
	 * @brief The arrow starts this far above its spot.
	 */
	constexpr double fall_height = 240;
	constexpr double max_tilt_deg = 12;
	constexpr double length = 26;
	/**
	 * @brief Part of the arrow that sinks into the ground.
	 */
	constexpr double sunk = 9;
}

FallingArrow::FallingArrow(const Point &target) :
	target(target),
	tilt(GameMath::deg_to_rad(GameMath::random_real(-FallingArrowSetting::max_tilt_deg, FallingArrowSetting::max_tilt_deg))) {}

void
FallingArrow::update() {
	++age;
}

bool
FallingArrow::has_landed() const {
	return age >= FallingArrowSetting::fall_frames;
}

bool
FallingArrow::is_finished() const {
	return age >= FallingArrowSetting::fall_frames + FallingArrowSetting::stuck_frames;
}

/**
 * @brief An arrow pointing along `angle` with its tip at `tip`: shaft, feathers, and the head unless it is buried.
 */
static void
draw_arrow(const Point &tip, double angle, double length, float alpha, bool head) {
	using GameMath::offset;
	const Point tail = offset(tip, angle, -length);
	const Point head_base = head ? offset(tip, angle, -8) : tip;
	const double side = angle + GameMath::PI / 2;
	al_draw_line(tail.x, tail.y, head_base.x, head_base.y, al_map_rgba_f(0.47f * alpha, 0.32f * alpha, 0.18f * alpha, alpha), 3);
	if(head) {
		const Point h1 = offset(head_base, side, 4.5), h2 = offset(head_base, side, -4.5);
		al_draw_filled_triangle(tip.x, tip.y, h1.x, h1.y, h2.x, h2.y, al_map_rgba_f(0.85f * alpha, 0.85f * alpha, 0.9f * alpha, alpha));
	}
	const Point f = offset(tail, angle, 6);
	const Point f1 = offset(tail, side, 4), f2 = offset(tail, side, -4);
	const ALLEGRO_COLOR feather = al_map_rgba_f(0.95f * alpha, 0.95f * alpha, 0.95f * alpha, alpha);
	al_draw_line(f.x, f.y, f1.x, f1.y, feather, 2);
	al_draw_line(f.x, f.y, f2.x, f2.y, feather, 2);
}

void
FallingArrow::draw() const {
	using namespace FallingArrowSetting;
	if(has_landed()) return;
	// falls faster and faster
	const double t = static_cast<double>(age) / fall_frames;
	const double height = fall_height * (1 - t * t);
	const double angle = GameMath::PI / 2 + tilt;
	const Point tip{target.x - std::cos(angle) * height, target.y - std::sin(angle) * height};
	draw_arrow(tip, angle, length, 1, true);
}

void
FallingArrow::draw_ground() const {
	using namespace FallingArrowSetting;
	if(!has_landed()) {
		// a shadow that grows as the arrow comes down
		const double t = static_cast<double>(age) / fall_frames;
		al_draw_filled_ellipse(target.x, target.y, 2 + 4 * t, 1 + 1.5 * t, al_premul_rgba(0, 0, 0, static_cast<int>(40 + 60 * t)));
		return;
	}
	// stuck in the ground, fading out over its last frames
	const int left = fall_frames + stuck_frames - age;
	const float a = std::min(1.0f, left / 12.0f);
	const double angle = GameMath::PI / 2 + tilt;
	al_draw_filled_ellipse(target.x, target.y + 1, 5, 2, al_premul_rgba_f(0, 0, 0, 0.3f * a));
	draw_arrow(target, angle, length - sunk, a, false);
}
