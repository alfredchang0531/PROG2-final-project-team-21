#include "FlyingEye.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../projectiles/Laser.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace FlyingEyeSetting {
	constexpr char img_root_path[] = "./assets/image/enemy/flying_eye/";
	constexpr int frame_size = 150;
	constexpr double draw_scale = 1.5;
	constexpr double radius = 18;
	/**
	 * @brief In the 150x150 frames the body is centered at about (78, 77) and its top is at y = 60.
	 * It flies, so its shadow is drawn well below it.
	 */
	constexpr double sprite_offset_x = 3;
	constexpr double sprite_offset_y = 2;
	constexpr double foot_offset = 32;
	constexpr double body_top = 16;
	constexpr int exp_value = 2;

	constexpr int HP = 25;
	constexpr double speed = 110;
	constexpr int damage = 1;
	/**
	 * @brief Fires when the hero is this close (and the eye is on screen).
	 */
	constexpr double attack_range = 450;
	/**
	 * @brief Distance it keeps from the hero while circling.
	 */
	constexpr double preferred_distance = 300;
	/**
	 * @brief Part of its speed used to circle around the hero.
	 */
	constexpr double orbit_factor = 0.5;
	/**
	 * @brief The attack strip has 6 frames of 12 game frames: it curls up to charge and fires as it opens on frame 4.
	 */
	constexpr int attack_frame_time = 12;
	constexpr int hit_frame = 4;
	constexpr int attack_cooldown = 150;
	constexpr double screen_margin = 20;
	/**
	 * @brief Bobbing up and down while flying: height in pixels and speed.
	 */
	constexpr double bob_height = 4;
	constexpr double bob_speed = 0.1;
}

FlyingEye::FlyingEye(const Point &pos) : Enemy(EnemyType::FLYING_EYE, pos, FlyingEyeSetting::radius) {
	using namespace FlyingEyeSetting;
	const std::string root = img_root_path;
	HP = max_HP = FlyingEyeSetting::HP;
	speed = FlyingEyeSetting::speed;
	damage = FlyingEyeSetting::damage;
	attack_range = FlyingEyeSetting::attack_range;
	hit_frame = FlyingEyeSetting::hit_frame;
	attack_cooldown = FlyingEyeSetting::attack_cooldown;
	draw_scale = FlyingEyeSetting::draw_scale;
	sprite_offset_x = FlyingEyeSetting::sprite_offset_x;
	sprite_offset_y = FlyingEyeSetting::sprite_offset_y;
	foot_offset = FlyingEyeSetting::foot_offset;
	body_top = FlyingEyeSetting::body_top;
	exp_value = FlyingEyeSetting::exp_value;
	// It never stops flapping, so the flight strip is also its idle animation.
	anim_idle = Animation(root + "flight.png", frame_size, frame_size, 5);
	anim_move = anim_idle;
	anim_attack = Animation(root + "attack.png", frame_size, frame_size, attack_frame_time, false);
	anim_hurt = Animation(root + "hurt.png", frame_size, frame_size, 5, false);
	anim_death = Animation(root + "death.png", frame_size, frame_size, 8, false);
	orbit_direction = (GameMath::random_int(0, 1) == 0) ? 1 : -1;
	// start the bobbing at a random point so a group does not bob in sync
	age = GameMath::random_int(0, 100);
}

/**
 * @details Move toward (or away from) the preferred distance, while also circling around the hero.
 */
void
FlyingEye::chase(const Hero &hero) {
	using namespace FlyingEyeSetting;
	const Point p = get_position();
	const Point h = hero.get_position();
	const double d = Point::dist(p, h);
	const double to_hero = GameMath::angle_to(p, h);
	// toward the hero (positive) or away (negative), slowing down near the preferred distance
	const double radial = std::max(-1.0, std::min(1.0, (d - preferred_distance) / 60)) * speed;
	const double orbit = orbit_factor * speed;
	const double side = to_hero + orbit_direction * GameMath::PI / 2;
	const double vx = std::cos(to_hero) * radial + std::cos(side) * orbit;
	const double vy = std::sin(to_hero) * radial + std::sin(side) * orbit;
	const double v = std::min(speed, std::sqrt(vx * vx + vy * vy));
	walk(std::atan2(vy, vx), v / DataCenter::get_instance()->FPS);
}

bool
FlyingEye::should_attack(const Hero &hero) const {
	return Point::dist(get_position(), hero.get_position()) <= attack_range && on_screen(FlyingEyeSetting::screen_margin);
}

void
FlyingEye::on_attack_start(const Hero &hero) {
	aim_angle = GameMath::angle_to(get_position(), hero.get_position());
	attack_start_age = age;
}

Point
FlyingEye::laser_origin() const {
	return GameMath::offset(get_position(), aim_angle, get_radius());
}

void
FlyingEye::on_attack_frame(Hero &hero) {
	(void)hero;
	DataCenter::get_instance()->projectiles.push_back(new Laser(laser_origin(), aim_angle, damage));
}

/**
 * @details While charging, a thin red line shows where the beam will go. It gets brighter as the shot comes closer.
 */
void
FlyingEye::draw_effects() const {
	using namespace FlyingEyeSetting;
	if(get_state() != State::ATTACK) return;
	const double charge_frames = hit_frame * attack_frame_time;
	const double progress = (age - attack_start_age) / charge_frames;
	if(progress >= 1) return;
	const Point a = laser_origin();
	const Point b = GameMath::offset(a, aim_angle, Laser::length());
	const float alpha = static_cast<float>(0.15 + 0.5 * progress);
	al_draw_line(a.x, a.y, b.x, b.y, al_map_rgba_f(alpha, 0.1f * alpha, 0.15f * alpha, alpha), 1 + 2 * progress);
}

double
FlyingEye::sprite_bob() const {
	return std::sin(age * FlyingEyeSetting::bob_speed) * FlyingEyeSetting::bob_height;
}
