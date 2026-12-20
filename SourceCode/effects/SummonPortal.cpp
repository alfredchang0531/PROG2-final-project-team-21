#include "SummonPortal.h"
#include "../core/GameMath.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace SummonPortalSetting {
	constexpr double radius = 95;
	/**
	 * @brief The circle reaches its full size after this many frames.
	 */
	constexpr int grow_frames = 60;
	constexpr int rune_count = 8;
	/**
	 * @brief The column of light rises during the last frames.
	 */
	constexpr int beam_frames = 45;
	constexpr double beam_height = 260;
}

SummonPortal::SummonPortal(const Point &pos, int frames) : pos(pos), frames(frames) {}

void
SummonPortal::update() {
	if(timer < frames) ++timer;
}

bool
SummonPortal::is_finished() const {
	return timer >= frames;
}

void
SummonPortal::draw_ground() const {
	using namespace SummonPortalSetting;
	const double grow = std::min(1.0, static_cast<double>(timer) / grow_frames);
	const double r = radius * grow;
	const float pulse = 0.8f + 0.2f * static_cast<float>(std::sin(timer * 0.25));
	// flat circle: the ground is seen from above at an angle, so it is drawn as an ellipse
	al_draw_filled_ellipse(pos.x, pos.y, r, r * 0.55, al_premul_rgba(40, 0, 60, static_cast<int>(170 * pulse)));
	al_draw_filled_ellipse(pos.x, pos.y, r * 0.6, r * 0.33, al_premul_rgba(120, 30, 170, static_cast<int>(110 * pulse)));
	al_draw_ellipse(pos.x, pos.y, r, r * 0.55, al_premul_rgba(200, 90, 255, static_cast<int>(230 * pulse)), 3);
	al_draw_ellipse(pos.x, pos.y, r * 0.8, r * 0.44, al_premul_rgba(170, 70, 230, 160), 2);
	// runes turning around the edge
	const double spin = timer * 0.04;
	for(int i = 0; i < rune_count; ++i) {
		const double a = spin + 2 * GameMath::PI * i / rune_count;
		const double x = pos.x + std::cos(a) * r * 0.9;
		const double y = pos.y + std::sin(a) * r * 0.9 * 0.55;
		al_draw_filled_rectangle(x - 4, y - 4, x + 4, y + 4, al_premul_rgba(230, 160, 255, 220));
	}
}

void
SummonPortal::draw() const {
	using namespace SummonPortalSetting;
	const int start = frames - beam_frames;
	if(timer < start) return;
	const double t = static_cast<double>(timer - start) / beam_frames;
	const double h = beam_height * t;
	const double w = radius * 0.5 * (0.4 + 0.6 * t);
	al_draw_filled_rectangle(pos.x - w, pos.y - h, pos.x + w, pos.y, al_premul_rgba(170, 80, 255, static_cast<int>(90 * t)));
	al_draw_filled_rectangle(pos.x - w * 0.35, pos.y - h, pos.x + w * 0.35, pos.y, al_premul_rgba(240, 210, 255, static_cast<int>(150 * t)));
}
