#include "Sword.h"
#include "Hero.h"
#include "Whirlwind.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../enemies/Enemy.h"
#include "../projectiles/SwordWave.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace SwordSetting {
	/**
	 * @brief Length of one slash in frames. Matches the hero's attack animation (6 sprite frames x 4).
	 */
	constexpr int swing_frames = 24;
	/**
	 * @brief Frames of the slash (counted from its start) that deal damage: when the blade is out.
	 */
	constexpr int hit_start = 6, hit_end = 16;
	/**
	 * @brief Frames between slashes at attack speed 1.
	 */
	constexpr int base_cooldown = 30;
	/**
	 * @brief The slash covers twice this angle.
	 */
	constexpr double half_angle_deg = 55;
	/**
	 * @brief A slash deals the hero's attack damage times this.
	 */
	constexpr double damage_multiplier = 2;
	constexpr double knockback = 280;
	constexpr double swing_move_factor = 0.7;
	constexpr double block_move_factor = 0.4;
	/**
	 * @brief Attacks from within this angle of the mouse direction are blocked.
	 */
	constexpr double block_half_angle_deg = 60;
	/**
	 * @brief Sword Wave upgrade: the wave starts this far in front of the hero and deals attack x this.
	 */
	constexpr double wave_start_distance = 30;
	constexpr double wave_damage_multiplier = 1;
}

bool
Sword::in_hit_window() const {
	const int elapsed = SwordSetting::swing_frames - swing_timer;
	return swing_timer > 0 && elapsed >= SwordSetting::hit_start && elapsed <= SwordSetting::hit_end;
}

void
Sword::update(Hero &hero, bool primary, bool secondary) {
	using namespace SwordSetting;
	if(cooldown > 0) --cooldown;
	// In the middle of a slash: no blocking and no new slash.
	if(swing_timer > 0) {
		--swing_timer;
		if(in_hit_window()) apply_hits(hero);
		// Sword Wave upgrade: the wave leaves when the blade comes out.
		if(hero.stats.sword_wave && swing_frames - swing_timer == hit_start) launch_wave(hero);
		blocking = false;
		return;
	}
	blocking = secondary;
	if(blocking || !primary || cooldown > 0) return;
	// start a new slash toward the mouse
	swing_timer = swing_frames;
	swing_angle = hero.get_aim_angle();
	combo = (combo == 1) ? 2 : 1;
	hit_ids.clear();
	cooldown = cooldown_frames(base_cooldown, hero.attack_speed());
	hero.play_attack_animation(combo, swing_angle);
	// a slightly different pitch each time, so fast slashing does not sound mechanical
	SoundCenter::get_instance()->play_effect(Sounds::SWORD_SWING, 0.8f, static_cast<float>(GameMath::random_real(0.92, 1.08)));
}

bool
Sword::in_slash_area(const Point &center, double angle, double range, const Point &target, double target_radius) {
	const double d = Point::dist(center, target);
	if(d > range + target_radius) return false;
	// A target overlapping the hero is always hit.
	if(d <= target_radius) return true;
	// Widen the fan by the angle the target's body covers, so touching the edge counts.
	const double allowed = GameMath::deg_to_rad(SwordSetting::half_angle_deg) + std::asin(std::min(1.0, target_radius / d));
	return std::abs(GameMath::angle_diff(GameMath::angle_to(center, target), angle)) <= allowed;
}

void
Sword::apply_hits(Hero &hero) {
	DataCenter *DC = DataCenter::get_instance();
	const Point center = hero.get_position();
	const int damage = static_cast<int>(std::lround(hero.attack_damage() * SwordSetting::damage_multiplier));
	for(Enemy *enemy : DC->enemies) {
		if(enemy->is_dying()) continue;
		if(std::find(hit_ids.begin(), hit_ids.end(), enemy->get_id()) != hit_ids.end()) continue;
		if(!in_slash_area(center, swing_angle, hero.stats.melee_range, enemy->get_position(), enemy->get_radius())) continue;
		enemy->take_damage(damage, GameMath::angle_to(center, enemy->get_position()), SwordSetting::knockback);
		hit_ids.push_back(enemy->get_id());
	}
}

void
Sword::launch_wave(Hero &hero) {
	using namespace SwordSetting;
	const Point start = GameMath::offset(hero.get_position(), swing_angle, wave_start_distance);
	const int damage = static_cast<int>(std::lround(hero.attack_damage() * wave_damage_multiplier));
	DataCenter::get_instance()->projectiles.push_back(new SwordWave(start, swing_angle, damage));
}

bool
Sword::blocks(const Hero &hero, double attacker_angle) const {
	if(!blocking) return false;
	const double limit = GameMath::deg_to_rad(SwordSetting::block_half_angle_deg);
	return std::abs(GameMath::angle_diff(attacker_angle, hero.get_aim_angle())) <= limit;
}

void
Sword::draw(const Hero &hero) const {
	using namespace SwordSetting;
	const Point c = hero.get_position();
	const double range = hero.stats.melee_range;
	if(in_hit_window()) {
		// translucent slash fan with a bright edge
		const double half = GameMath::deg_to_rad(half_angle_deg);
		al_draw_filled_pieslice(c.x, c.y, range, swing_angle - half, 2 * half, al_premul_rgba(255, 255, 255, 50));
		al_draw_arc(c.x, c.y, range - 3, swing_angle - half, 2 * half, al_premul_rgba(255, 255, 255, 200), 4);
	}
	if(swing_timer > 0 && DataCenter::get_instance()->debug_mode) {
		const double half = GameMath::deg_to_rad(half_angle_deg);
		al_draw_pieslice(c.x, c.y, range, swing_angle - half, 2 * half, al_map_rgb(255, 0, 0), 1);
	}
	if(blocking) {
		// shield arc in front; brighter right after a successful block
		const double half = GameMath::deg_to_rad(block_half_angle_deg);
		const double aim = hero.get_aim_angle();
		const ALLEGRO_COLOR color = hero.get_block_flash() > 0
			? al_premul_rgba(255, 255, 255, 255)
			: al_premul_rgba(140, 200, 255, 220);
		al_draw_arc(c.x, c.y, hero.get_radius() + 16, aim - half, 2 * half, color, 6);
	}
}

Ultimate *
Sword::create_ultimate(const Hero &hero) const {
	return new Whirlwind(hero.get_aim_angle());
}

void
Sword::reset() {
	Weapon::reset();
	blocking = false;
	swing_timer = 0;
	hit_ids.clear();
}

double
Sword::move_speed_factor() const {
	if(swing_timer > 0) return SwordSetting::swing_move_factor;
	if(blocking) return SwordSetting::block_move_factor;
	return 1;
}
