#ifndef SKELETONKING_H_INCLUDED
#define SKELETONKING_H_INCLUDED

#include "Enemy.h"

/**
 * @brief The boss. It appears at 5:00, and beating it wins the game.
 * @details A giant crowned skeleton with three attacks:
 * - Slash (ATTACK): when the hero is close, a red fan on the ground shows where the blade will land, then it strikes.
 *   The sword's block stops it.
 * - Barrage (SKILL): waves of dark orbs, aimed fans and full rings. They can be blocked, and reflected with Mirror Guard.
 * - Meteors (SKILL): red circles appear around the hero and burning rocks land on them a second later. They cannot be blocked.
 * At half HP it roars (taking no damage meanwhile), calls a ring of goblins and skeletons around the hero,
 * and a few seconds later sends healers that walk to it and restore its HP. From then on it is enraged:
 * it casts more often and its barrages and meteor showers are bigger.
 * Knockback does not move it and nothing interrupts it. It reuses the skeleton's sprites, three times larger and tinted purple.
 */
class SkeletonKing : public Enemy
{
public:
	SkeletonKing(const Point &pos);
	void update() override;
	/**
	 * @brief The aura under the feet and the slash warning fan.
	 */
	void draw_ground() override;
	HitResult take_damage(int damage, double angle, double knockback) override;
	/**
	 * @brief Restore HP, up to the maximum (healers call this).
	 */
	void heal(int amount);
	/**
	 * @brief Whether it is below half HP for the first time already (it stays enraged after being healed).
	 */
	bool is_enraged() const { return summoned; }
	/**
	 * @brief Whether it is roaring to summon its army (it takes no damage meanwhile).
	 */
	bool is_summoning() const;
	/**
	 * @brief A line for the HUD to show in the middle of the screen, or nullptr.
	 */
	const char *get_announcement() const;
	/**
	 * @brief Number of healers in the heal wave.
	 */
	static int healer_count();
	/**
	 * @brief Draw the king standing, with its color and crown, outside the game (main menu, how-to page).
	 * @param idle the skeleton's idle animation, kept and advanced by the caller.
	 * @param pos where the king stands, as if it were in the world.
	 * @param scale sprite size (the boss in the game uses 3).
	 */
	static void draw_portrait(const Animation &idle, const Point &pos, double scale, bool face_left);
protected:
	bool should_attack(const Hero &hero) const override;
	void on_attack_start(const Hero &hero) override;
	void on_attack_frame(Hero &hero) override;
	bool want_skill(const Hero &hero) override;
	void on_skill_start() override;
	bool update_skill(Hero &hero) override;
	Animation &skill_animation() override;
	/**
	 * @brief The crown, and a glow in its hands while casting.
	 */
	void draw_effects() const override;
	/**
	 * @brief The boss drops nothing: beating it ends the game.
	 */
	void drop_loot() override {}
private:
	enum class Skill {
		BARRAGE, METEORS, SUMMON
	};
	/**
	 * @brief Whether the hero is inside the slash fan.
	 */
	bool in_slash_area(const Hero &hero) const;
	/**
	 * @brief Where the orbs come out (the chest).
	 */
	Point orb_origin() const;
	/**
	 * @brief Bottom middle of the crown: on top of the skull in the frame being shown.
	 */
	Point crown_position() const;
	void fire_fan(double center_angle, int count);
	void fire_ring(int count, double offset);
	void drop_meteors(const Hero &hero);
	void summon_attack_wave(const Hero &hero);
	void summon_heal_wave();
	void announce(const char *text);
	/**
	 * @brief Shown while casting the barrage or the meteors, and while roaring to summon.
	 */
	Animation anim_cast, anim_roar;
	/**
	 * @brief The skill being cast, and the one to cast next (barrage and meteors take turns).
	 */
	Skill skill = Skill::BARRAGE;
	Skill next_skill = Skill::BARRAGE;
	/**
	 * @brief Frames since the current skill started.
	 */
	int skill_timer = 0;
	/**
	 * @brief Frames until the next skill may start.
	 */
	int skill_cooldown;
	/**
	 * @brief Whether the half-HP summon has happened.
	 */
	bool summoned = false;
	/**
	 * @brief Frames until the healers come (0: none on the way).
	 */
	int heal_wave_timer = 0;
	/**
	 * @brief Direction of the slash being prepared, and frames since it started.
	 */
	double slash_angle = 0;
	int slash_timer = 0;
	/**
	 * @brief Frames left of the flash drawn where the slash landed.
	 */
	int slash_flash = 0;
	const char *announcement = nullptr;
	int announce_timer = 0;
};

#endif
