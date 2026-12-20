#ifndef SWORD_H_INCLUDED
#define SWORD_H_INCLUDED

#include "Weapon.h"
#include "../shapes/Point.h"
#include <vector>

/**
 * @brief Melee weapon.
 * @details Left mouse: slash toward the mouse. A slash hits every enemy inside a fan in front of the hero,
 * each enemy at most once per slash, and knocks them back. Slashes alternate between two animations.
 * Right mouse (hold): block. Attacks coming from the front arc are blocked; the hero walks slowly
 * and cannot slash while blocking.
 * Upgrades: melee_range makes the fan longer, Sword Wave adds a flying wave to every slash,
 * and Mirror Guard sends blocked shots back (handled by OperationCenter and Projectile::reflect).
 */
class Sword : public Weapon
{
public:
	const char *get_name() const override { return "Sword"; }
	void update(Hero &hero, bool primary, bool secondary) override;
	void draw(const Hero &hero) const override;
	/**
	 * @brief Whirlwind, starting toward the mouse.
	 */
	Ultimate *create_ultimate(const Hero &hero) const override;
	void reset() override;
	double move_speed_factor() const override;
	bool blocks(const Hero &hero, double attacker_angle) const override;
	bool is_blocking() const { return blocking; }
	bool is_swinging() const { return swing_timer > 0; }
	/**
	 * @brief Whether a round target is inside the slash fan.
	 * @param center the hero's position.
	 * @param angle direction of the slash.
	 * @param range reach of the slash, measured to the edge of the target.
	 */
	static bool in_slash_area(const Point &center, double angle, double range, const Point &target, double target_radius);
private:
	/**
	 * @brief Damage every enemy in the slash fan that this slash has not hit yet.
	 */
	void apply_hits(Hero &hero);
	/**
	 * @brief Send a SwordWave in the slash direction (Sword Wave upgrade).
	 */
	void launch_wave(Hero &hero);
	/**
	 * @brief Whether the current frame of the slash deals damage.
	 */
	bool in_hit_window() const;
	bool blocking = false;
	/**
	 * @brief Frames left in the current slash (0 = not slashing).
	 */
	int swing_timer = 0;
	double swing_angle = 0;
	/**
	 * @brief Animation of the current slash: 1 or 2 (alternates).
	 */
	int combo = 0;
	/**
	 * @brief Ids of the enemies the current slash has already hit.
	 */
	std::vector<int> hit_ids;
};

#endif
