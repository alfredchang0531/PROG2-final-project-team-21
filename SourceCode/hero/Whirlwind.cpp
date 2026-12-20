#include "Whirlwind.h"
#include "Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../enemies/Enemy.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace WhirlwindSetting {
	constexpr int duration = 180;
	/**
	 * @brief Frames for one full turn of the blade.
	 */
	constexpr int turn_frames = 16;
	/**
	 * @brief The spin reaches this much farther than a slash.
	 */
	constexpr double extra_reach = 45;
	/**
	 * @brief Every hit_gap frames, each enemy in reach takes attack x damage_multiplier (18 hits in all).
	 */
	constexpr int hit_gap = 10;
	constexpr double damage_multiplier = 2;
	/**
	 * @brief Strong enough to interrupt the enemies.
	 */
	constexpr double knockback = 210;
	constexpr double move_factor = 0.7;
	/**
	 * @brief Length of one slash animation of the hero, replayed while spinning.
	 */
	constexpr int animation_frames = 24;
}

Whirlwind::Whirlwind(double start_angle) : Ultimate(WhirlwindSetting::duration), spin(start_angle) {}

double
Whirlwind::reach(const Hero &hero) {
	return hero.stats.melee_range + WhirlwindSetting::extra_reach;
}

int
Whirlwind::hit_damage(const Hero &hero) {
	return static_cast<int>(std::lround(hero.attack_damage() * WhirlwindSetting::damage_multiplier));
}

int
Whirlwind::hit_interval() {
	return WhirlwindSetting::hit_gap;
}

double
Whirlwind::move_speed_factor() const {
	return WhirlwindSetting::move_factor;
}

void
Whirlwind::act(Hero &hero, int elapsed) {
	using namespace WhirlwindSetting;
	// keep the angle in [-PI, PI]
	spin = GameMath::angle_diff(spin + 2 * GameMath::PI / turn_frames, 0);
	// the slash animation, turning with the blade
	if(elapsed % animation_frames == 0) {
		hero.play_attack_animation(combo, spin);
		combo = 3 - combo;
	}
	hero.face_attack(spin);
	if(elapsed % turn_frames == 0)
		SoundCenter::get_instance()->play_effect(Sounds::SWORD_SWING, 0.7f, static_cast<float>(GameMath::random_real(0.9, 1.1)));
	if(elapsed % hit_gap != 0) return;
	DataCenter *DC = DataCenter::get_instance();
	const Point c = hero.get_position();
	const double r = reach(hero);
	const int damage = hit_damage(hero);
	for(Enemy *enemy : DC->enemies) {
		if(enemy->is_dying()) continue;
		const Point e = enemy->get_position();
		if(Point::dist(c, e) > r + enemy->get_radius()) continue;
		enemy->take_damage(damage, GameMath::angle_to(c, e), knockback);
	}
}

void
Whirlwind::draw_ground(const Hero &hero) const {
	const Point c = hero.get_position();
	const double r = reach(hero);
	al_draw_filled_circle(c.x, c.y, r, al_premul_rgba(190, 225, 255, 35));
	al_draw_circle(c.x, c.y, r, al_premul_rgba(210, 235, 255, 120), 2);
}

void
Whirlwind::draw(const Hero &hero) const {
	using namespace WhirlwindSetting;
	const Point c = hero.get_position();
	const double r = reach(hero) - 6;
	// the blade starts outside the hero's body, so the sweep does not cover the hero
	const double inner = 24;
	const float fade = std::min(1.0f, get_frames_left() / 12.0f);
	// two blades opposite each other (the blade turns toward larger angles)
	for(int blade = 0; blade < 2; ++blade) {
		const double head = spin + blade * GameMath::PI;
		// the band swept by the blade, fading behind it
		const int pieces = 12;
		const double piece = 0.13;
		for(int i = 0; i < pieces; ++i) {
			const float k = 1 - static_cast<float>(i) / pieces;
			al_draw_arc(c.x, c.y, (r + inner) / 2, head - (i + 1) * piece, piece,
				al_premul_rgba_f(0.8f, 0.9f, 1, k * k * 0.32f * fade), r - inner);
		}
		// a bright edge on the outside
		for(int i = 0; i < 8; ++i) {
			const float a = (1 - i / 8.0f) * 0.85f * fade;
			al_draw_arc(c.x, c.y, r, head - (i + 1) * 0.16, 0.16, al_premul_rgba_f(1, 1, 1, a), 6 - i * 0.5);
		}
		// the sword: guard, steel blade, light edge
		const Point hilt = GameMath::offset(c, head, inner);
		const Point tip = GameMath::offset(c, head, r);
		const Point guard_a = GameMath::offset(hilt, head + GameMath::PI / 2, 8);
		const Point guard_b = GameMath::offset(hilt, head - GameMath::PI / 2, 8);
		al_draw_line(guard_a.x, guard_a.y, guard_b.x, guard_b.y, al_premul_rgba_f(0.75f, 0.58f, 0.25f, fade), 4);
		al_draw_line(hilt.x, hilt.y, tip.x, tip.y, al_premul_rgba_f(0.72f, 0.77f, 0.85f, fade), 5);
		al_draw_line(hilt.x, hilt.y, tip.x, tip.y, al_premul_rgba_f(1, 1, 1, fade), 1.5f);
	}
}
