#ifndef ARROWRAIN_H_INCLUDED
#define ARROWRAIN_H_INCLUDED

#include "Ultimate.h"
#include "../shapes/Point.h"

/**
 * @brief The bow's ultimate: for 3 seconds arrows rain down on a wide circle at the mouse cursor.
 * @details The circle follows the cursor (a little behind it), so the player can steer the rain.
 * Several times a second every enemy inside the circle takes damage. The falling arrows are FallingArrow effects.
 * The hero keeps shooting and moving normally meanwhile.
 */
class ArrowRain : public Ultimate
{
public:
	/**
	 * @param center where the rain starts (the mouse cursor), in world coordinates.
	 */
	ArrowRain(const Point &center);
	const char *get_name() const override { return "Arrow Rain"; }
	void draw_ground(const Hero &hero) const override;
	Point get_center() const { return center; }
	static double radius();
	/**
	 * @brief Damage of one hit for the hero's current attack.
	 */
	static int hit_damage(const Hero &hero);
	/**
	 * @brief Frames between two hits on the enemies in the circle.
	 */
	static int hit_interval();
protected:
	void act(Hero &hero, int elapsed) override;
private:
	Point center;
};

#endif
