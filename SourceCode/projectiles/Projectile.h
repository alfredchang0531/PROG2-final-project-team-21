#ifndef PROJECTILE_H_INCLUDED
#define PROJECTILE_H_INCLUDED

#include "../Object.h"
#include "../shapes/Point.h"
#include <vector>

class Entity;

/**
 * @brief Which side fired a projectile. Player projectiles hit enemies, enemy projectiles hit the hero.
 */
enum class Faction {
	PLAYER, ENEMY
};

/**
 * @brief Base class of everything that flies in a straight line and hurts on contact (arrows, enemy spores, ...).
 * @details The hit box (Object::shape) is a Circle. A projectile disappears when it has flown its range,
 * leaves the world, or has hit (pierce + 1) different targets. It never hits the same target twice.
 * Child classes only decide how the projectile looks.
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
	bool is_alive() const { return alive; }
	Faction get_faction() const { return faction; }
	int get_damage() const { return damage; }
	double get_angle() const { return angle; }
	Point get_position() const;
	/**
	 * @brief Whether this projectile may still hit the target (it has not hit it before).
	 */
	bool can_hit(const Entity &target) const;
	/**
	 * @brief Record a hit on target. Uses up one pierce, or removes the projectile when none is left.
	 */
	void register_hit(const Entity &target);
	/**
	 * @brief Remove the projectile, e.g. when it is blocked.
	 */
	void destroy() { alive = false; }
	/**
	 * @brief Draw the hit box outline (debug view).
	 */
	void draw_hitbox() const;
protected:
	double angle;
	double vx, vy;
	double remaining_range;
	int damage;
	int pierce_left;
	Faction faction;
	bool alive;
	/**
	 * @brief Ids of the entities already hit.
	 */
	std::vector<int> hit_ids;
};

#endif
