#include "Enemy.h"
#include "Goblin.h"
#include "../hero/Hero.h"
#include "../core/WorldMap.h"
#include "../data/DataCenter.h"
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
}

Enemy*
Enemy::create(EnemyType type, const Point &pos) {
	switch(type) {
		case EnemyType::GOBLIN: return new Goblin(pos);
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
		case State::HURT: return anim_hurt;
		case State::DYING: return anim_death;
		case State::CHASE: break;
	}
	const Hero *hero = DataCenter::get_instance()->hero;
	return (hero != nullptr && hero->is_dead()) ? anim_idle : anim_move;
}

void
Enemy::update() {
	DataCenter *DC = DataCenter::get_instance();
	Hero &hero = *DC->hero;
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
			current_animation().update();
			if(hero.is_dead()) break;
			face_left = hero.get_position().x < get_position().x;
			if(cooldown_timer == 0 && should_attack(hero)) {
				state = State::ATTACK;
				anim_attack.reset();
				attack_done = false;
			} else {
				chase(hero);
			}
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
	DataCenter *DC = DataCenter::get_instance();
	const Point p = get_position();
	const Point h = hero.get_position();
	const double d = Point::dist(p, h);
	// Stop a little inside attack range instead of pushing into the hero.
	const double stop = attack_range * 0.8;
	if(d <= stop) return;
	const double step = std::min(speed / DC->FPS, d - stop);
	set_position(Point{p.x + (h.x - p.x) / d * step, p.y + (h.y - p.y) / d * step});
}

bool
Enemy::should_attack(const Hero &hero) const {
	return Point::dist(get_position(), hero.get_position()) <= attack_range;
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

void
Enemy::on_attack_frame(Hero &hero) {
	if(hero_in_reach(hero)) hero.take_hit(damage, get_position());
}

void
Enemy::take_damage(int damage, double angle, double knockback) {
	if(state == State::DYING) return;
	HP -= damage;
	flash_timer = EnemySetting::flash_frames;
	knock_vx = std::cos(angle) * knockback;
	knock_vy = std::sin(angle) * knockback;
	if(HP <= 0) {
		HP = 0;
		state = State::DYING;
		anim_death.reset();
		fade_timer = EnemySetting::fade_frames;
		return;
	}
	if(knockback >= EnemySetting::stagger_knockback) {
		state = State::HURT;
		anim_hurt.reset();
	}
}

bool
Enemy::is_dead() const {
	return state == State::DYING && anim_death.is_finished() && fade_timer == 0;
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
	// shadow
	al_draw_filled_ellipse(p.x, p.y + foot_offset * s, radius * 0.8, radius * 0.3, al_map_rgba_f(0, 0, 0, 0.3f * a));
	// red flash when hit (colors are premultiplied by alpha)
	const ALLEGRO_COLOR tint = (flash_timer > 0)
		? al_map_rgba_f(a, 0.4f * a, 0.4f * a, a)
		: al_map_rgba_f(a, a, a, a);
	current_animation().draw(p.x, p.y - sprite_offset_y * s, s, face_left, tint);
	// HP bar once damaged
	if(state != State::DYING && HP < max_HP) {
		const double w = 36, h = 5;
		const double x1 = p.x - w / 2;
		const double y1 = p.y - radius - 18;
		al_draw_filled_rectangle(x1, y1, x1 + w, y1 + h, al_map_rgb(40, 20, 20));
		al_draw_filled_rectangle(x1, y1, x1 + w * HP / max_HP, y1 + h, al_map_rgb(220, 50, 50));
	}
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}
