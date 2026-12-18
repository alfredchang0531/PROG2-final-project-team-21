#ifndef GOBLIN_H_INCLUDED
#define GOBLIN_H_INCLUDED

#include "Enemy.h"

/**
 * @brief Fast melee enemy. Runs straight at the hero and stabs with a spear.
 * @details The stab lands on the 7th frame of its attack animation (about half a second after it starts),
 * which leaves time to step back or block.
 */
class Goblin : public Enemy
{
public:
	Goblin(const Point &pos);
};

#endif
