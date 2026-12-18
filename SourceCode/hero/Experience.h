#ifndef EXPERIENCE_H_INCLUDED
#define EXPERIENCE_H_INCLUDED

/**
 * @brief The hero's level and EXP.
 * @details EXP gems add EXP. When the EXP reaches the amount the current level needs, the hero goes up a level,
 * the extra EXP carries over, and one level-up is "unspent" until the player chooses an upgrade for it
 * (Game opens the level-up screen while there are unspent level-ups).
 * Each level needs a little more EXP than the one before.
 */
class Experience
{
public:
	/**
	 * @brief Add EXP and go up as many levels as it pays for.
	 * @return number of levels gained.
	 */
	int add(int amount);
	/**
	 * @brief Use up one waiting level-up (after the player chose an upgrade for it).
	 */
	void spend_level_up();
	int get_level() const { return level; }
	/**
	 * @brief EXP collected toward the next level.
	 */
	int get_exp() const { return exp; }
	/**
	 * @brief EXP the current level needs to go up.
	 */
	int get_needed() const { return needed_for(level); }
	/**
	 * @brief Fraction of the way to the next level, from 0 to 1 (for the EXP bar).
	 */
	double get_progress() const;
	/**
	 * @brief Level-ups waiting for the player to choose an upgrade.
	 */
	int get_unspent() const { return unspent; }
	/**
	 * @brief EXP needed to go from level to level + 1.
	 */
	static int needed_for(int level);
private:
	int level = 1;
	int exp = 0;
	int unspent = 0;
};

#endif
