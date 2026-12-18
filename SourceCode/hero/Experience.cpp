#include "Experience.h"

// fixed settings
namespace ExperienceSetting {
	/**
	 * @brief Level 1 needs first_level EXP, and every level after it needs per_level more:
	 * 5, 8, 11, 14, ... so about 14 levels take 300 EXP (around the 5:00 mark).
	 */
	constexpr int first_level = 5;
	constexpr int per_level = 3;
}

int
Experience::needed_for(int level) {
	return ExperienceSetting::first_level + ExperienceSetting::per_level * (level - 1);
}

int
Experience::add(int amount) {
	exp += amount;
	int gained = 0;
	while(exp >= needed_for(level)) {
		exp -= needed_for(level);
		++level;
		++gained;
	}
	unspent += gained;
	return gained;
}

void
Experience::spend_level_up() {
	if(unspent > 0) --unspent;
}

double
Experience::get_progress() const {
	return static_cast<double>(exp) / needed_for(level);
}
