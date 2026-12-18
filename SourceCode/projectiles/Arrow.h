#ifndef ARROW_H_INCLUDED
#define ARROW_H_INCLUDED

#include "Projectile.h"

/**
 * @brief The hero's arrow, drawn with primitives (shaft, head and feathers) pointing in its flying direction.
 */
class Arrow : public Projectile
{
public:
	/**
	 * @see Projectile::Projectile
	 */
	Arrow(const Point &pos, double angle, double speed, double range, int damage, int pierce);
	void draw() override;
};

#endif
