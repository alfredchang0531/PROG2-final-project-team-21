#include "Goblin.h"

// fixed settings
namespace GoblinSetting {
	constexpr char img_root_path[] = "./assets/image/enemy/goblin/";
	constexpr int frame_size = 150;
	constexpr double draw_scale = 1.5;
	/**
	 * @brief Hit box radius in pixels (the body is about 32 sprite pixels wide).
	 */
	constexpr double radius = 18;
	/**
	 * @brief In the 150x150 frames the body is centered at about (74, 82), its top is at y = 65 and the feet at y = 100.
	 */
	constexpr double sprite_offset_y = 7.5;
	constexpr double foot_offset = 17.5;
	constexpr double body_top = 17;
	constexpr int exp_value = 1;

	constexpr int HP = 30;
	constexpr double speed = 150;
	constexpr int damage = 1;
	constexpr double attack_range = 58;
	constexpr double attack_reach = 80;
	/**
	 * @brief The spear is out on frames 6 and 7 of the attack strip.
	 */
	constexpr int hit_frame = 6;
	constexpr int attack_cooldown = 45;
}

Goblin::Goblin(const Point &pos) : Enemy(EnemyType::GOBLIN, pos, GoblinSetting::radius) {
	using namespace GoblinSetting;
	const std::string root = img_root_path;
	HP = max_HP = GoblinSetting::HP;
	speed = GoblinSetting::speed;
	damage = GoblinSetting::damage;
	attack_range = GoblinSetting::attack_range;
	attack_reach = GoblinSetting::attack_reach;
	hit_frame = GoblinSetting::hit_frame;
	attack_cooldown = GoblinSetting::attack_cooldown;
	draw_scale = GoblinSetting::draw_scale;
	sprite_offset_y = GoblinSetting::sprite_offset_y;
	foot_offset = GoblinSetting::foot_offset;
	body_top = GoblinSetting::body_top;
	exp_value = GoblinSetting::exp_value;
	anim_idle = Animation(root + "idle.png", frame_size, frame_size, 8);
	anim_move = Animation(root + "run.png", frame_size, frame_size, 5);
	anim_attack = Animation(root + "attack.png", frame_size, frame_size, 5, false);
	anim_hurt = Animation(root + "hurt.png", frame_size, frame_size, 4, false);
	anim_death = Animation(root + "death.png", frame_size, frame_size, 7, false);
}
