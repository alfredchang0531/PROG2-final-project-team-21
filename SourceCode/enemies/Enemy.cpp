#include "Enemy.h"
#include "Goblin.h"
#include "Mushroom.h"
#include "Skeleton.h"
#include "FlyingEye.h"
#include "Healer.h"
#include "SkeletonKing.h"
#include "../hero/Hero.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../core/WorldMap.h"
#include "../data/DataCenter.h"
#include "../pickups/ExpGem.h"
#include "../pickups/HeartPickup.h"
#include "../pickups/Potion.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../shapes/Rectangle.h"
#include "../Utils.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace EnemySetting {
	/**
	 * @brief Hits that push at least this hard (pixels per second) interrupt the enemy.
	 * @details The sword's knockback is above it, arrows are below, so arrows do not freeze enemies in place.
	 */
	constexpr double stagger_knockback = 200;
	/**
	 * @brief Knockback speed is multiplied by this every frame.
	 */
	constexpr double knockback_friction = 0.82;
	constexpr int flash_frames = 8;
	/**
	 * @brief Frames to fade out after the death animation.
	 */
	constexpr int fade_frames = 30;
	/**
	 * @brief Chance that a dying enemy also drops a heart.
	 */
	constexpr double heart_drop_chance = 0.05;
	/**
	 * @brief A dropped heart lands this far from the gem, in a random direction.
	 */
	constexpr double heart_drop_distance = 22;
	/**
	 * @brief Chance that a kill also drops a potion with a random buff, and how far from the gem it lands.
	 */
	constexpr double potion_drop_chance = 0.02;
	constexpr double potion_drop_distance = 26;
	/**
	 * @brief Hit sounds closer together than this (seconds) are skipped, so a crowd hit at once gives one sound.
	 */
	constexpr double hit_sound_gap = 0.05;
}

Enemy*
Enemy::create(EnemyType type, const Point &pos) {
	switch(type) {
		case EnemyType::GOBLIN: return new Goblin(pos);
		case EnemyType::MUSHROOM: return new Mushroom(pos);
		case EnemyType::SKELETON: return new Skeleton(pos);
		case EnemyType::FLYING_EYE: return new FlyingEye(pos);
		case EnemyType::HEALER: return new Healer(pos);
		case EnemyType::SKELETON_KING: return new SkeletonKing(pos);
		case EnemyType::ENEMYTYPE_MAX: break;
	}
	GAME_ASSERT(false, "enemy type error.");
	return nullptr;
}

Enemy::Enemy(EnemyType type, const Point &pos, double radius) : Entity(pos, radius), type(type) {}

Animation&
Enemy::current_animation() {
	switch(state) {
		case State::ATTACK: return anim_attack;
		case State::SKILL: return skill_animation();
		case State::HURT: return anim_hurt;
		case State::DYING: return anim_death;
		case State::CHASE: break;
	}
	return walking ? anim_move : anim_idle;
}

const Animation&
Enemy::current_animation() const {
	// skill_animation() is not const, so reuse the non-const version.
	return const_cast<Enemy*>(this)->current_animation();
}

void
Enemy::update() {
	DataCenter *DC = DataCenter::get_instance();
	Hero &hero = *DC->hero;
	++age;
	if(flash_timer > 0) --flash_timer;
	if(cooldown_timer > 0) --cooldown_timer;
	apply_knockback();

	switch(state) {
		case State::DYING: {
			if(!anim_death.is_finished()) anim_death.update();
			else if(fade_timer > 0) --fade_timer;
			break;
		} case State::HURT: {
			anim_hurt.update();
			if(anim_hurt.is_finished()) state = State::CHASE;
			break;
		} case State::SKILL: {
			skill_animation().update();
			if(!update_skill(hero)) state = State::CHASE;
			break;
		} case State::ATTACK: {
			anim_attack.update();
			if(!attack_done && anim_attack.get_frame() >= hit_frame) {
				attack_done = true;
				on_attack_frame(hero);
			}
			if(anim_attack.is_finished()) {
				state = State::CHASE;
				cooldown_timer = attack_cooldown;
			}
			break;
		} case State::CHASE: {
			walking = false;
			if(!hero.is_dead()) {
				face_toward(hero.get_position());
				if(want_skill(hero)) {
					state = State::SKILL;
					skill_animation().reset();
					on_skill_start();
				} else if(cooldown_timer == 0 && should_attack(hero)) {
					state = State::ATTACK;
					anim_attack.reset();
					attack_done = false;
					on_attack_start(hero);
				} else {
					chase(hero);
				}
			}
			// The new state's animation starts on the next frame.
			if(state == State::CHASE) current_animation().update();
			break;
		}
	}
}

void
Enemy::apply_knockback() {
	if(knock_vx == 0 && knock_vy == 0) return;
	DataCenter *DC = DataCenter::get_instance();
	Point p = get_position();
	p.x += knock_vx / DC->FPS;
	p.y += knock_vy / DC->FPS;
	set_position(DC->world->clamp(p, radius));
	knock_vx *= EnemySetting::knockback_friction;
	knock_vy *= EnemySetting::knockback_friction;
	if(std::abs(knock_vx) < 5 && std::abs(knock_vy) < 5) knock_vx = knock_vy = 0;
}

void
Enemy::chase(const Hero &hero) {
	const Point p = get_position();
	const Point h = hero.get_position();
	const double d = Point::dist(p, h);
	// Stop a little inside attack range instead of pushing into the hero.
	const double stop = attack_range * 0.8;
	if(d <= stop) return;
	walk(GameMath::angle_to(p, h), std::min(speed / DataCenter::get_instance()->FPS, d - stop));
}

bool
Enemy::should_attack(const Hero &hero) const {
	return Point::dist(get_position(), hero.get_position()) <= attack_range;
}

void
Enemy::on_attack_frame(Hero &hero) {
	if(hero_in_reach(hero)) hero.take_hit(damage, get_position());
}

void
Enemy::walk(double angle, double step) {
	DataCenter *DC = DataCenter::get_instance();
	set_position(DC->world->clamp(GameMath::offset(get_position(), angle, step), radius));
	walking = true;
}

void
Enemy::face_toward(const Point &target) {
	const double dx = target.x - get_position().x;
	// Keep the old facing when the target is straight above or below, so the sprite does not flicker.
	if(std::abs(dx) > 1) face_left = dx < 0;
}

void
Enemy::push(double angle, double speed) {
	knock_vx = std::cos(angle) * speed;
	knock_vy = std::sin(angle) * speed;
}

bool
Enemy::on_screen(double margin) const {
	const Rectangle v = DataCenter::get_instance()->camera->view();
	const Point p = get_position();
	return p.x >= v.x1 + margin && p.x <= v.x2 - margin && p.y >= v.y1 + margin && p.y <= v.y2 - margin;
}

bool
Enemy::hero_in_reach(const Hero &hero) const {
	const Point p = get_position();
	const Point h = hero.get_position();
	if(Point::dist(p, h) > attack_reach) return false;
	// The hero must be on the side the enemy is facing (a little overlap behind is allowed).
	const double ahead = (h.x - p.x) * (face_left ? -1 : 1);
	return ahead >= -hero.get_radius();
}

HitResult
Enemy::take_damage(int damage, double angle, double knockback) {
	if(state == State::DYING) return HitResult::IGNORED;
	HP -= damage;
	flash_timer = EnemySetting::flash_frames;
	push(angle, knockback);
	SoundCenter::get_instance()->play_effect(Sounds::HIT, 0.45f,
		static_cast<float>(GameMath::random_real(0.9, 1.1)), EnemySetting::hit_sound_gap);
	if(HP <= 0) {
		HP = 0;
		state = State::DYING;
		anim_death.reset();
		fade_timer = EnemySetting::fade_frames;
		DataCenter *DC = DataCenter::get_instance();
		++DC->kills;
		if(DC->hero != nullptr) DC->hero->add_ultimate_charge(1);
		drop_loot();
	} else if(knockback >= EnemySetting::stagger_knockback) {
		state = State::HURT;
		anim_hurt.reset();
	}
	return HitResult::HIT;
}

void
Enemy::drop_loot() {
	using namespace EnemySetting;
	DataCenter *DC = DataCenter::get_instance();
	const Point p = get_position();
	DC->pickups.push_back(new ExpGem(p, exp_value));
	if(GameMath::random_real(0, 1) < heart_drop_chance) {
		const Point spot = GameMath::offset(p, GameMath::random_real(0, 2 * GameMath::PI), heart_drop_distance);
		DC->pickups.push_back(new HeartPickup(DC->world->clamp(spot, 20)));
	}
	if(GameMath::random_real(0, 1) < potion_drop_chance) {
		const Point spot = GameMath::offset(p, GameMath::random_real(0, 2 * GameMath::PI), potion_drop_distance);
		DC->pickups.push_back(Potion::random(DC->world->clamp(spot, 20)));
	}
}

void
Enemy::scale_HP(double factor) {
	max_HP = std::max(1, static_cast<int>(std::lround(max_HP * factor)));
	HP = max_HP;
}

void
Enemy::kill() {
	if(state == State::DYING) return;
	HP = 0;
	state = State::DYING;
	anim_death.reset();
	fade_timer = EnemySetting::fade_frames;
}

void
Enemy::vanish() {
	HP = 0;
	state = State::DYING;
	gone = true;
}

bool
Enemy::is_dead() const {
	return gone || (state == State::DYING && anim_death.is_finished() && fade_timer == 0);
}

double
Enemy::get_sort_y() const {
	return get_position().y + foot_offset * draw_scale;
}

void
Enemy::draw() {
	const Point p = get_position();
	const double s = draw_scale;
	// Fade out after the death animation.
	float a = 1;
	if(state == State::DYING && anim_death.is_finished())
		a = static_cast<float>(fade_timer) / EnemySetting::fade_frames;
	// shadow on the ground
	al_draw_filled_ellipse(p.x, p.y + foot_offset * s, radius * 0.8, radius * 0.3, al_map_rgba_f(0, 0, 0, 0.3f * a));
	// own color, with a red flash when hit (colors are premultiplied by alpha)
	const float flash = (flash_timer > 0) ? 0.4f : 1;
	const ALLEGRO_COLOR tint = (flash_timer > 0)
		? al_map_rgba_f(a, tint_g * flash * a, tint_b * flash * a, a)
		: al_map_rgba_f(tint_r * a, tint_g * a, tint_b * a, a);
	// The frame center is placed so that the body lands on the hit box.
	const double cx = p.x - sprite_offset_x * s * (face_left ? -1 : 1);
	const double cy = p.y - sprite_offset_y * s + sprite_bob();
	current_animation().draw(cx, cy, s, face_left, tint);
	if(state != State::DYING) draw_effects();
	// HP bar once damaged
	if(show_HP_bar && state != State::DYING && HP < max_HP) {
		const double w = 36, h = 5;
		const double x1 = p.x - w / 2;
		const double y1 = p.y - body_top * s - 10 + sprite_bob();
		al_draw_filled_rectangle(x1, y1, x1 + w, y1 + h, al_map_rgb(40, 20, 20));
		al_draw_filled_rectangle(x1, y1, x1 + w * HP / max_HP, y1 + h, al_map_rgb(220, 50, 50));
	}
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}
