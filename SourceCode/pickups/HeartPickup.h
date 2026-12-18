#ifndef HEARTPICKUP_H_INCLUDED
#define HEARTPICKUP_H_INCLUDED

#include "Pickup.h"

/**
 * @brief A heart that heals one heart. Enemies sometimes drop one next to their EXP gem.
 * @details It is ignored while the hero has all hearts, so it is never wasted,
 * and it disappears after a while (blinking first) so hearts do not pile up.
 */
class HeartPickup : public Pickup
{
public:
	HeartPickup(const Point &pos);
	void draw() override;
protected:
	void on_collect(Hero &hero) override;
	bool wanted_by(const Hero &hero) const override;
	int lifetime() const override;
};

#endif
