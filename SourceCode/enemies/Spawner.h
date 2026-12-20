#ifndef SPAWNER_H_INCLUDED
#define SPAWNER_H_INCLUDED

#include "Enemy.h"
#include "../shapes/Point.h"

/**
 * @brief Where the boss fight is.
 */
enum class BossStage {
	WAITING, // before 4:57: normal enemies only
	WARNING, // 4:57 - 5:00: a summoning circle opens where the boss will appear
	FIGHT,   // from 5:00 until the boss dies; no more normal enemies
	DEFEATED // the boss is dead: the game is won
};

/**
 * @brief Decides when, where and which enemies appear, and brings in the boss.
 * @details Enemies appear just outside the visible area (but inside the world), so they walk in from off-screen.
 * The game gets harder with the time survived (DataCenter::play_time):
 * new enemy types join (goblin from the start, mushroom at 0:30, skeleton at 1:00, flying eye at 1:30),
 * enemies appear more often and more of them may be alive at once, and every new enemy has more HP.
 * At 4:57 a summoning circle opens beside the hero, and at 5:00 the Skeleton King comes out of it. Normal enemies stop appearing then.
 * When the boss dies, every other enemy falls with it and enemy shots vanish.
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
	 * @details Also used by the boss to summon its army and healers.
	 */
	static Enemy *spawn(EnemyType type, const Point &pos);
	BossStage get_boss_stage() const { return stage; }
	bool boss_defeated() const { return stage == BossStage::DEFEATED; }
	/**
	 * @brief Seconds left before the boss appears (only meaningful during WARNING).
	 */
	double warning_seconds_left() const;
	/**
	 * @brief Cheat (F2): jump the clock to 4:50, 10 s before the boss. Does nothing once the boss is coming.
	 */
	void skip_to_boss();
	/**
	 * @brief When the boss appears (seconds).
	 */
	static double boss_time();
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
	 * @brief Where the boss will come out: beside the hero (the HUD covers the top of the screen),
	 * on the side toward the middle of the world so the fight has room.
	 */
	Point pick_boss_point() const;
	void start_warning();
	void summon_boss();
	/**
	 * @brief The boss died: the other enemies fall and enemy shots vanish.
	 */
	void end_boss_fight();
	/**
	 * @brief Frames until the next enemy appears.
	 */
	int timer;
	BossStage stage = BossStage::WAITING;
	/**
	 * @brief Frames left of the warning.
	 */
	int warning_timer = 0;
	/**
	 * @brief Center of the summoning circle.
	 */
	Point boss_point;
};

#endif
