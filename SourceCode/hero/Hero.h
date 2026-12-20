#ifndef HERO_H_INCLUDED
#define HERO_H_INCLUDED

#include "../core/Entity.h"
#include "../core/Animation.h"
#include "Weapon.h"
#include "Ultimate.h"
#include "Buff.h"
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
 * Potions give timed buffs (Haste, Invincible, Fury). Kills charge the ultimate; SPACE starts the equipped weapon's one.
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
	 * @brief Glow rings of the active buffs at the hero's feet, and the ground part of a running ultimate.
	 */
	void draw_ground() override;
	/**
	 * @brief Draw the equipped weapon and its effects (slash, shield, aim line), a running ultimate,
	 * and the golden bubble while the hero cannot be hurt (see shows_bubble()).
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
	/**
	 * @brief Turn the slash animation that is playing toward another direction (the Whirlwind spins it).
	 */
	void face_attack(double angle) { attack_angle = angle; }
	void switch_weapon();
	// ---- potions ----
	/**
	 * @brief Start a buff for its full duration (again from the start if it is already running).
	 */
	void add_buff(Buff buff);
	bool has_buff(Buff buff) const { return buff_frames_left(buff) > 0; }
	int buff_frames_left(Buff buff) const { return buff_timer[static_cast<int>(buff)]; }
	/**
	 * @brief Attack after buffs: stats.attack_damage, doubled by Fury. Every attack uses this.
	 */
	int attack_damage() const;
	/**
	 * @brief Attack speed after buffs: stats.attack_speed, doubled by Haste.
	 */
	double attack_speed() const;
	// ---- ultimate ----
	/**
	 * @brief Kills needed to charge the ultimate.
	 */
	static int ultimate_cost();
	int get_ultimate_charge() const { return ultimate_charge; }
	bool ultimate_ready() const;
	/**
	 * @brief Add charge (one per kill). Kills made while an ultimate runs do not count.
	 */
	void add_ultimate_charge(int amount);
	/**
	 * @brief Start the equipped weapon's ultimate if it is charged and none is running. Uses up the charge.
	 * @return Whether it started.
	 */
	bool use_ultimate();
	/**
	 * @brief The running ultimate, or nullptr.
	 */
	const Ultimate *get_ultimate() const { return ultimate.get(); }
	/**
	 * @brief Direction from the hero to the mouse cursor, in radians.
	 */
	double get_aim_angle() const { return aim_angle; }
	int get_HP() const { return HP; }
	bool is_dead() const { return dead; }
	bool death_animation_finished() const;
	/**
	 * @brief Whether hits are currently ignored: right after a hit, or whenever shows_bubble() is true.
	 */
	bool is_invincible() const;
	/**
	 * @brief Whether the hero is inside the golden bubble: the Invincible potion, the Whirlwind or the F1 cheat.
	 * The short safe time after a hit has no bubble (the hero blinks instead).
	 */
	bool shows_bubble() const;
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
	 * @brief Frames left of each Buff, indexed by Buff.
	 */
	int buff_timer[BuffInfo::count] = {};
	int ultimate_charge = 0;
	std::unique_ptr<Ultimate> ultimate;
	/**
	 * @brief How far the bubble has grown in, from 0 (none) to 1 (full); it shrinks back to 0 when the bubble pops.
	 */
	float bubble_level = 0;
	void draw_bubble() const;
	/**
	 * @brief animations[animation][facing direction]
	 */
	Animation animations[static_cast<int>(HeroAnim::HERO_ANIM_MAX)][static_cast<int>(Dir::DIR_MAX)];
};

#endif
