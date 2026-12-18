#include "Skeleton.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../effects/Spark.h"
#include "../projectiles/Projectile.h"
#include <cmath>

// fixed settings
namespace SkeletonSetting {
	constexpr char img_root_path[] = "./assets/image/enemy/skeleton/";
	constexpr int frame_size = 150;
	constexpr double draw_scale = 1.5;
	constexpr double radius = 20;
	/**
	 * @brief In the 150x150 frames the body is centered at about (80, 76), its top (the skull) is at y = 50
	 * and the feet at y = 101.
	 */
	constexpr double sprite_offset_x = 5;
	constexpr double sprite_offset_y = 1;
	constexpr double foot_offset = 25;
	constexpr double body_top = 26;
	constexpr int exp_value = 3;

	constexpr int HP = 60;
	constexpr double speed = 75;
	constexpr int damage = 1;
	constexpr double attack_range = 80;
	/**
	 * @brief The slash on frames 6 and 7 reaches about 68 sprite pixels in front of the body.
	 */
	constexpr double attack_reach = 105;
	constexpr int hit_frame = 6;
	constexpr int attack_frame_time = 6;
	constexpr int attack_cooldown = 60;

	/**
	 * @brief Frames the shield stays up (1.25 s).
	 */
	constexpr int shield_frames = 75;
	/**
	 * @brief Frames from raising the shield until it can be raised again (4 s).
	 */
	constexpr int shield_cooldown = 240;
	/**
	 * @brief Attacks coming from within this angle of the facing direction are blocked.
	 */
	constexpr double block_half_angle_deg = 70;
	/**
	 * @brief A blocked hit still pushes the skeleton back by this fraction of its knockback.
	 */
	constexpr double blocked_knockback = 0.3;
	/**
	 * @brief The skeleton notices arrows this close that fly at it.
	 */
	constexpr double arrow_notice_distance = 220;
}

Skeleton::Skeleton(const Point &pos) : Enemy(EnemyType::SKELETON, pos, SkeletonSetting::radius) {
	using namespace SkeletonSetting;
	const std::string root = img_root_path;
	HP = max_HP = SkeletonSetting::HP;
	speed = SkeletonSetting::speed;
	damage = SkeletonSetting::damage;
	attack_range = SkeletonSetting::attack_range;
	attack_reach = SkeletonSetting::attack_reach;
	hit_frame = SkeletonSetting::hit_frame;
	attack_cooldown = SkeletonSetting::attack_cooldown;
	draw_scale = SkeletonSetting::draw_scale;
	sprite_offset_x = SkeletonSetting::sprite_offset_x;
	sprite_offset_y = SkeletonSetting::sprite_offset_y;
	foot_offset = SkeletonSetting::foot_offset;
	body_top = SkeletonSetting::body_top;
	exp_value = SkeletonSetting::exp_value;
	anim_idle = Animation(root + "idle.png", frame_size, frame_size, 10);
	anim_move = Animation(root + "walk.png", frame_size, frame_size, 9);
	anim_attack = Animation(root + "attack.png", frame_size, frame_size, attack_frame_time, false);
	anim_shield = Animation(root + "shield.png", frame_size, frame_size, 8);
	anim_hurt = Animation(root + "hurt.png", frame_size, frame_size, 5, false);
	anim_death = Animation(root + "death.png", frame_size, frame_size, 8, false);
}

bool
Skeleton::from_front(double attack_angle) const {
	// The attacker is on the opposite side of the attack's direction.
	const double toward_attacker = attack_angle + GameMath::PI;
	const double facing = is_facing_left() ? GameMath::PI : 0;
	return std::abs(GameMath::angle_diff(toward_attacker, facing)) <= GameMath::deg_to_rad(SkeletonSetting::block_half_angle_deg);
}

void
Skeleton::update() {
	if(shield_cooldown > 0) --shield_cooldown;
	Enemy::update();
}

HitResult
Skeleton::take_damage(int damage, double angle, double knockback) {
	if(is_shielding() && from_front(angle)) {
		push(angle, knockback * SkeletonSetting::blocked_knockback);
		// spark on the shield, flying back toward the attacker
		const Point shield = GameMath::offset(get_position(), angle + GameMath::PI, get_radius());
		DataCenter::get_instance()->effects.push_back(new Spark(shield, angle + GameMath::PI));
		return HitResult::BLOCKED;
	}
	const HitResult result = Enemy::take_damage(damage, angle, knockback);
	if(result == HitResult::HIT && shield_cooldown == 0) wants_guard = true;
	return result;
}

bool
Skeleton::arrow_incoming() const {
	using namespace SkeletonSetting;
	const Point p = get_position();
	for(const Projectile *proj : DataCenter::get_instance()->projectiles) {
		if(proj->get_faction() != Faction::PLAYER || !proj->is_alive()) continue;
		if(!proj->can_hit(*this) || !from_front(proj->get_angle())) continue;
		const Point a = proj->get_position();
		const double d = Point::dist(a, p);
		if(d > arrow_notice_distance) continue;
		// flying at the skeleton: its path passes within the skeleton's body
		const double off = std::abs(GameMath::angle_diff(GameMath::angle_to(a, p), proj->get_angle()));
		if(off < GameMath::PI / 2 && d * std::sin(off) < get_radius() * 1.5) return true;
	}
	return false;
}

bool
Skeleton::want_skill(const Hero &hero) {
	(void)hero;
	if(shield_cooldown > 0) return false;
	return wants_guard || arrow_incoming();
}

void
Skeleton::on_skill_start() {
	shield_timer = SkeletonSetting::shield_frames;
	shield_cooldown = SkeletonSetting::shield_cooldown;
	wants_guard = false;
}

bool
Skeleton::update_skill(Hero &hero) {
	// keep the shield toward the hero
	face_toward(hero.get_position());
	return --shield_timer > 0;
}
