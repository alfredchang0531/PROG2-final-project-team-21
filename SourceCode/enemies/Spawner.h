#ifndef SPAWNER_H_INCLUDED
#define SPAWNER_H_INCLUDED

#include "Enemy.h"
#include "../shapes/Point.h"

/**
 * @brief Decides when, where and which enemies appear.
 * @details Enemies appear just outside the visible area (but inside the world), so they walk in from off-screen.
 * The game gets harder with the time survived (DataCenter::play_time):
 * new enemy types join (goblin from the start, mushroom at 0:30, skeleton at 1:00, flying eye at 1:30),
 * enemies appear more often and more of them may be alive at once, and every new enemy has more HP.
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
	/**
	 * @brief Create an enemy of the given type at pos and add it to the game. HP is scaled for the current time.
	 */
	Enemy *spawn(EnemyType type, const Point &pos);
public:
	// The difficulty at time t (seconds survived).
	/**
	 * @brief Seconds between two new enemies.
	 */
	static double spawn_interval(double t);
	/**
	 * @brief No new enemy appears while this many are alive.
	 */
	static int max_alive(double t);
	/**
	 * @brief New enemies have their HP multiplied by this.
	 */
	static double HP_multiplier(double t);
	/**
	 * @brief Whether this type of enemy appears at time t.
	 */
	static bool unlocked(EnemyType type, double t);
	/**
	 * @brief A random type among the unlocked ones (some types are more common than others).
	 */
	static EnemyType choose_type(double t);
private:
	Point pick_spawn_point() const;
	/**
	 * @brief Frames until the next enemy appears.
	 */
	int timer;
};

#endif
