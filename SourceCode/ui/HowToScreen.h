#ifndef HOWTOSCREEN_H_INCLUDED
#define HOWTOSCREEN_H_INCLUDED

#include "../core/Animation.h"

/**
 * @brief The "How to Play" pages opened from the main menu: Controls & Goal, Items & Ultimate, and Enemies.
 * @details A / D, the arrow keys or clicking a tab switch pages; ESC, ENTER or BACKSPACE (or the Back button)
 * returns to the menu. The enemy page shows each monster's animated sprite next to its description.
 */
class HowToScreen
{
public:
	/**
	 * @brief Load the monster sprites. Call once, after Allegro is initialized.
	 */
	void init();
	/**
	 * @brief Show the first page.
	 */
	void open();
	/**
	 * @brief Handle one frame of input and animate the sprites.
	 * @return true when the player wants to go back to the menu.
	 */
	bool update();
	void draw() const;
	int get_page() const { return page; }
	static int page_count();
private:
	/**
	 * @brief Tab under the mouse cursor, or -1. The Back button counts as tab page_count().
	 */
	int tab_under_mouse() const;
	void draw_tabs() const;
	void draw_controls_page() const;
	void draw_items_page() const;
	void draw_enemies_page() const;
	int page = 0;
	int input_delay = 0;
	int age = 0;
	Animation goblin, mushroom, skeleton, eye, king, healer;
};

#endif
