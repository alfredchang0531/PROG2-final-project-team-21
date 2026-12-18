#ifndef MUSHROOM_H_INCLUDED
#define MUSHROOM_H_INCLUDED

#include "Enemy.h"

/**
 * @brief Ranged enemy that keeps its distance and bursts out a spore ball aimed at the hero.
 * @details It walks closer when the hero is far, backs away when the hero comes near,
 * and only shoots while it is on screen. Spores are slow: they can be dodged or blocked with the sword.
 */
class Mushroom : public Enemy
{
public:
	Mushroom(const Point &pos);
protected:
	void chase(const Hero &hero) override;
	bool should_attack(const Hero &hero) const override;
	void on_attack_frame(Hero &hero) override;
};

#endif
