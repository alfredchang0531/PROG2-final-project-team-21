#ifndef HUD_H_INCLUDED
#define HUD_H_INCLUDED

#include <allegro5/allegro_font.h>

/**
 * @brief The information drawn over the game while playing (in screen coordinates):
 * the EXP bar with the level, hearts, equipped weapon, the ultimate's charge, active potions, survival time,
 * the cheat indicator and the control hints.
 * During the boss fight it adds the boss's HP bar, the warning before it appears and its announcements.
 */
class HUD
{
public:
	/**
	 * @brief Draw the HUD of the running level. Expects the camera transform to be reset.
	 */
	void draw() const;
	/**
	 * @brief Format seconds as "mm:ss".
	 * @param buf output, at least 8 characters.
	 */
	static void format_time(double seconds, char *buf, int size);
	/**
	 * @brief Text with a 2-pixel black shadow, readable on the bright grass. Also used by the other screens.
	 */
	static void draw_shadow_text(ALLEGRO_FONT *font, ALLEGRO_COLOR color, double x, double y, int align, const char *text);
private:
	void draw_exp_bar() const;
	void draw_hearts() const;
	/**
	 * @brief The ultimate's charge bar (or the running skill's time left) at the left. Returns the y just below it.
	 */
	double draw_ultimate(double y) const;
	/**
	 * @brief One potion bottle and the seconds left for each active buff, in a row.
	 */
	void draw_buffs(double y) const;
	/**
	 * @brief The boss's name and HP bar, under the clock. Returns the y just below it.
	 */
	double draw_boss_bar(double y) const;
	/**
	 * @brief The warning before the boss appears, or the boss's current announcement, in the upper middle of the screen.
	 */
	void draw_boss_message() const;
	void draw_debug_info() const;
};

#endif
