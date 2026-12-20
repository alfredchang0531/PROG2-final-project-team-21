#ifndef RESULTSCREEN_H_INCLUDED
#define RESULTSCREEN_H_INCLUDED

/**
 * @brief The screen shown at the end of a run: VICTORY after beating the boss, GAME OVER when the hero dies.
 * @details Shows the time, the level reached and the number of kills, and the keys: R restart, Q back to the main menu. Game handles the keys.
 */
class ResultScreen
{
public:
	/**
	 * @brief Draw over the game, in screen coordinates.
	 * @param victory true after beating the boss, false after dying.
	 */
	void draw(bool victory, double play_time, int level, int kills) const;
};

#endif
