#ifndef HEALER_H_INCLUDED
#define HEALER_H_INCLUDED

#include "Enemy.h"

/**
 * @brief A green spirit summoned by the Skeleton King at half HP. It never attacks:
 * it walks to the boss and, when it touches it, heals the boss and disappears.
 * @details The player has to stop the healers on their way. A faint green line on the ground
 * shows which way each one is heading. Without a boss (debug spawn) it just keeps a distance from the hero.
 * It reuses the mushroom's sprites, tinted green.
 */
class Healer : public Enemy
{
public:
	Healer(const Point &pos);
	/**
	 * @brief Part of the boss's maximum HP that one healer restores.
	 */
	static double heal_fraction();
	/**
	 * @brief The line toward the boss.
	 */
	void draw_ground() override;
protected:
	void chase(const Hero &hero) override;
	bool should_attack(const Hero &hero) const override { (void)hero; return false; }
	/**
	 * @brief A pulsing green plus sign over the head.
	 */
	void draw_effects() const override;
};

#endif
