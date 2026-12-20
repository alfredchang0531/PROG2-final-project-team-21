#ifndef PAUSESCREEN_H_INCLUDED
#define PAUSESCREEN_H_INCLUDED

class UpgradePool;
class Hero;

/**
 * @brief The screen shown over the frozen game while paused (ESC).
 * @details Lists the upgrades taken so far (in the order they were first taken, with how many times),
 * the hero's current numbers, and the keys: ESC resume, R restart, Q back to the main menu. Game handles the keys.
 */
class PauseScreen
{
public:
	/**
	 * @brief Draw over the game, in screen coordinates.
	 */
	void draw(const UpgradePool &pool, const Hero &hero, double play_time) const;
private:
	void draw_upgrade_list(const UpgradePool &pool, double x1, double y1, double x2, double y2) const;
	void draw_hero_numbers(const Hero &hero, double x1, double y1, double x2, double y2) const;
};

#endif
