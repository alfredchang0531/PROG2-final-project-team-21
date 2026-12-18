#ifndef SPORE_H_INCLUDED
#define SPORE_H_INCLUDED

#include "Projectile.h"
#include "../core/Animation.h"

/**
 * @brief The mushroom's slow, pulsing spore ball. It pops when it hits, is blocked, or runs out of range.
 */
class Spore : public Projectile
{
public:
	/**
	 * @param pos start position in world coordinates.
	 * @param angle flying direction in radians.
	 * @param damage hearts the hero loses when hit.
	 */
	Spore(const Point &pos, double angle, int damage);
	void update() override;
	void draw() override;
protected:
	void on_destroy() override;
private:
	Animation animation;
};

#endif
