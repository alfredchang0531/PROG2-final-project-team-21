#ifndef PROJECTILE_H_INCLUDED
#define PROJECTILE_H_INCLUDED

#include "../Object.h"
#include "../core/Entity.h"
#include "../shapes/Point.h"
#include <vector>

/**
 * @brief Which side fired a projectile. Player projectiles hit enemies, enemy projectiles hit the hero.
 */
enum class Faction {
	PLAYER, ENEMY
};

/**
 * @brief Base class of every attack that exists on its own after it is fired (arrows, spores, lasers).
 * @details By default a projectile flies in a straight line and its hit box (Object::shape) is a Circle.
 * It disappears when it has flown its range, leaves the world, is blocked, or has hit (pierce + 1) different targets.
 * It never hits the same target twice.
 * Child classes decide how it looks, and may change how it moves (update), what it touches (hits)
 * and what a hit does to it (after_hit).
 */
class Projectile : public Object
{
public:
	/**
	 * @param pos start position in world coordinates.
	 * @param angle flying direction in radians (see GameMath).
	 * @param speed pixels per second.
	 * @param range distance in pixels before the projectile disappears.
	 * @param damage damage dealt on hit.
	 * @param faction the side that fired it.
	 * @param radius hit box radius in pixels.
	 * @param pierce number of extra targets it can pass through (0 = stops at the first target).
	 */
	Projectile(const Point &pos, double angle, double speed, double range,
		int damage, Faction faction, double radius, int pierce);
	virtual ~Projectile() {}
	/**
	 * @brief Move one frame forward.
	 */
	virtual void update();
	/**
	 * @brief Whether the projectile touches the target this frame. Default: the hit boxes overlap.
	 */
	virtual bool hits(const Entity &target) const;
	/**
	 * @brief Where the attack comes from, used to decide whether a shield faces it.
	 * Default: a point behind the projectile, along its flying direction.
	 */
	virtual Point get_source() const;
	/**
	 * @brief Called after the projectile reached a target.
	 * @details Default: a hit uses up one pierce (or removes the projectile), a block removes it,
	 * and an ignored hit (invincible or dying target) lets it fly on.
	 */
	virtual void after_hit(const Entity &target, HitResult result);
	/**
	 * @brief Called instead of after_hit when the hero blocks this enemy shot and has the reflect upgrade.
	 * @details Default: the shot turns around, flies back twice as fast with its full range,
	 * and now belongs to the hero, dealing new_damage to enemies.
	 * @param blocker the character whose block sent it back.
	 */
	virtual void reflect(const Entity &blocker, int new_damage);
	/**
	 * @brief Whether a shield (the hero's sword block) can stop this projectile. Default: yes.
	 */
	virtual bool blockable() const { return true; }
	bool is_alive() const { return alive; }
	Faction get_faction() const { return faction; }
	int get_damage() const { return damage; }
	double get_angle() const { return angle; }
	Point get_position() const;
	/**
	 * @brief Whether this projectile may still hit the target (it is alive and has not hit it before).
	 */
	bool can_hit(const Entity &target) const;
	/**
	 * @brief Remove the projectile.
	 */
	void destroy();
	/**
	 * @brief Draw the hit box outline (debug view).
	 */
	void draw_hitbox() const;
protected:
	/**
	 * @brief Called once when the projectile disappears for any reason, e.g. to leave an effect behind.
	 */
	virtual void on_destroy() {}
	/**
	 * @brief Remember the target so it is never hit again.
	 */
	void remember_hit(const Entity &target);
	double angle;
	double vx, vy;
	/**
	 * @brief Range when fired, and the distance it can still fly.
	 */
	double full_range;
	double remaining_range;
	int damage;
	int pierce_left;
	Faction faction;
private:
	bool alive;
	/**
	 * @brief Ids of the entities already hit.
	 */
	std::vector<int> hit_ids;
};

#endif
