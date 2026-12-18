#ifndef SPAWNER_H_INCLUDED
#define SPAWNER_H_INCLUDED

#include "Enemy.h"
#include "../shapes/Point.h"

/**
 * @brief Decides when and where enemies appear.
 * @details Enemies appear just outside the visible area (but inside the world), so they walk in from off-screen.
 * For now only goblins appear at a steady rate; phase 3 adds the other enemy types and rising difficulty over time.
 */
class Spawner
{
public:
	Spawner();
	/**
	 * @brief Called once per frame.
	 */
	void update();
	/**
	 * @brief Create an enemy of the given type just outside the screen and add it to the game.
	 */
	Enemy *spawn(EnemyType type);
private:
	Point pick_spawn_point() const;
	/**
	 * @brief Frames until the next enemy appears.
	 */
	int timer;
};

#endif
