#ifndef SUMMONPORTAL_H_INCLUDED
#define SUMMONPORTAL_H_INCLUDED

#include "Effect.h"
#include "../shapes/Point.h"

/**
 * @brief The dark circle that opens on the ground before the boss appears, so the player sees where it will come out.
 * @details The circle grows, runes turn around it, and at the end a column of light rises. The spawner creates
 * the boss on its center when it finishes.
 */
class SummonPortal : public Effect
{
public:
	/**
	 * @param pos center in world coordinates.
	 * @param frames how long it lasts.
	 */
	SummonPortal(const Point &pos, int frames);
	void update() override;
	/**
	 * @brief The column of light at the end.
	 */
	void draw() const override;
	/**
	 * @brief The circle and the runes.
	 */
	void draw_ground() const override;
	bool is_finished() const override;
private:
	Point pos;
	int frames;
	int timer = 0;
};

#endif
