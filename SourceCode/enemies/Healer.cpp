#include "Healer.h"
#include "SkeletonKing.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../effects/HealEffect.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace HealerSetting {
	constexpr char img_root_path[] = "./assets/image/enemy/mushroom/";
	constexpr int frame_size = 150;
	constexpr double draw_scale = 1.5;
	constexpr double radius = 18;
	// same body layout as the mushroom
	constexpr double sprite_offset_y = 7;
	constexpr double foot_offset = 19;
	constexpr double body_top = 20;
	constexpr int exp_value = 2;
	constexpr float tint[] = {0.45f, 1.0f, 0.55f};

	constexpr int HP = 30;
	constexpr double speed = 95;
	/**
	 * @brief Heals 5% of the boss's maximum HP.
	 */
	constexpr double heal_fraction = 0.05;
	/**
	 * @brief Touching means the bodies are this close (the characters push each other apart, so they never overlap).
	 */
	constexpr double touch_margin = 6;
	/**
	 * @brief Without a boss it stays this far from the hero.
	 */
	constexpr double idle_distance = 160;
}

Healer::Healer(const Point &pos) : Enemy(EnemyType::HEALER, pos, HealerSetting::radius) {
	using namespace HealerSetting;
	const std::string root = img_root_path;
	HP = max_HP = HealerSetting::HP;
	speed = HealerSetting::speed;
	damage = 0;
	draw_scale = HealerSetting::draw_scale;
	sprite_offset_y = HealerSetting::sprite_offset_y;
	foot_offset = HealerSetting::foot_offset;
	body_top = HealerSetting::body_top;
	exp_value = HealerSetting::exp_value;
	tint_r = tint[0];
	tint_g = tint[1];
	tint_b = tint[2];
	anim_idle = Animation(root + "idle.png", frame_size, frame_size, 9);
	anim_move = Animation(root + "run.png", frame_size, frame_size, 6);
	anim_attack = anim_idle;
	anim_hurt = Animation(root + "hurt.png", frame_size, frame_size, 5, false);
	anim_death = Animation(root + "death.png", frame_size, frame_size, 8, false);
}

double
Healer::heal_fraction() {
	return HealerSetting::heal_fraction;
}

void
Healer::chase(const Hero &hero) {
	using namespace HealerSetting;
	DataCenter *DC = DataCenter::get_instance();
	const Point p = get_position();
	const double step = speed / DC->FPS;
	SkeletonKing *boss = DC->boss;
	if(boss == nullptr || boss->is_dying()) {
		// walk closer or back away until it is idle_distance from the hero
		const double d = Point::dist(p, hero.get_position());
		const double angle = GameMath::angle_to(p, hero.get_position());
		if(d > idle_distance) walk(angle, std::min(step, d - idle_distance));
		else if(d < idle_distance) walk(angle + GameMath::PI, std::min(step, idle_distance - d));
		return;
	}
	const Point b = boss->get_position();
	face_toward(b);
	const double d = Point::dist(p, b);
	if(d <= radius + boss->get_radius() + touch_margin) {
		boss->heal(static_cast<int>(std::lround(boss->get_max_HP() * HealerSetting::heal_fraction)));
		DC->effects.push_back(new HealEffect(b));
		// the hero's heal sound, lower: a warning that the boss got stronger
		SoundCenter::get_instance()->play_effect(Sounds::HEAL, 0.8f, 0.7f);
		vanish();
		return;
	}
	walk(GameMath::angle_to(p, b), step);
}

void
Healer::draw_ground() {
	const SkeletonKing *boss = DataCenter::get_instance()->boss;
	if(boss == nullptr || boss->is_dying()) return;
	const Point p = get_position();
	const Point b = boss->get_position();
	al_draw_line(p.x, p.y + foot_offset * draw_scale, b.x, b.y, al_premul_rgba(90, 255, 120, 45), 3);
}

void
Healer::draw_effects() const {
	const Point p = get_position();
	const double pulse = 1 + 0.15 * std::sin(age * 0.2);
	const double x = p.x;
	const double y = p.y - body_top * draw_scale - 16;
	const double arm = 7 * pulse, t = 2.5 * pulse;
	al_draw_filled_circle(x, y, 12 * pulse, al_premul_rgba(80, 255, 120, 60));
	al_draw_filled_rectangle(x - arm, y - t, x + arm, y + t, al_map_rgb(120, 255, 140));
	al_draw_filled_rectangle(x - t, y - arm, x + t, y + arm, al_map_rgb(120, 255, 140));
}
