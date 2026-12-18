#ifndef SWORDWAVE_H_INCLUDED
#define SWORDWAVE_H_INCLUDED

#include "Projectile.h"

/**
 * @brief Crescent of light sent forward by a slash (Sword Wave upgrade).
 * @details It flies straight, passes through every enemy (hitting each once) and fades out at the end of its range.
 * A skeleton's shield still stops it. Drawn with arcs that bulge in its flying direction.
 */
class SwordWave : public Projectile
{
public:
	/**
	 * @param pos start position in world coordinates.
	 * @param angle flying direction in radians.
	 * @param damage damage to each enemy it passes.
	 */
	SwordWave(const Point &pos, double angle, int damage);
	void draw() override;
};

#endif
