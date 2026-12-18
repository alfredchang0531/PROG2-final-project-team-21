#include "Mushroom.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../projectiles/Spore.h"
#include <algorithm>

// fixed settings
namespace MushroomSetting {
	constexpr char img_root_path[] = "./assets/image/enemy/mushroom/";
	constexpr int frame_size = 150;
	constexpr double draw_scale = 1.5;
	constexpr double radius = 18;
	/**
	 * @brief In the 150x150 frames the body is centered at about (75, 82), its top (the cap) is at y = 62
	 * and the feet at y = 101.
	 */
	constexpr double sprite_offset_y = 7;
	constexpr double foot_offset = 19;
	constexpr double body_top = 20;
	constexpr int exp_value = 2;

	constexpr int HP = 40;
	constexpr double speed = 70;
	constexpr int damage = 1;
	/**
	 * @brief Shoots when the hero is this close (and the mushroom is on screen).
	 */
	constexpr double attack_range = 400;
	/**
	 * @brief Walks closer until it is this far from the hero...
	 */
	constexpr double preferred_distance = 260;
	/**
	 * @brief ... and backs away when the hero is closer than this.
	 */
	constexpr double retreat_distance = 170;
	constexpr double retreat_speed_factor = 0.7;
	/**
	 * @brief The attack strip has 11 frames; the spores burst out on frame 7.
	 */
	constexpr int hit_frame = 7;
	constexpr int attack_cooldown = 100;
	/**
	 * @brief The spore starts from the cap, this far above the body center.
	 */
	constexpr double spore_height = 14;
	/**
	 * @brief Only shoots when at least this far inside the visible area, so it never shoots from off-screen.
	 */
	constexpr double screen_margin = 20;
}

Mushroom::Mushroom(const Point &pos) : Enemy(EnemyType::MUSHROOM, pos, MushroomSetting::radius) {
	using namespace MushroomSetting;
	const std::string root = img_root_path;
	HP = max_HP = MushroomSetting::HP;
	speed = MushroomSetting::speed;
	damage = MushroomSetting::damage;
	attack_range = MushroomSetting::attack_range;
	hit_frame = MushroomSetting::hit_frame;
	attack_cooldown = MushroomSetting::attack_cooldown;
	draw_scale = MushroomSetting::draw_scale;
	sprite_offset_y = MushroomSetting::sprite_offset_y;
	foot_offset = MushroomSetting::foot_offset;
	body_top = MushroomSetting::body_top;
	exp_value = MushroomSetting::exp_value;
	anim_idle = Animation(root + "idle.png", frame_size, frame_size, 9);
	anim_move = Animation(root + "run.png", frame_size, frame_size, 6);
	anim_attack = Animation(root + "attack.png", frame_size, frame_size, 5, false);
	anim_hurt = Animation(root + "hurt.png", frame_size, frame_size, 5, false);
	anim_death = Animation(root + "death.png", frame_size, frame_size, 8, false);
}

void
Mushroom::chase(const Hero &hero) {
	using namespace MushroomSetting;
	const Point p = get_position();
	const Point h = hero.get_position();
	const double d = Point::dist(p, h);
	const double step = speed / DataCenter::get_instance()->FPS;
	if(d > preferred_distance)
		walk(GameMath::angle_to(p, h), std::min(step, d - preferred_distance));
	else if(d < retreat_distance)
		walk(GameMath::angle_to(h, p), step * retreat_speed_factor);
}

bool
Mushroom::should_attack(const Hero &hero) const {
	return Point::dist(get_position(), hero.get_position()) <= attack_range && on_screen(MushroomSetting::screen_margin);
}

void
Mushroom::on_attack_frame(Hero &hero) {
	const Point from{get_position().x, get_position().y - MushroomSetting::spore_height * draw_scale};
	const double angle = GameMath::angle_to(from, hero.get_position());
	DataCenter::get_instance()->projectiles.push_back(new Spore(from, angle, damage));
}
