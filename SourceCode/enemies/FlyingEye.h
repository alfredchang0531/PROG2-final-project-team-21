#ifndef FLYINGEYE_H_INCLUDED
#define FLYINGEYE_H_INCLUDED

#include "Enemy.h"

/**
 * @brief Fragile flying enemy that circles the hero at a distance and fires a laser beam.
 * @details When it attacks, it locks its aim at the hero and curls up to charge; a thin red line shows
 * where the beam will go. Then the beam fires along that line. Step out of the line, or block it with the sword.
 * It only attacks while on screen.
 */
class FlyingEye : public Enemy
{
public:
	FlyingEye(const Point &pos);
	/**
	 * @brief Direction the current (or last) laser is aimed at, in radians.
	 */
	double get_aim_angle() const { return aim_angle; }
protected:
	void chase(const Hero &hero) override;
	bool should_attack(const Hero &hero) const override;
	void on_attack_start(const Hero &hero) override;
	void on_attack_frame(Hero &hero) override;
	void draw_effects() const override;
	double sprite_bob() const override;
private:
	/**
	 * @brief Where the laser starts: just in front of the eye.
	 */
	Point laser_origin() const;
	double aim_angle = 0;
	/**
	 * @brief Value of age when the current attack started.
	 */
	int attack_start_age = 0;
	/**
	 * @brief +1 or -1: which way it circles around the hero.
	 */
	int orbit_direction;
};

#endif
