#ifndef UPGRADEPOOL_H_INCLUDED
#define UPGRADEPOOL_H_INCLUDED

#include "Upgrade.h"
#include <memory>
#include <vector>

/**
 * @brief All upgrades of one run, and how many times each has been taken.
 * @details Upgrades are referred to by their index (0 to size() - 1).
 * roll() picks the cards for the level-up screen from the upgrades that can still be taken,
 * and take() applies the chosen one. Game resets the pool when a new run starts.
 */
class UpgradePool
{
public:
	UpgradePool();
	/**
	 * @brief Forget every taken upgrade (a new run).
	 */
	void reset();
	int size() const { return static_cast<int>(upgrades.size()); }
	const Upgrade &get(int index) const { return *upgrades[index]; }
	int times_taken(int index) const { return taken[index]; }
	/**
	 * @brief Whether the upgrade has been taken as many times as it can be.
	 */
	bool is_maxed(int index) const;
	/**
	 * @brief Whether any upgrade can still be taken.
	 */
	bool any_available() const;
	/**
	 * @brief Up to count different upgrades that can still be taken, in random order.
	 * Fewer are returned only when fewer are left.
	 */
	std::vector<int> roll(int count) const;
	/**
	 * @brief Apply the upgrade to the hero and count it. Maxed upgrades are ignored.
	 */
	void take(int index, Hero &hero);
	/**
	 * @brief Indexes of the upgrades taken at least once, in the order they were first taken.
	 */
	const std::vector<int> &get_taken_order() const { return taken_order; }
private:
	std::vector<std::unique_ptr<Upgrade>> upgrades;
	/**
	 * @brief taken[i]: how many times upgrade i has been chosen.
	 */
	std::vector<int> taken;
	std::vector<int> taken_order;
};

#endif
