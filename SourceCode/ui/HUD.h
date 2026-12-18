#ifndef HUD_H_INCLUDED
#define HUD_H_INCLUDED

/**
 * @brief The information drawn over the game while playing (in screen coordinates):
 * hearts, equipped weapon, survival time, the cheat indicator and the control hints.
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
private:
	void draw_hearts() const;
	void draw_debug_info() const;
};

#endif
