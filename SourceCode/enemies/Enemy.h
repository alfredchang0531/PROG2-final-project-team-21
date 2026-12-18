#ifndef ENEMY_H_INCLUDED
#define ENEMY_H_INCLUDED

#include "../core/Entity.h"
#include "../core/Animation.h"

class Hero;

/**
 * @brief Kinds of enemies. Skeleton, Mushroom and Flying Eye are added in phase 3.
 */
enum class EnemyType {
	GOBLIN, ENEMYTYPE_MAX
};

/**
 * @brief Base class of all enemies.
 * @details Every enemy runs the same state machine:
 * CHASE (walk toward the hero) -> ATTACK (play the attack animation; damage on one frame) -> CHASE ...
 * A strong hit (the sword) interrupts it with HURT; reaching 0 HP switches to DYING,
 * which plays the death animation, fades out, and then the enemy is removed.
 * Child classes set the numbers and animations in their constructor and may override
 * chase(), should_attack() and on_attack_frame() to behave differently (e.g. ranged enemies).
 * The sprites face right; facing left flips them.
 */
class Enemy : public Entity
{
public:
	/**
	 * @brief Create an enemy of the given type at pos.
	 */
	static Enemy *create(EnemyType type, const Point &pos);
	virtual ~Enemy() {}
	void update() override;
	void draw() override;
	double get_sort_y() const override;
	/**
	 * @brief Lose HP and get pushed away.
	 * @param angle direction of the push (from the attacker toward this enemy).
	 * @param knockback push speed in pixels per second. Strong pushes interrupt the enemy.
	 */
	virtual void take_damage(int damage, double angle, double knockback);
	/**
	 * @brief Whether the enemy is playing its death animation. Dying enemies cannot be hit or attack.
	 */
	bool is_dying() const { return state == State::DYING; }
	/**
	 * @brief Whether the death animation and fade-out are finished, so the enemy can be removed.
	 */
	bool is_dead() const;
	int get_HP() const { return HP; }
	int get_max_HP() const { return max_HP; }
	EnemyType get_type() const { return type; }
protected:
	enum class State {
		CHASE, ATTACK, HURT, DYING
	};
	Enemy(EnemyType type, const Point &pos, double radius);
	/**
	 * @brief Movement while chasing. Default: walk straight at the hero and stop just before reaching it.
	 */
	virtual void chase(const Hero &hero);
	/**
	 * @brief Whether to start an attack now. Default: the hero is within attack_range.
	 */
	virtual bool should_attack(const Hero &hero) const;
	/**
	 * @brief Called once, on the hit frame of the attack animation. Default: melee hit if the hero is in reach.
	 */
	virtual void on_attack_frame(Hero &hero);
	/**
	 * @brief Whether the hero is close enough and on the side the enemy is facing.
	 */
	bool hero_in_reach(const Hero &hero) const;
protected:
	// Numbers and animations, set by the child class constructor.
	int HP = 1, max_HP = 1;
	/**
	 * @brief Moving speed in pixels per second.
	 */
	double speed = 0;
	/**
	 * @brief Hearts the hero loses when hit.
	 */
	int damage = 1;
	/**
	 * @brief An attack starts when the hero is this close (center to center).
	 */
	double attack_range = 0;
	/**
	 * @brief The attack hits if the hero is this close on the hit frame.
	 */
	double attack_reach = 0;
	/**
	 * @brief Frame of anim_attack that deals the damage.
	 */
	int hit_frame = 0;
	/**
	 * @brief Frames to wait after an attack before the next one.
	 */
	int attack_cooldown = 0;
	double draw_scale = 1;
	/**
	 * @brief How far the body center is below the frame center, in sprite pixels.
	 */
	double sprite_offset_y = 0;
	/**
	 * @brief How far the feet are below the body center, in sprite pixels.
	 */
	double foot_offset = 0;
	Animation anim_idle, anim_move, anim_attack, anim_hurt, anim_death;
private:
	Animation &current_animation();
	/**
	 * @brief Slide by the knockback velocity, which slows down every frame.
	 */
	void apply_knockback();
	EnemyType type;
	State state = State::CHASE;
	bool face_left = false;
	/**
	 * @brief Whether the current attack has already reached its hit frame.
	 */
	bool attack_done = false;
	int cooldown_timer = 0;
	int flash_timer = 0;
	int fade_timer = 0;
	double knock_vx = 0, knock_vy = 0;
};

#endif
