#include "HealEffect.h"
#include <allegro5/allegro_primitives.h>

// fixed settings
namespace HealEffectSetting {
	constexpr int duration = 45;
	constexpr double rise = 60;
	/**
	 * @brief Where the plus signs start, relative to the center.
	 */
	constexpr double offsets[][2] = {
		{-26, 0}, {0, -18}, {24, 6}, {-10, 20}, {14, -40}
	};
	constexpr int count = sizeof(offsets) / sizeof(offsets[0]);
	constexpr double arm = 7, thickness = 3;
}

HealEffect::HealEffect(const Point &pos) : pos(pos), timer(HealEffectSetting::duration) {}

void
HealEffect::update() {
	if(timer > 0) --timer;
}

bool
HealEffect::is_finished() const {
	return timer == 0;
}

void
HealEffect::draw() const {
	using namespace HealEffectSetting;
	// 0 at the start, 1 at the end
	const double t = 1 - static_cast<double>(timer) / duration;
	const float a = static_cast<float>(1 - t);
	const ALLEGRO_COLOR color = al_map_rgba_f(0.35f * a, 1 * a, 0.45f * a, a);
	for(int i = 0; i < count; ++i) {
		const double x = pos.x + offsets[i][0];
		// each sign starts a little later than the one before
		const double y = pos.y + offsets[i][1] - rise * t - 4 * i;
		al_draw_filled_rectangle(x - arm, y - thickness, x + arm, y + thickness, color);
		al_draw_filled_rectangle(x - thickness, y - arm, x + thickness, y + arm, color);
	}
}
