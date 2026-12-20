#ifndef WEAPON_H_INCLUDED
#define WEAPON_H_INCLUDED

#include <algorithm>
#include <cmath>

class Hero;
class Ultimate;

/**
 * @brief Interface of the hero's weapons.
 * @details The hero holds weapons through this interface and never needs to know which one is equipped:
 * every frame it passes the mouse buttons to update(), and the weapon decides what they do
 * (Bow: shoot / aim, Sword: slash / block).
 * Each weapon also makes its own ultimate skill (Bow: Arrow Rain, Sword: Whirlwind).
 */
class Weapon
{
public:
	virtual ~Weapon() {}
	/**
	 * @brief Name shown in the HUD.
	 */
	virtual const char *get_name() const = 0;
	/**
	 * @brief Called once per frame.
	 * @param primary whether the left mouse button is held.
	 * @param secondary whether the right mouse button is held.
	 */
	virtual void update(Hero &hero, bool primary, bool secondary) = 0;
	/**
	 * @brief Drawn on top of the hero (in world coordinates).
	 */
	virtual void draw(const Hero &hero) const = 0;
	/**
	 * @brief Create this weapon's ultimate skill, starting now. The caller owns it.
	 */
	virtual Ultimate *create_ultimate(const Hero &hero) const = 0;
	/**
	 * @brief Called when the player switches away from this weapon.
	 */
	virtual void reset() { cooldown = 0; }
	/**
	 * @brief Multiplier for the hero's moving speed (aiming and blocking slow the hero down).
	 */
	virtual double move_speed_factor() const { return 1; }
	/**
	 * @brief Whether an attack is blocked.
	 * @param attacker_angle direction from the hero toward the attacker, in radians.
	 */
	virtual bool blocks(const Hero &hero, double attacker_angle) const {
		(void)hero;
		(void)attacker_angle;
		return false;
	}
	/**
	 * @brief Frames left until the weapon can attack again.
	 */
	int get_cooldown() const { return cooldown; }
protected:
	/**
	 * @brief Cooldown in frames for a base cooldown and the hero's attack speed multiplier (Hero::attack_speed).
	 */
	static int cooldown_frames(int base_frames, double attack_speed) {
		return std::max(1, static_cast<int>(std::lround(base_frames / attack_speed)));
	}
	int cooldown = 0;
};

#endif
