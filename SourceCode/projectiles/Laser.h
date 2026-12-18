#ifndef LASER_H_INCLUDED
#define LASER_H_INCLUDED

#include "Projectile.h"

/**
 * @brief The flying eye's beam: a straight line that appears at once, stays for a moment and fades.
 * @details Unlike other projectiles it does not move. It hurts whatever crosses the line while it is visible,
 * but each target only once. The sword's block stops it when the hero faces the eye.
 */
class Laser : public Projectile
{
public:
	/**
	 * @param origin start of the beam in world coordinates.
	 * @param angle direction of the beam in radians.
	 * @param damage hearts the hero loses when hit.
	 */
	Laser(const Point &origin, double angle, int damage);
	void update() override;
	void draw() override;
	bool hits(const Entity &target) const override;
	Point get_source() const override { return get_position(); }
	void after_hit(const Entity &target, HitResult result) override;
	Point get_end() const;
	/**
	 * @brief Length of every laser beam in pixels.
	 */
	static double length();
private:
	/**
	 * @brief Frames left before the beam is gone.
	 */
	int timer;
};

#endif
