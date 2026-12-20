#ifndef HERO_H_INCLUDED
#define HERO_H_INCLUDED

#include "../core/Entity.h"
#include "../core/Animation.h"
#include "Weapon.h"
#include "Experience.h"
#include <memory>

/**
 * @brief Animations of the hero. Each one has a sprite strip for every direction.
 */
enum class HeroAnim {
	IDLE, WALK, ATTACK1, ATTACK2, HURT, DEATH, HERO_ANIM_MAX
};

/**
 * @brief Numbers that describe the hero. Upgrades change these values.
 */
struct HeroStats {
	/**
	 * @brief Moving speed in pixels per second.
	 */
	double move_speed;
	/**
	 * @brief Number of hearts.
	 */
	int max_HP;
	/**
	 * @brief Damage of one arrow. The sword deals more.
	 */
	int attack_damage;
	/**
	 * @brief Attack speed multiplier: 2 means twice as many attacks per second.
	 */
	double attack_speed;
	/**
	 * @brief Reach of the sword in pixels.
	 */
	double melee_range;
	/**
	 * @brief Arrows shot toward the mouse per shot.
	 */
	int front_arrows;
	/**
	 * @brief Arrows shot backward per shot.
	 */
	int back_arrows;
	/**
	 * @brief Number of extra enemies an arrow passes through.
	 */
	int arrow_pierce;
	/**
	 * @brief Upgrade: aimed arrows deal double damage.
	 */
	bool aim_double_damage;
	/**
	 * @brief Upgrade: enemy shots blocked by the sword fly back as the hero's own.
	 */
	bool block_reflect;
	/**
	 * @brief Upgrade: every slash also sends a wave forward.
	 */
	bool sword_wave;
};

/**
 * @brief The player character.
 * @details Moves with WASD (diagonal movement is not faster) and aims at the mouse cursor.
 * Holds a bow and a sword (F switches) and lets the equipped weapon handle the mouse buttons.
 * After taking a hit the hero blinks and is invincible for a moment.
 */
class Hero : public Entity
{
public:
	/**
	 * @param pos starting position in world coordinates.
	 */
	Hero(const Point &pos);
	void update() override;
	void draw() override;
	/**
	 * @brief Draw the equipped weapon and its effects (slash, shield, aim line).
	 * @details Separate from draw() so OperationCenter can draw it after all characters, on top of them.
	 */
	void draw_weapon() const;
	double get_sort_y() const override;
	/**
	 * @brief Called when an enemy attack or projectile reaches the hero.
	 * @param damage hearts to lose.
	 * @param attacker where the attack comes from (decides whether the block covers it).
	 * @param blockable false for attacks the sword cannot block (the boss's meteors).
	 */
	HitResult take_hit(int damage, const Point &attacker, bool blockable = true);
	/**
	 * @brief Restore hearts, up to the maximum.
	 */
	void heal(int amount);
	/**
	 * @brief Called by the sword when a slash starts.
	 * @param which 1 or 2: which of the two slash animations to play.
	 * @param angle slash direction; the hero faces it until the slash ends.
	 */
	void play_attack_animation(int which, double angle);
	void switch_weapon();
	/**
	 * @brief Direction from the hero to the mouse cursor, in radians.
	 */
	double get_aim_angle() const { return aim_angle; }
	int get_HP() const { return HP; }
	bool is_dead() const { return dead; }
	bool death_animation_finished() const;
	/**
	 * @brief Whether hits are currently ignored (right after a hit, or with the F1 cheat).
	 */
	bool is_invincible() const;
	/**
	 * @brief Frames left of the flash shown after a successful block.
	 */
	int get_block_flash() const { return block_flash; }
	Weapon &get_weapon() { return *weapons[weapon_index]; }
	const Weapon &get_weapon() const { return *weapons[weapon_index]; }
public:
	HeroStats stats;
	/**
	 * @brief Level and EXP. EXP gems add to it.
	 */
	Experience experience;
private:
	Animation &animation(HeroAnim a, Dir d);
	const Animation &animation(HeroAnim a, Dir d) const;
	/**
	 * @brief Move by WASD. Returns whether the hero moved.
	 */
	bool update_movement();
	/**
	 * @brief Choose and advance the animation for this frame.
	 */
	void update_animation(bool moving);
	int HP;
	bool dead = false;
	double aim_angle;
	int invincible_timer = 0;
	int hurt_timer = 0;
	/**
	 * @brief Frames left in the current slash animation.
	 */
	int attack_timer = 0;
	double attack_angle = 0;
	HeroAnim attack_anim = HeroAnim::ATTACK1;
	int block_flash = 0;
	/**
	 * @brief Animation being played.
	 */
	HeroAnim anim = HeroAnim::IDLE;
	/**
	 * @brief weapons[0] is the bow, weapons[1] the sword.
	 */
	std::unique_ptr<Weapon> weapons[2];
	int weapon_index = 0;
	/**
	 * @brief animations[animation][facing direction]
	 */
	Animation animations[static_cast<int>(HeroAnim::HERO_ANIM_MAX)][static_cast<int>(Dir::DIR_MAX)];
};

#endif
