#include "Meteor.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace MeteorSetting {
	constexpr double radius = 65;
	/**
	 * @brief The circle is shown for 1 s before the rock lands.
	 */
	constexpr int warning_length = 60;
	/**
	 * @brief The rock can be seen falling during the last frames of the warning, from this high above the ground.
	 */
	constexpr int fall_frames = 22;
	constexpr double fall_height = 460;
	/**
	 * @brief The landing hurts during this many frames.
	 */
	constexpr int impact_frames = 3;
	/**
	 * @brief Frames the blast and the scorch mark stay after landing.
	 */
	constexpr int blast_frames = 36;
	/**
	 * @brief A target is hit when its center is within the circle plus this part of its own radius.
	 */
	constexpr double body_overlap = 0.5;
	constexpr double rock_radius = 15;
}

Meteor::Meteor(const Point &target, int damage) :
	Projectile(target, 0, 0, 1, damage, Faction::ENEMY, MeteorSetting::radius, 0) {}

double
Meteor::blast_radius() {
	return MeteorSetting::radius;
}

int
Meteor::warning_frames() {
	return MeteorSetting::warning_length;
}

bool
Meteor::has_landed() const {
	return timer >= MeteorSetting::warning_length;
}

void
Meteor::update() {
	if(!is_alive()) return;
	if(++timer >= MeteorSetting::warning_length + MeteorSetting::blast_frames) destroy();
	// several meteors land together: one boom is enough
	if(timer == MeteorSetting::warning_length)
		SoundCenter::get_instance()->play_effect(Sounds::EXPLOSION, 0.8f, static_cast<float>(GameMath::random_real(0.9, 1.1)), 0.05);
}

bool
Meteor::hits(const Entity &target) const {
	using namespace MeteorSetting;
	if(timer < warning_length || timer >= warning_length + impact_frames) return false;
	return Point::dist(target.get_position(), get_position()) <= radius + target.get_radius() * body_overlap;
}

void
Meteor::after_hit(const Entity &target, HitResult result) {
	if(result != HitResult::IGNORED) remember_hit(target);
}

void
Meteor::draw_ground() {
	using namespace MeteorSetting;
	const Point p = get_position();
	if(timer < warning_length) {
		// The circle fills from the middle; when it is full the rock lands.
		const double t = static_cast<double>(timer) / warning_length;
		const float blink = (timer / 6) % 2 == 0 ? 1.0f : 0.75f;
		al_draw_filled_circle(p.x, p.y, radius, al_premul_rgba(220, 30, 30, static_cast<int>(55 * blink)));
		al_draw_filled_circle(p.x, p.y, radius * t, al_premul_rgba(230, 25, 20, 150));
		al_draw_circle(p.x, p.y, radius, al_premul_rgba(255, 70, 60, static_cast<int>(220 * blink)), 3);
		// the rock's shadow grows as it comes down
		if(timer >= warning_length - fall_frames) {
			const double f = static_cast<double>(timer - (warning_length - fall_frames)) / fall_frames;
			al_draw_filled_ellipse(p.x, p.y, rock_radius * (0.4 + f), rock_radius * 0.4 * (0.4 + f), al_map_rgba(0, 0, 0, 90));
		}
		return;
	}
	// scorch mark, fading out
	const float a = 1 - static_cast<float>(timer - warning_length) / blast_frames;
	al_draw_filled_ellipse(p.x, p.y, radius * 0.8, radius * 0.55, al_map_rgba_f(0.08f * a, 0.05f * a, 0.03f * a, 0.55f * a));
}

void
Meteor::draw() {
	using namespace MeteorSetting;
	const Point p = get_position();
	if(timer < warning_length) {
		if(timer < warning_length - fall_frames) return;
		// burning rock coming down, with a flame trail above it
		const double f = static_cast<double>(timer - (warning_length - fall_frames)) / fall_frames;
		const double y = p.y - fall_height * (1 - f);
		al_draw_filled_triangle(p.x - rock_radius, y, p.x + rock_radius, y, p.x, y - rock_radius * 4.5, al_premul_rgba(255, 140, 30, 150));
		al_draw_filled_triangle(p.x - rock_radius * 0.6, y, p.x + rock_radius * 0.6, y, p.x, y - rock_radius * 3, al_premul_rgba(255, 230, 120, 200));
		al_draw_filled_circle(p.x, y, rock_radius, al_map_rgb(90, 50, 35));
		al_draw_filled_circle(p.x - 4, y - 4, rock_radius * 0.5, al_map_rgb(140, 80, 50));
		al_draw_circle(p.x, y, rock_radius, al_map_rgb(255, 120, 40), 2);
		return;
	}
	// blast: a bright flash that grows into a ring and fades
	const double t = static_cast<double>(timer - warning_length) / blast_frames;
	const float a = static_cast<float>(1 - t);
	if(t < 0.35) {
		const float flash = static_cast<float>(1 - t / 0.35);
		al_draw_filled_circle(p.x, p.y, radius * (0.6 + t), al_map_rgba_f(1 * flash, 0.75f * flash, 0.3f * flash, flash));
	}
	al_draw_circle(p.x, p.y, radius * (0.7 + 0.6 * t), al_map_rgba_f(1 * a, 0.55f * a, 0.15f * a, a), 6 * a + 1);
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}
