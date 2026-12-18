#include "UpgradePool.h"
#include "../core/GameMath.h"
#include <algorithm>

UpgradePool::UpgradePool() : upgrades(Upgrade::create_all()) {
	reset();
}

void
UpgradePool::reset() {
	taken.assign(upgrades.size(), 0);
	taken_order.clear();
}

bool
UpgradePool::is_maxed(int index) const {
	return taken[index] >= upgrades[index]->get_max_level();
}

bool
UpgradePool::any_available() const {
	for(int i = 0; i < size(); ++i)
		if(!is_maxed(i)) return true;
	return false;
}

std::vector<int>
UpgradePool::roll(int count) const {
	std::vector<int> available;
	for(int i = 0; i < size(); ++i)
		if(!is_maxed(i)) available.push_back(i);
	std::shuffle(available.begin(), available.end(), GameMath::rng());
	if(static_cast<int>(available.size()) > count) available.resize(count);
	return available;
}

void
UpgradePool::take(int index, Hero &hero) {
	if(index < 0 || index >= size() || is_maxed(index)) return;
	upgrades[index]->apply(hero);
	if(taken[index] == 0) taken_order.push_back(index);
	++taken[index];
}
