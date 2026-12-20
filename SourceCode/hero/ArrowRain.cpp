#include "ArrowRain.h"
#include "Hero.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../effects/FallingArrow.h"
#include "../enemies/Enemy.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>

// fixed settings
namespace ArrowRainSetting {
	constexpr int duration = 180;
	constexpr double rain_radius = 200;
	/**
	 * @brief Every hit_gap frames, each enemy in the circle takes attack x damage_multiplier
	 * (18 hits in all). The first hit comes when the first arrows land.
	 */
	constexpr int hit_gap = 10;
	constexpr int first_hit = 9;
	constexpr double damage_multiplier = 1.2;
	/**
	 * @brief A small push downward: the arrows come from above.
	 */
	constexpr double knockback = 60;
	constexpr int arrows_per_frame = 2;
	/**
	 * @brief How quickly the circle catches up with the cursor (part of the distance per frame).
	 */
	constexpr double follow = 0.2;
	constexpr int sound_interval = 6;
}

ArrowRain::ArrowRain(const Point &center) : Ultimate(ArrowRainSetting::duration), center(center) {}

double
ArrowRain::radius() {
	return ArrowRainSetting::rain_radius;
}

int
ArrowRain::hit_damage(const Hero &hero) {
	return static_cast<int>(std::lround(hero.attack_damage() * ArrowRainSetting::damage_multiplier));
}

int
ArrowRain::hit_interval() {
	return ArrowRainSetting::hit_gap;
}

void
ArrowRain::act(Hero &hero, int elapsed) {
	using namespace ArrowRainSetting;
	DataCenter *DC = DataCenter::get_instance();
	// follow the cursor
	const Point mouse = DC->camera->screen_to_world(DC->mouse);
	center.x += (mouse.x - center.x) * follow;
	center.y += (mouse.y - center.y) * follow;
	// new arrows at random spots, spread evenly over the circle
	for(int i = 0; i < arrows_per_frame; ++i) {
		const double r = rain_radius * std::sqrt(GameMath::random_real(0, 1));
		DC->effects.push_back(new FallingArrow(GameMath::offset(center, GameMath::random_real(0, 2 * GameMath::PI), r)));
	}
	if(elapsed % sound_interval == 0)
		SoundCenter::get_instance()->play_effect(Sounds::ARROW, 0.35f, static_cast<float>(GameMath::random_real(0.85, 1.15)));
	if(elapsed < first_hit || (elapsed - first_hit) % hit_gap != 0) return;
	const int damage = hit_damage(hero);
	for(Enemy *enemy : DC->enemies) {
		if(enemy->is_dying()) continue;
		if(Point::dist(enemy->get_position(), center) > rain_radius + enemy->get_radius() * 0.5) continue;
		enemy->take_damage(damage, GameMath::PI / 2, knockback);
	}
}

void
ArrowRain::draw_ground(const Hero &hero) const {
	(void)hero;
	using namespace ArrowRainSetting;
	// pale circle with a turning dashed edge
	const double t = get_duration() - get_frames_left();
	const float fade = std::min(1.0f, get_frames_left() / 15.0f);
	al_draw_filled_circle(center.x, center.y, rain_radius, al_premul_rgba_f(0.75f, 0.85f, 1.0f, 0.12f * fade));
	const int dashes = 24;
	const double step = 2 * GameMath::PI / dashes;
	for(int i = 0; i < dashes; ++i) {
		const double a = i * step + t * 0.02;
		al_draw_arc(center.x, center.y, rain_radius, a, step * 0.55, al_premul_rgba_f(0.85f, 0.95f, 1.0f, 0.7f * fade), 3);
	}
}
