#ifndef EXPGEM_H_INCLUDED
#define EXPGEM_H_INCLUDED

#include "Pickup.h"

/**
 * @brief A crystal that gives EXP. Every enemy drops one; tougher enemies drop more valuable gems.
 * @details Drawn with primitives: a diamond whose color and size show its value (1 blue, 2 green, 3+ purple).
 * Gems never disappear.
 */
class ExpGem : public Pickup
{
public:
	/**
	 * @param value EXP given to the hero.
	 */
	ExpGem(const Point &pos, int value);
	void draw() override;
	int get_value() const { return value; }
	/**
	 * @brief Draw a gem of the given value centered at (x, y), without its shadow; also used by the how-to page.
	 */
	static void draw_gem(double x, double y, int value);
protected:
	void on_collect(Hero &hero) override;
private:
	int value;
};

#endif
