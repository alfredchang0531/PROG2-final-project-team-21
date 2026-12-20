#ifndef HEALEFFECT_H_INCLUDED
#define HEALEFFECT_H_INCLUDED

#include "Effect.h"
#include "../shapes/Point.h"

/**
 * @brief Green plus signs that rise and fade, shown when a healer heals the boss.
 */
class HealEffect : public Effect
{
public:
	/**
	 * @param pos center in world coordinates.
	 */
	HealEffect(const Point &pos);
	void update() override;
	void draw() const override;
	bool is_finished() const override;
private:
	Point pos;
	int timer;
};

#endif
