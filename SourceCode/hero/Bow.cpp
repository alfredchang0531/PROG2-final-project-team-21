#include "Bow.h"
#include "Hero.h"
#include "ArrowRain.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../projectiles/Arrow.h"
#include <allegro5/allegro_primitives.h>

// fixed settings
namespace BowSetting {
	/**
	 * @brief Frames between shots at attack speed 1.
	 */
	constexpr int base_cooldown = 24;
	constexpr double arrow_speed = 700;
	constexpr double arrow_range = 520;
	/**
	 * @brief Aimed arrows fly this much faster and farther.
	 */
	constexpr double aim_speed_bonus = 1.5;
	constexpr double aim_range_bonus = 1.5;
	constexpr double aim_move_factor = 0.5;
	/**
	 * @brief Extra arrows of a volley (Multishot, Back Shot) fan out this far apart:
	 * one side, then the other, then twice as far out.
	 */
	constexpr double spread_deg = 12;
	/**
	 * @brief Arrows leave at a random angle up to this far to either side of their line.
	 * Only the first arrow of a volley flies straight, and only while aiming.
	 */
	constexpr double dispersion_deg = 7;
	/**
	 * @brief Arrows start this far from the hero's center.
	 */
	constexpr double muzzle_distance = 20;
	constexpr double bow_radius = 18;
	constexpr double bow_half_angle_deg = 65;
	constexpr int release_frames = 8;
	constexpr double aim_line_length = 320;
}

void
Bow::update(Hero &hero, bool primary, bool secondary) {
	using namespace BowSetting;
	if(cooldown > 0) --cooldown;
	if(release_timer > 0) --release_timer;
	aiming = secondary;
	if(!primary || cooldown > 0) return;

	DataCenter *DC = DataCenter::get_instance();
	const HeroStats &s = hero.stats;
	const double speed = arrow_speed * (aiming ? aim_speed_bonus : 1);
	const double range = arrow_range * (aiming ? aim_range_bonus : 1);
	const int damage = hero.attack_damage() * ((aiming && s.aim_double_damage) ? 2 : 1);
	const double aim = hero.get_aim_angle();
	const double spread = GameMath::deg_to_rad(spread_deg);
	const double dispersion = GameMath::deg_to_rad(dispersion_deg);
	// A volley of `count` arrows: the first one flies along center_angle, the extras fan out to alternating sides
	// (12 deg on a random side, 12 deg on the other, then 24 deg, ...).
	// Every arrow is scattered by its own random amount, except the first one while aiming:
	// aiming gives one precise arrow, and the extras still spread out to cover the area around it.
	auto volley = [&](int count, double center_angle) {
		const int first_side = (GameMath::random_int(0, 1) == 0) ? 1 : -1;
		for(int i = 0; i < count; ++i) {
			const int side = (i % 2 == 1) ? first_side : -first_side;
			double a = center_angle + side * spread * ((i + 1) / 2);
			if(i > 0 || !aiming) a += GameMath::random_real(-dispersion, dispersion);
			const Point start = GameMath::offset(hero.get_position(), a, muzzle_distance);
			DC->projectiles.push_back(new Arrow(start, a, speed, range, damage, s.arrow_pierce));
		}
	};
	volley(s.front_arrows, aim);
	volley(s.back_arrows, aim + GameMath::PI);

	cooldown = cooldown_frames(base_cooldown, hero.attack_speed());
	release_timer = release_frames;
	SoundCenter::get_instance()->play_effect(Sounds::ARROW);
}

void
Bow::draw(const Hero &hero) const {
	using namespace BowSetting;
	using GameMath::offset;
	const double aim = hero.get_aim_angle();
	const double half = GameMath::deg_to_rad(bow_half_angle_deg);
	const Point center = offset(hero.get_position(), aim, 2);
	// limbs: an arc bulging toward the mouse
	al_draw_arc(center.x, center.y, bow_radius, aim - half, 2 * half, al_map_rgb(110, 70, 35), 4);
	// string: pulled back while aiming, straight otherwise
	const Point end1 = offset(center, aim - half, bow_radius);
	const Point end2 = offset(center, aim + half, bow_radius);
	const ALLEGRO_COLOR string_color = al_map_rgb(230, 230, 230);
	if(aiming && release_timer == 0) {
		const Point pull = offset(center, aim, bow_radius * std::cos(half) - 10);
		al_draw_line(end1.x, end1.y, pull.x, pull.y, string_color, 1.5);
		al_draw_line(end2.x, end2.y, pull.x, pull.y, string_color, 1.5);
		// nocked arrow
		const Point tip = offset(pull, aim, 30);
		al_draw_line(pull.x, pull.y, tip.x, tip.y, al_map_rgb(120, 82, 45), 3);
	} else {
		al_draw_line(end1.x, end1.y, end2.x, end2.y, string_color, 1.5);
	}
	// dashed aim line
	if(aiming) {
		const ALLEGRO_COLOR c = al_premul_rgba(255, 255, 255, 140);
		for(double d = 40; d < aim_line_length; d += 22) {
			const Point a = offset(hero.get_position(), aim, d);
			const Point b = offset(hero.get_position(), aim, d + 11);
			al_draw_line(a.x, a.y, b.x, b.y, c, 2);
		}
	}
}

Ultimate *
Bow::create_ultimate(const Hero &hero) const {
	(void)hero;
	DataCenter *DC = DataCenter::get_instance();
	return new ArrowRain(DC->camera->screen_to_world(DC->mouse));
}

void
Bow::reset() {
	Weapon::reset();
	aiming = false;
	release_timer = 0;
}

double
Bow::move_speed_factor() const {
	return aiming ? BowSetting::aim_move_factor : 1;
}
