#include "Hero.h"
#include "Bow.h"
#include "Sword.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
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
	/**
	 * @brief The golden bubble: radius, and how far its center is below the sprite center (the body's middle).
	 */
	constexpr double bubble_radius = 38;
	constexpr double bubble_drop = 4;
	/**
	 * @brief Frames for the bubble to grow in, and to pop when it ends.
	 */
	constexpr int bubble_grow_frames = 8, bubble_pop_frames = 10;
	/**
	 * @brief The bubble blinks when only the potion keeps it and less than this many frames are left.
	 */
	constexpr int bubble_blink_frames = 120;
	/**
	 * @brief Kills that charge the ultimate.
	 */
	constexpr int ultimate_cost = 30;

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
	for(int &t : buff_timer) if(t > 0) --t;
	if(shows_bubble()) bubble_level = std::min(1.0f, bubble_level + 1.0f / HeroSetting::bubble_grow_frames);
	else bubble_level = std::max(0.0f, bubble_level - 1.0f / HeroSetting::bubble_pop_frames);

	// 1. Aim at the mouse cursor. The mouse is in screen coordinates, the hero in world coordinates.
	const Point pos = get_position();
	const Point mouse = DC->camera->screen_to_world(DC->mouse);
	if(mouse.x != pos.x || mouse.y != pos.y)
		aim_angle = GameMath::angle_to(pos, mouse);

	// 2. SPACE starts the ultimate. The equipped weapon handles the mouse buttons (1 = left, 2 = right),
	// unless the running ultimate keeps the weapon busy.
	if(DC->key_pressed(ALLEGRO_KEY_SPACE)) use_ultimate();
	if(ultimate == nullptr || !ultimate->locks_weapon()) {
		if(DC->key_pressed(ALLEGRO_KEY_F)) switch_weapon();
		get_weapon().update(*this, DC->mouse_state[1], DC->mouse_state[2]);
	}
	if(ultimate != nullptr) {
		ultimate->update(*this);
		if(ultimate->is_finished()) ultimate.reset();
	}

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
	const double ultimate_factor = (ultimate != nullptr) ? ultimate->move_speed_factor() : 1;
	const double step = stats.move_speed * get_weapon().move_speed_factor() * ultimate_factor / DC->FPS;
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
		SoundCenter::get_instance()->play_effect(Sounds::BLOCK, 0.8f, 1, 0.06);
		return HitResult::BLOCKED;
	}
	if(is_invincible()) return HitResult::IGNORED;
	HP = std::max(0, HP - damage);
	SoundCenter::get_instance()->play_effect(Sounds::HURT, 1, (HP == 0) ? 0.8f : 1);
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
	return invincible_timer > 0 || shows_bubble();
}

bool
Hero::shows_bubble() const {
	return has_buff(Buff::INVINCIBLE)
		|| (ultimate != nullptr && ultimate->makes_invincible())
		|| DataCenter::get_instance()->cheat_invincible;
}

void
Hero::add_buff(Buff buff) {
	buff_timer[static_cast<int>(buff)] = BuffInfo::duration(buff);
}

int
Hero::attack_damage() const {
	return stats.attack_damage * (has_buff(Buff::FURY) ? 2 : 1);
}

double
Hero::attack_speed() const {
	return stats.attack_speed * (has_buff(Buff::HASTE) ? 2 : 1);
}

int
Hero::ultimate_cost() {
	return HeroSetting::ultimate_cost;
}

bool
Hero::ultimate_ready() const {
	return ultimate_charge >= HeroSetting::ultimate_cost;
}

void
Hero::add_ultimate_charge(int amount) {
	if(dead || ultimate != nullptr) return;
	ultimate_charge = std::min(HeroSetting::ultimate_cost, ultimate_charge + amount);
}

bool
Hero::use_ultimate() {
	if(dead || ultimate != nullptr || !ultimate_ready()) return false;
	ultimate.reset(get_weapon().create_ultimate(*this));
	// a skill that needs the weapon stops whatever it was doing (a slash, a block, aiming)
	if(ultimate->locks_weapon()) get_weapon().reset();
	ultimate_charge = 0;
	SoundCenter::get_instance()->play_effect(Sounds::ULTIMATE);
	return true;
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
	const Animation &body = animation(anim, facing);
	body.draw(p.x, p.y, draw_scale, false, tint);
	// Fury makes the hero glow red: the sprite drawn again on top, added to the colors below
	// (transparent pixels add nothing). The glow pulses. (Invincibility shows as the golden bubble instead.)
	if(!dead && !faded && has_buff(Buff::FURY)) {
		const float pulse = 0.6f + 0.4f * static_cast<float>(std::sin(al_get_time() * 8));
		int op, src, dst;
		al_get_blender(&op, &src, &dst);
		al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ONE);
		body.draw(p.x, p.y, draw_scale, false, al_map_rgba_f(0.35f * pulse, 0.02f, 0.02f, 0));
		al_set_blender(op, src, dst);
	}
	if(DC->debug_mode) draw_hitbox();
}

void
Hero::draw_ground() {
	using namespace HeroSetting;
	if(dead) return;
	const Point p = get_position();
	if(ultimate != nullptr) ultimate->draw_ground(*this);
	// one ring per active buff, in the buff's color; it blinks during the last 2 seconds
	double r = 20;
	for(int i = 0; i < BuffInfo::count; ++i) {
		const Buff b = static_cast<Buff>(i);
		const int left = buff_frames_left(b);
		if(left == 0) continue;
		if(left < 120 && (left / 8) % 2 == 0) {
			r += 6;
			continue;
		}
		const ALLEGRO_COLOR c = BuffInfo::color(b);
		const float a = 0.55f + 0.25f * static_cast<float>(std::sin(al_get_time() * 6 + i));
		al_draw_ellipse(p.x, p.y + foot_offset * draw_scale, r, r * 0.38, al_premul_rgba_f(c.r, c.g, c.b, a), 3);
		r += 6;
	}
}

void
Hero::draw_weapon() const {
	if(dead) return;
	if(ultimate != nullptr) ultimate->draw(*this);
	if(ultimate == nullptr || !ultimate->locks_weapon()) get_weapon().draw(*this);
	draw_bubble();
}

void
Hero::draw_bubble() const {
	using namespace HeroSetting;
	if(bubble_level <= 0) return;
	const bool on = shows_bubble();
	// growing in: from 60% of the size; popping: it swells by 30% while it fades
	const float level = bubble_level;
	const double t = al_get_time();
	double r = bubble_radius * (1 + 0.03 * std::sin(t * 5));
	r *= on ? 0.6 + 0.4 * level : 1.3 - 0.3 * level;
	float alpha = level;
	// blinks at the end of the potion, unless the Whirlwind or F1 keeps it up
	const int left = buff_frames_left(Buff::INVINCIBLE);
	const bool potion_only = on && left > 0 && !DataCenter::get_instance()->cheat_invincible
		&& !(ultimate != nullptr && ultimate->makes_invincible());
	if(potion_only && left < bubble_blink_frames && (left / 8) % 2 == 0) alpha *= 0.35f;

	const Point p = get_position();
	const double cx = p.x, cy = p.y + bubble_drop;
	// gold film, a glowing rim and a thin bright edge
	al_draw_filled_circle(cx, cy, r, al_premul_rgba_f(1.0f, 0.82f, 0.25f, 0.14f * alpha));
	al_draw_filled_circle(cx, cy + r * 0.25, r * 0.65, al_premul_rgba_f(1.0f, 0.75f, 0.15f, 0.08f * alpha));
	al_draw_circle(cx, cy, r + 1, al_premul_rgba_f(1.0f, 0.78f, 0.2f, 0.25f * alpha), 6);
	al_draw_circle(cx, cy, r, al_premul_rgba_f(1.0f, 0.88f, 0.4f, 0.85f * alpha), 2);
	// shine at the top left
	al_draw_arc(cx, cy, r * 0.72, GameMath::PI * 1.08, 0.75, al_premul_rgba_f(1, 1, 1, 0.6f * alpha), 3.5f);
	al_draw_filled_circle(cx - r * 0.3, cy - r * 0.58, 2.5, al_premul_rgba_f(1, 1, 1, 0.7f * alpha));
	// three sparkles running around the rim
	for(int i = 0; i < 3; ++i) {
		const double a = t * (1.6 + 0.5 * i) + i * 2 * GameMath::PI / 3;
		const Point s = GameMath::offset(Point{cx, cy}, a, r);
		al_draw_filled_circle(s.x, s.y, 2.5, al_premul_rgba_f(1, 0.97f, 0.75f, alpha));
	}
}
