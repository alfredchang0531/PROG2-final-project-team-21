#ifndef MAINMENU_H_INCLUDED
#define MAINMENU_H_INCLUDED

#include "../core/Animation.h"
#include "../shapes/Point.h"

/**
 * @brief The title screen: the game's name, three buttons (Start Game, How to Play, Quit) and a small scene
 * of the hero facing the Skeleton King and its monsters.
 * @details W/S or the arrow keys move the selection, ENTER or SPACE confirms; the mouse selects by hovering and
 * confirms with a click. update() returns the confirmed choice and Game switches state.
 * For a short moment after opening, input is ignored, so the key that led here does not pick a button.
 */
class MainMenu
{
public:
	enum class Choice {
		NONE, START, HOW_TO, QUIT
	};
	/**
	 * @brief Load the scene's sprites. Call once, after Allegro is initialized.
	 */
	void init();
	/**
	 * @brief Show the menu again (selection back to Start Game, input ignored for a moment).
	 */
	void open();
	/**
	 * @brief Handle one frame of input and animate the scene.
	 * @return the confirmed choice, or NONE.
	 */
	Choice update();
	/**
	 * @brief Draw the whole screen (the menu has no game behind it).
	 * @param title the game's name.
	 */
	void draw(const char *title) const;
	int get_selected() const { return selected; }
private:
	/**
	 * @brief Button under the mouse cursor, or -1.
	 */
	int button_under_mouse() const;
	void draw_scene() const;
	void draw_button(int i) const;
	int selected = 0;
	int input_delay = 0;
	int age = 0;
	/**
	 * @brief Mouse position last frame: hovering only changes the selection when the mouse moves,
	 * so it does not fight with the keyboard.
	 */
	Point last_mouse;
	Animation hero_idle, king_idle, goblin_run, skeleton_walk, mushroom_idle, eye_flight;
};

#endif
