#ifndef BOW_H_INCLUDED
#define BOW_H_INCLUDED

#include "Weapon.h"

/**
 * @brief Ranged weapon.
 * @details Left mouse: shoot arrows toward the mouse (hold to keep shooting).
 * Unaimed arrows scatter a few degrees at random.
 * Right mouse (hold): aim. The hero walks at half speed and an aim line is shown;
 * aimed arrows fly straight, faster and farther, and deal double damage with the matching upgrade.
 * The number of arrows and their pierce come from HeroStats, so upgrades only change numbers.
 */
class Bow : public Weapon
{
public:
	const char *get_name() const override { return "Bow"; }
	void update(Hero &hero, bool primary, bool secondary) override;
	void draw(const Hero &hero) const override;
	void reset() override;
	double move_speed_factor() const override;
	bool is_aiming() const { return aiming; }
private:
	bool aiming = false;
	/**
	 * @brief Frames since the last shot, used to animate the bow string.
	 */
	int release_timer = 0;
};

#endif
