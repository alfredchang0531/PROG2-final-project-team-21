#ifndef LEVELUPSCREEN_H_INCLUDED
#define LEVELUPSCREEN_H_INCLUDED

#include "../upgrades/Upgrade.h"
#include <allegro5/allegro.h>
#include <vector>

class UpgradePool;

/**
 * @brief The "choose 1 of 3" screen shown over the frozen game when the hero levels up.
 * @details open() picks up to three upgrades that can still be taken and shows them as cards.
 * The player picks one by clicking its card or pressing 1-3; update() then returns its index in the pool.
 * For a short moment after opening, input is ignored, so a click or key meant for the game does not pick a card.
 */
class LevelUpScreen
{
public:
	/**
	 * @brief Show new cards for one level-up.
	 */
	void open(const UpgradePool &pool);
	/**
	 * @brief Handle the mouse and keys 1-3 for one frame.
	 * @return index (in the pool) of the chosen upgrade, or -1 while the player is still choosing.
	 */
	int update();
	/**
	 * @brief Draw the cards over the game, in screen coordinates.
	 * @param level the hero's new level, shown in the title.
	 */
	void draw(const UpgradePool &pool, int level) const;
	/**
	 * @brief Pool indexes of the upgrades on the cards, from left to right.
	 */
	const std::vector<int> &get_choices() const { return choices; }
	/**
	 * @brief Color of an upgrade group: gold for stats, green for the bow, blue for the sword.
	 */
	static ALLEGRO_COLOR group_color(UpgradeGroup group);
private:
	/**
	 * @brief Left edge of card i on the screen.
	 */
	double card_x(int i) const;
	/**
	 * @brief Card under the mouse cursor (0 to 2), or -1.
	 */
	int card_under_mouse() const;
	void draw_card(const UpgradePool &pool, int i) const;
	std::vector<int> choices;
	int hovered = -1;
	/**
	 * @brief Frames left before clicks and keys count.
	 */
	int input_delay = 0;
	/**
	 * @brief Frames since the screen opened (the cards slide in).
	 */
	int age = 0;
};

#endif
