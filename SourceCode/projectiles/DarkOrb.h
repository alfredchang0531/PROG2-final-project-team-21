#ifndef DARKORB_H_INCLUDED
#define DARKORB_H_INCLUDED

#include "Projectile.h"

/**
 * @brief The Skeleton King's barrage shot: a glowing purple orb that flies straight.
 * @details It is a normal enemy projectile, so the sword's block stops it, and with the reflect upgrade
 * it flies back at the boss (drawn blue). Drawn with primitives, with a short fading trail.
 */
class DarkOrb : public Projectile
{
public:
	/**
	 * @param pos start position in world coordinates.
	 * @param angle flying direction in radians.
	 * @param damage hearts the hero loses when hit.
	 */
	DarkOrb(const Point &pos, double angle, int damage);
	void update() override;
	void draw() override;
private:
	/**
	 * @brief Frames since it was fired, for the pulsing glow.
	 */
	int age = 0;
};

#endif
