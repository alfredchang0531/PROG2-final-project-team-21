#include "Upgrade.h"
#include "../hero/Hero.h"

// fixed settings
namespace UpgradeSetting {
	/**
	 * @brief +10% of the starting move speed (240).
	 */
	constexpr double move_speed_step = 24;
	/**
	 * @brief +30% of the starting attack (10). The sword deals twice the attack, so slashes gain 6.
	 */
	constexpr int attack_step = 3;
	constexpr double attack_speed_step = 0.15;
	constexpr double melee_range_step = 15;
}

Upgrade::Upgrade(const char *name, const char *description, UpgradeGroup group, int max_level) :
	name(name), description(description), group(group), max_level(max_level) {}

const char*
Upgrade::group_name(UpgradeGroup group) {
	switch(group) {
		case UpgradeGroup::STAT: return "STAT";
		case UpgradeGroup::BOW: return "BOW";
		case UpgradeGroup::SWORD: return "SWORD";
	}
	return "";
}

// The 11 upgrades. Each one only knows what it changes; Upgrade holds the rest.
namespace {

// ---- stats ----
class MoveSpeedUp : public Upgrade {
public:
	MoveSpeedUp() : Upgrade("Swift Feet", "Move speed +10%.", UpgradeGroup::STAT, 5) {}
	void apply(Hero &hero) const override { hero.stats.move_speed += UpgradeSetting::move_speed_step; }
};

class AttackUp : public Upgrade {
public:
	AttackUp() : Upgrade("Strength", "Attack +3 for arrows and slashes.", UpgradeGroup::STAT, 5) {}
	void apply(Hero &hero) const override { hero.stats.attack_damage += UpgradeSetting::attack_step; }
};

class MaxHPUp : public Upgrade {
public:
	MaxHPUp() : Upgrade("Extra Heart", "One more heart, and heal 1.", UpgradeGroup::STAT, 5) {}
	void apply(Hero &hero) const override {
		hero.stats.max_HP += 1;
		hero.heal(1);
	}
};

class AttackSpeedUp : public Upgrade {
public:
	AttackSpeedUp() : Upgrade("Quick Hands", "Attack speed +15%: shoot and slash more often.", UpgradeGroup::STAT, 5) {}
	void apply(Hero &hero) const override { hero.stats.attack_speed += UpgradeSetting::attack_speed_step; }
};

// ---- bow ----
class FrontArrowUp : public Upgrade {
public:
	FrontArrowUp() : Upgrade("Multishot", "+1 arrow toward the mouse.", UpgradeGroup::BOW, 4) {}
	void apply(Hero &hero) const override { hero.stats.front_arrows += 1; }
};

class BackArrowUp : public Upgrade {
public:
	BackArrowUp() : Upgrade("Back Shot", "+1 arrow shot behind you.", UpgradeGroup::BOW, 3) {}
	void apply(Hero &hero) const override { hero.stats.back_arrows += 1; }
};

class PierceUp : public Upgrade {
public:
	PierceUp() : Upgrade("Piercing Arrows", "Arrows pass through 1 more enemy.", UpgradeGroup::BOW, 4) {}
	void apply(Hero &hero) const override { hero.stats.arrow_pierce += 1; }
};

class AimDamageUp : public Upgrade {
public:
	AimDamageUp() : Upgrade("Steady Aim", "Aimed arrows (hold right mouse) deal double damage.", UpgradeGroup::BOW, 1) {}
	void apply(Hero &hero) const override { hero.stats.aim_double_damage = true; }
};

// ---- sword ----
class MeleeRangeUp : public Upgrade {
public:
	MeleeRangeUp() : Upgrade("Long Blade", "Sword reach +15.", UpgradeGroup::SWORD, 5) {}
	void apply(Hero &hero) const override { hero.stats.melee_range += UpgradeSetting::melee_range_step; }
};

class ReflectUp : public Upgrade {
public:
	ReflectUp() : Upgrade("Mirror Guard", "Enemy shots you block with the sword fly back at your foes.", UpgradeGroup::SWORD, 1) {}
	void apply(Hero &hero) const override { hero.stats.block_reflect = true; }
};

class SwordWaveUp : public Upgrade {
public:
	SwordWaveUp() : Upgrade("Sword Wave", "Every slash also sends a wave forward through enemies.", UpgradeGroup::SWORD, 1) {}
	void apply(Hero &hero) const override { hero.stats.sword_wave = true; }
};

} // namespace

std::vector<std::unique_ptr<Upgrade>>
Upgrade::create_all() {
	std::vector<std::unique_ptr<Upgrade>> all;
	all.emplace_back(new MoveSpeedUp());
	all.emplace_back(new AttackUp());
	all.emplace_back(new MaxHPUp());
	all.emplace_back(new AttackSpeedUp());
	all.emplace_back(new FrontArrowUp());
	all.emplace_back(new BackArrowUp());
	all.emplace_back(new PierceUp());
	all.emplace_back(new AimDamageUp());
	all.emplace_back(new MeleeRangeUp());
	all.emplace_back(new ReflectUp());
	all.emplace_back(new SwordWaveUp());
	return all;
}
