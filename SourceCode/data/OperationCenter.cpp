#include "OperationCenter.h"
#include "DataCenter.h"
#include "../hero/Hero.h"
#include "../enemies/Enemy.h"
#include "../enemies/Spawner.h"
#include "../enemies/SkeletonKing.h"
#include "../projectiles/Projectile.h"
#include "../effects/Effect.h"
#include "../pickups/Pickup.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../core/WorldMap.h"
#include <algorithm>
#include <cmath>
#include <vector>

// fixed settings
namespace OperationSetting {
	/**
	 * @brief Knockback of a player projectile (pixels per second). Too weak to interrupt an enemy.
	 */
	constexpr double projectile_knockback = 120;
	/**
	 * @brief A reflected shot deals the hero's attack times this (the same as a slash).
	 */
	constexpr double reflect_damage_multiplier = 2;
}

/**
 * @details Order: clock and spawner, the hero, enemies, projectiles, effects, pickups, then interactions, cleanup,
 * and finally the camera follows the hero's new position.
 */
void
OperationCenter::update() {
	DataCenter *DC = DataCenter::get_instance();
	if(DC->hero == nullptr) return;
	// The clock and the spawner stop once the hero dies or the boss is beaten.
	const bool boss_beaten = DC->spawner != nullptr && DC->spawner->boss_defeated();
	if(!DC->hero->is_dead() && !boss_beaten) {
		DC->play_time += 1 / DC->FPS;
		if(DC->spawner != nullptr) DC->spawner->update();
	}
	DC->hero->update();
	// By index: the boss summons enemies during its update, which would break a range-for
	// (the new ones are updated later in this same loop).
	for(size_t i = 0; i < DC->enemies.size(); ++i) DC->enemies[i]->update();
	for(Projectile *p : DC->projectiles) p->update();
	for(Effect *e : DC->effects) e->update();
	for(Pickup *p : DC->pickups) p->update();
	handle_projectile_hits();
	separate_characters();
	remove_finished();
	DC->camera->update(DC->hero->get_position());
}

void
OperationCenter::handle_projectile_hits() {
	DataCenter *DC = DataCenter::get_instance();
	Hero &hero = *DC->hero;
	const int reflect_damage = static_cast<int>(std::lround(hero.attack_damage() * OperationSetting::reflect_damage_multiplier));
	// By index: a reflected laser adds a new projectile to the list during the loop,
	// which would break a range-for (the new one is checked later in this same loop).
	for(size_t i = 0; i < DC->projectiles.size(); ++i) {
		Projectile *p = DC->projectiles[i];
		if(!p->is_alive()) continue;
		if(p->get_faction() == Faction::PLAYER) {
			for(Enemy *enemy : DC->enemies) {
				if(enemy->is_dying() || !p->can_hit(*enemy) || !p->hits(*enemy)) continue;
				const HitResult result = enemy->take_damage(p->get_damage(), p->get_angle(), OperationSetting::projectile_knockback);
				p->after_hit(*enemy, result);
				if(!p->is_alive()) break;
			}
		} else {
			if(!p->can_hit(hero) || !p->hits(hero)) continue;
			// A block works when the hero faces where the shot comes from.
			const HitResult result = hero.take_hit(p->get_damage(), p->get_source(), p->blockable());
			if(result == HitResult::BLOCKED && hero.stats.block_reflect) p->reflect(hero, reflect_damage);
			else p->after_hit(hero, result);
		}
	}
}

/**
 * @details Every pair of overlapping enemies moves apart by half the overlap each.
 * The hero is never pushed: an enemy overlapping the hero moves out by the whole overlap.
 */
void
OperationCenter::separate_characters() {
	DataCenter *DC = DataCenter::get_instance();
	std::vector<Enemy*> &enemies = DC->enemies;
	for(size_t i = 0; i < enemies.size(); ++i) {
		if(enemies[i]->is_dying()) continue;
		for(size_t j = i + 1; j < enemies.size(); ++j) {
			if(enemies[j]->is_dying()) continue;
			Point a = enemies[i]->get_position();
			Point b = enemies[j]->get_position();
			const double min_d = enemies[i]->get_radius() + enemies[j]->get_radius();
			double d = Point::dist(a, b);
			if(d >= min_d) continue;
			// Exactly on top of each other: pick any direction.
			double nx = 1, ny = 0;
			if(d > 1e-6) {
				nx = (b.x - a.x) / d;
				ny = (b.y - a.y) / d;
			}
			const double push = (min_d - d) / 2;
			enemies[i]->set_position(DC->world->clamp(Point{a.x - nx * push, a.y - ny * push}, enemies[i]->get_radius()));
			enemies[j]->set_position(DC->world->clamp(Point{b.x + nx * push, b.y + ny * push}, enemies[j]->get_radius()));
		}
	}
	const Point h = DC->hero->get_position();
	for(Enemy *enemy : enemies) {
		if(enemy->is_dying()) continue;
		const Point e = enemy->get_position();
		const double min_d = enemy->get_radius() + DC->hero->get_radius();
		const double d = Point::dist(h, e);
		if(d >= min_d) continue;
		const double angle = (d > 1e-6) ? GameMath::angle_to(h, e) : 0;
		enemy->set_position(DC->world->clamp(GameMath::offset(h, angle, min_d), enemy->get_radius()));
	}
}

void
OperationCenter::remove_finished() {
	DataCenter *DC = DataCenter::get_instance();
	std::vector<Enemy*> &enemies = DC->enemies;
	enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [DC](Enemy *e) {
		if(!e->is_dead()) return false;
		if(e == DC->boss) DC->boss = nullptr;
		delete e;
		return true;
	}), enemies.end());
	std::vector<Projectile*> &projectiles = DC->projectiles;
	projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](Projectile *p) {
		if(p->is_alive()) return false;
		delete p;
		return true;
	}), projectiles.end());
	std::vector<Effect*> &effects = DC->effects;
	effects.erase(std::remove_if(effects.begin(), effects.end(), [](Effect *e) {
		if(!e->is_finished()) return false;
		delete e;
		return true;
	}), effects.end());
	std::vector<Pickup*> &pickups = DC->pickups;
	pickups.erase(std::remove_if(pickups.begin(), pickups.end(), [](Pickup *p) {
		if(!p->is_finished()) return false;
		delete p;
		return true;
	}), pickups.end());
}

/**
 * @details Called in world coordinates (Camera::apply). Things drawn later appear on top.
 * The ground layer (warning circles, aim fans) comes first, so every character stands on it.
 * Characters are drawn from top to bottom of the screen (by their feet), so the lower one is in front.
 */
void
OperationCenter::draw() {
	DataCenter *DC = DataCenter::get_instance();
	if(DC->hero == nullptr) return;
	DC->world->draw(DC->camera->view());
	for(Effect *e : DC->effects) e->draw_ground();
	for(Projectile *p : DC->projectiles) p->draw_ground();
	for(Enemy *enemy : DC->enemies) if(!enemy->is_dying()) enemy->draw_ground();
	DC->hero->draw_ground();
	// dying enemies lie under everyone else, and their drops on top of them
	std::vector<Entity*> characters;
	characters.push_back(DC->hero);
	for(Enemy *enemy : DC->enemies) {
		if(enemy->is_dying()) enemy->draw();
		else characters.push_back(enemy);
	}
	for(Pickup *p : DC->pickups) p->draw();
	std::stable_sort(characters.begin(), characters.end(), [](const Entity *a, const Entity *b) {
		return a->get_sort_y() < b->get_sort_y();
	});
	for(Entity *c : characters) c->draw();
	for(Projectile *p : DC->projectiles) p->draw();
	for(Effect *e : DC->effects) e->draw();
	DC->hero->draw_weapon();
}
