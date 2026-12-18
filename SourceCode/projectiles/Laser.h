#ifndef LASER_H_INCLUDED
#define LASER_H_INCLUDED

#include "Projectile.h"

/**
 * @brief The flying eye's beam: a straight line that appears at once, stays for a moment and fades.
 * @details Unlike other projectiles it does not move. It hurts whatever crosses the line while it is visible,
 * but each target only once. The sword's block stops it when the hero faces the eye;
 * with the reflect upgrade the hero answers with a beam of their own (drawn blue) back along the same line.
 */
class Laser : public Projectile
{
public:
	/**
	 * @param origin start of the beam in world coordinates.
	 * @param angle direction of the beam in radians.
	 * @param damage damage on hit (hearts for the hero, HP for enemies).
	 * @param faction ENEMY for the flying eye's beam, PLAYER for a reflected one.
	 */
	Laser(const Point &origin, double angle, int damage, Faction faction = Faction::ENEMY);
	void update() override;
	void draw() override;
	bool hits(const Entity &target) const override;
	Point get_source() const override { return get_position(); }
	void after_hit(const Entity &target, HitResult result) override;
	/**
	 * @brief The beam stays as it is (it can no longer hurt the blocker) and a new beam of the hero's
	 * shoots from the blocker back along the line.
	 */
	void reflect(const Entity &blocker, int new_damage) override;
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
