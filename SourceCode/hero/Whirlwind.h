#ifndef WHIRLWIND_H_INCLUDED
#define WHIRLWIND_H_INCLUDED

#include "Ultimate.h"

/**
 * @brief The sword's ultimate: the hero spins with the sword for 3 seconds and cannot be hurt.
 * @details Several times a second every enemy around the hero is hit and knocked away.
 * The hero can still walk (a little slower) but cannot slash, block or switch weapons until it ends.
 */
class Whirlwind : public Ultimate
{
public:
	/**
	 * @param start_angle direction of the blade when the spin starts.
	 */
	Whirlwind(double start_angle);
	const char *get_name() const override { return "Whirlwind"; }
	void draw(const Hero &hero) const override;
	void draw_ground(const Hero &hero) const override;
	bool locks_weapon() const override { return true; }
	bool makes_invincible() const override { return true; }
	double move_speed_factor() const override;
	/**
	 * @brief Reach of the spin for the hero (longer with Long Blade).
	 */
	static double reach(const Hero &hero);
	static int hit_damage(const Hero &hero);
	static int hit_interval();
protected:
	void act(Hero &hero, int elapsed) override;
private:
	/**
	 * @brief Direction of the blade.
	 */
	double spin;
	int combo = 1;
};

#endif
