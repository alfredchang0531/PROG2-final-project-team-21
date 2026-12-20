#ifndef POTION_H_INCLUDED
#define POTION_H_INCLUDED

#include "Pickup.h"
#include "../hero/Buff.h"

/**
 * @brief A potion that some enemies drop (2%). Drinking it gives the hero one timed Buff.
 * @details Which buff it holds is decided when it drops, and its color shows it
 * (cyan: Haste, gold: Invincible, red: Fury). It disappears after a while, blinking first.
 */
class Potion : public Pickup
{
public:
	Potion(const Point &pos, Buff buff);
	/**
	 * @brief A potion with a random buff.
	 */
	static Potion *random(const Point &pos);
	void draw() override;
	Buff get_buff() const { return buff; }
	/**
	 * @brief Draw a potion bottle centered at (x, y); also used by the HUD and the how-to page.
	 * @param scale 1 is the size on the ground (about 18 x 26 pixels).
	 */
	static void draw_bottle(double x, double y, Buff buff, double scale = 1);
protected:
	void on_collect(Hero &hero) override;
	int lifetime() const override;
private:
	Buff buff;
};

#endif
