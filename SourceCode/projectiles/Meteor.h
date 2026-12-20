#ifndef METEOR_H_INCLUDED
#define METEOR_H_INCLUDED

#include "Projectile.h"

/**
 * @brief The Skeleton King's falling meteor. It cannot be blocked: the only way out is to leave the red circle.
 * @details A red warning circle appears on the ground and fills up for one second while a burning rock falls.
 * When the rock lands, everything inside the circle is hit once, then the blast fades and a scorch mark stays for a moment.
 * The projectile does not move; it stays where it was dropped.
 */
class Meteor : public Projectile
{
public:
	/**
	 * @param target where the meteor lands, in world coordinates.
	 * @param damage hearts the hero loses when hit.
	 */
	Meteor(const Point &target, int damage);
	void update() override;
	/**
	 * @brief The falling rock and the blast.
	 */
	void draw() override;
	/**
	 * @brief The warning circle, the rock's shadow and the scorch mark.
	 */
	void draw_ground() override;
	/**
	 * @brief Only on the frames the rock lands, and only targets inside the circle.
	 */
	bool hits(const Entity &target) const override;
	bool blockable() const override { return false; }
	Point get_source() const override { return get_position(); }
	/**
	 * @brief The blast stays; it just never hurts the same target twice.
	 */
	void after_hit(const Entity &target, HitResult result) override;
	/**
	 * @brief Whether the rock has hit the ground.
	 */
	bool has_landed() const;
	/**
	 * @brief Radius of the warning circle and the blast.
	 */
	static double blast_radius();
	/**
	 * @brief Frames from dropping the meteor until it lands.
	 */
	static int warning_frames();
private:
	/**
	 * @brief Frames since the meteor was dropped.
	 */
	int timer = 0;
};

#endif
