#ifndef UPGRADE_H_INCLUDED
#define UPGRADE_H_INCLUDED

#include <memory>
#include <vector>

class Hero;

/**
 * @brief Which part of the hero an upgrade improves. Decides the color of its card.
 */
enum class UpgradeGroup {
	STAT, BOW, SWORD
};

/**
 * @brief One kind of upgrade the player can choose when leveling up.
 * @details Every upgrade has a name, a short description, a group, and how many times it can be taken.
 * Child classes only implement apply(), which makes the hero stronger, usually by changing HeroStats.
 * The weapons read HeroStats every time they attack, so an upgrade works from the next attack on.
 * create_all() makes one object of each of the 11 upgrades.
 */
class Upgrade
{
public:
	/**
	 * @param max_level how many times the upgrade can be taken (1 for upgrades that unlock something).
	 */
	Upgrade(const char *name, const char *description, UpgradeGroup group, int max_level);
	virtual ~Upgrade() {}
	/**
	 * @brief Make the hero stronger. Called each time the player chooses this upgrade.
	 */
	virtual void apply(Hero &hero) const = 0;
	const char *get_name() const { return name; }
	const char *get_description() const { return description; }
	UpgradeGroup get_group() const { return group; }
	int get_max_level() const { return max_level; }
	/**
	 * @brief "STAT", "BOW" or "SWORD".
	 */
	static const char *group_name(UpgradeGroup group);
	/**
	 * @brief One of each upgrade: 4 stat upgrades, then 4 bow upgrades, then 3 sword upgrades.
	 */
	static std::vector<std::unique_ptr<Upgrade>> create_all();
private:
	const char *name;
	const char *description;
	UpgradeGroup group;
	int max_level;
};

#endif
