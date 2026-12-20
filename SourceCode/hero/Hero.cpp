#include "Hero.h"
#include "Bow.h"
#include "Sword.h"
#include "../data/DataCenter.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../core/WorldMap.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

// fixed settings
namespace HeroSetting {
	constexpr char img_root_path[] = "./assets/image/hero";
	/**
	 * @brief Folder of each Dir, in the order of Dir.
	 */
	constexpr char dir_folder[][8] = {
		"up", "down", "left", "right"
	};
	/**
	 * @brief Image file, frame time (game frames per sprite frame) and looping of each HeroAnim, in the order of HeroAnim.
	 */
	constexpr char anim_file[][8] = {
		"idle", "walk", "attack1", "attack2", "hurt", "death"
	};
	constexpr int anim_frame_time[] = {
		10, 6, 4, 4, 5, 8
	};
	constexpr bool anim_loop[] = {
		true, true, false, false, false, false
	};
	constexpr int anim_count = static_cast<int>(HeroAnim::HERO_ANIM_MAX);
	static_assert(sizeof(dir_folder) / sizeof(dir_folder[0]) == static_cast<int>(Dir::DIR_MAX), "one folder per Dir");
	static_assert(sizeof(anim_file) / sizeof(anim_file[0]) == anim_count, "one file per HeroAnim");
	static_assert(sizeof(anim_frame_time) / sizeof(anim_frame_time[0]) == anim_count, "one frame time per HeroAnim");
	static_assert(sizeof(anim_loop) / sizeof(anim_loop[0]) == anim_count, "one loop flag per HeroAnim");

	constexpr int frame_size = 48;
	/**
	 * @brief The 48x48 sprites are drawn this many times larger.
	 */
	constexpr double draw_scale = 2;
	/**
	 * @brief Hit box radius in sprite pixels (before scaling). The body is about 22 pixels wide.
	 */
	constexpr double hitbox_radius = 10;
	/**
	 * @brief Distance from the sprite center down to the feet, in sprite pixels.
	 */
	constexpr double foot_offset = 16;

	/**
	 * @brief Frames of invincibility after a hit (1 second).
	 */
	constexpr int invincible_frames = 60;
	/**
	 * @brief Length of the hurt animation (4 sprite frames x 5).
	 */
	constexpr int hurt_frames = 20;
	/**
	 * @brief Length of a slash animation (6 sprite frames x 4).
	 */
	constexpr int attack_frames = 24;
	constexpr int block_flash_frames = 10;

	const HeroStats init_stats = {
		240,   // move_speed
		5,     // max_HP
		10,    // attack_damage
		1,     // attack_speed
		70,    // melee_range
		1,     // front_arrows
		0,     // back_arrows
		0,     // arrow_pierce
		false, // aim_double_damage
		false, // block_reflect
		false  // sword_wave
	};
}

Hero::Hero(const Point &pos) :
	Entity(pos, HeroSetting::hitbox_radius * HeroSetting::draw_scale),
	stats(HeroSetting::init_stats), aim_angle(GameMath::PI / 2) {
	using namespace HeroSetting;
	HP = stats.max_HP;
	weapons[0].reset(new Bow());
	weapons[1].reset(new Sword());
	// load animations[anim][dir], e.g. "./assets/image/hero/left/walk.png"
	for(int a = 0; a < anim_count; ++a) {
		for(int d = 0; d < static_cast<int>(Dir::DIR_MAX); ++d) {
			char path[64];
			snprintf(path, sizeof(path), "%s/%s/%s.png", img_root_path, dir_folder[d], anim_file[a]);
			animations[a][d] = Animation(path, frame_size, frame_size, anim_frame_time[a], anim_loop[a]);
		}
	}
}

Animation&
Hero::animation(HeroAnim a, Dir d) {
	return animations[static_cast<int>(a)][static_cast<int>(d)];
}

const Animation&
Hero::animation(HeroAnim a, Dir d) const {
	return animations[static_cast<int>(a)][static_cast<int>(d)];
}

/**
 * @details The update order is: timers, aim at the mouse, weapon, movement, animation.
 */
void
Hero::update() {
	DataCenter *DC = DataCenter::get_instance();
	if(dead) {
		animation(HeroAnim::DEATH, facing).update();
		return;
	}
	if(invincible_timer > 0) --invincible_timer;
	if(hurt_timer > 0) --hurt_timer;
	if(attack_timer > 0) --attack_timer;
	if(block_flash > 0) --block_flash;

	// 1. Aim at the mouse cursor. The mouse is in screen coordinates, the hero in world coordinates.
	const Point pos = get_position();
	const Point mouse = DC->camera->screen_to_world(DC->mouse);
	if(mouse.x != pos.x || mouse.y != pos.y)
		aim_angle = GameMath::angle_to(pos, mouse);

	// 2. The equipped weapon handles the mouse buttons (1 = left, 2 = right).
	if(DC->key_pressed(ALLEGRO_KEY_F)) switch_weapon();
	get_weapon().update(*this, DC->mouse_state[1], DC->mouse_state[2]);

	// 3. Move, 4. animate
	const bool moving = update_movement();
	update_animation(moving);
}

bool
Hero::update_movement() {
	DataCenter *DC = DataCenter::get_instance();
	double dx = 0, dy = 0;
	if(DC->key_state[ALLEGRO_KEY_W]) dy -= 1;
	if(DC->key_state[ALLEGRO_KEY_S]) dy += 1;
	if(DC->key_state[ALLEGRO_KEY_A]) dx -= 1;
	if(DC->key_state[ALLEGRO_KEY_D]) dx += 1;
	if(dx == 0 && dy == 0) return false;
	// Normalize so diagonal movement is not faster.
	const double len = std::sqrt(dx * dx + dy * dy);
	const double step = stats.move_speed * get_weapon().move_speed_factor() / DC->FPS;
	Point p = get_position();
	p.x += dx / len * step;
	p.y += dy / len * step;
	set_position(DC->world->clamp(p, radius));
	return true;
}

/**
 * @details Priority: slash > hurt > walk / idle. A new animation starts from its first frame;
 * turning while playing the same animation keeps the current frame.
 */
void
Hero::update_animation(bool moving) {
	// Face the slash direction until the slash ends, otherwise the mouse.
	const double look = (attack_timer > 0) ? attack_angle : aim_angle;
	const Dir new_facing = dir_from_vector(std::cos(look), std::sin(look));
	HeroAnim new_anim;
	if(attack_timer > 0) new_anim = attack_anim;
	else if(hurt_timer > 0) new_anim = HeroAnim::HURT;
	else new_anim = moving ? HeroAnim::WALK : HeroAnim::IDLE;

	Animation &next = animation(new_anim, new_facing);
	if(new_anim != anim) next.reset();
	else if(new_facing != facing) next.sync(animation(anim, facing));
	anim = new_anim;
	facing = new_facing;
	next.update();
}

void
Hero::play_attack_animation(int which, double angle) {
	attack_anim = (which == 2) ? HeroAnim::ATTACK2 : HeroAnim::ATTACK1;
	attack_timer = HeroSetting::attack_frames;
	attack_angle = angle;
	for(int d = 0; d < static_cast<int>(Dir::DIR_MAX); ++d)
		animation(attack_anim, static_cast<Dir>(d)).reset();
}

void
Hero::switch_weapon() {
	get_weapon().reset();
	weapon_index = 1 - weapon_index;
	attack_timer = 0;
}

HitResult
Hero::take_hit(int damage, const Point &attacker, bool blockable) {
	if(dead) return HitResult::IGNORED;
	// The block works even while invincible, so the shield always reacts.
	if(blockable && get_weapon().blocks(*this, GameMath::angle_to(get_position(), attacker))) {
		block_flash = HeroSetting::block_flash_frames;
		return HitResult::BLOCKED;
	}
	if(is_invincible()) return HitResult::IGNORED;
	HP = std::max(0, HP - damage);
	if(HP == 0) {
		dead = true;
		anim = HeroAnim::DEATH;
		for(int d = 0; d < static_cast<int>(Dir::DIR_MAX); ++d)
			animation(HeroAnim::DEATH, static_cast<Dir>(d)).reset();
		return HitResult::HIT;
	}
	invincible_timer = HeroSetting::invincible_frames;
	hurt_timer = HeroSetting::hurt_frames;
	return HitResult::HIT;
}

void
Hero::heal(int amount) {
	if(dead) return;
	HP = std::min(stats.max_HP, HP + amount);
}

bool
Hero::is_invincible() const {
	return invincible_timer > 0 || DataCenter::get_instance()->cheat_invincible;
}

bool
Hero::death_animation_finished() const {
	return dead && animation(HeroAnim::DEATH, facing).is_finished();
}

double
Hero::get_sort_y() const {
	return get_position().y + HeroSetting::foot_offset * HeroSetting::draw_scale;
}

void
Hero::draw() {
	using namespace HeroSetting;
	DataCenter *DC = DataCenter::get_instance();
	const Point p = get_position();
	// soft shadow under the feet
	al_draw_filled_ellipse(
		p.x, p.y + foot_offset * draw_scale,
		9 * draw_scale, 3 * draw_scale,
		al_map_rgba(0, 0, 0, 70));
	// Blink while invincible after a hit: every other 5 frames the hero is drawn faded.
	const bool faded = invincible_timer > 0 && (invincible_timer / 5) % 2 == 0;
	const ALLEGRO_COLOR tint = faded ? al_map_rgba_f(0.35f, 0.35f, 0.35f, 0.35f) : al_map_rgb(255, 255, 255);
	animation(anim, facing).draw(p.x, p.y, draw_scale, false, tint);
	if(DC->debug_mode) draw_hitbox();
}

void
Hero::draw_weapon() const {
	if(!dead) get_weapon().draw(*this);
}
