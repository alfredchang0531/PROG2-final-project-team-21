#ifndef FALLINGARROW_H_INCLUDED
#define FALLINGARROW_H_INCLUDED

#include "Effect.h"
#include "../shapes/Point.h"

/**
 * @brief One arrow of the bow's Arrow Rain: it drops from the sky onto a spot, sticks in the ground and fades.
 * @details Only a picture: the damage of the rain is dealt by ArrowRain to every enemy in its circle.
 * While falling it is drawn over the characters; once stuck in the ground, under them.
 */
class FallingArrow : public Effect
{
public:
	/**
	 * @param target the spot it lands on, in world coordinates.
	 */
	FallingArrow(const Point &target);
	void update() override;
	void draw() const override;
	void draw_ground() const override;
	bool is_finished() const override;
	bool has_landed() const;
private:
	Point target;
	/**
	 * @brief Lean of the arrow away from straight down, in radians.
	 */
	double tilt;
	int age = 0;
};

#endif
