#ifndef ENEMY_H_INCLUDED
#define ENEMY_H_INCLUDED

#include "../core/Entity.h"
#include "../core/Animation.h"

class Hero;

/**
 * @brief Kinds of enemies. The first four appear on their own, in this order.
 * The healer is only summoned by the boss, and the Skeleton King is the boss.
 */
enum class EnemyType {
	GOBLIN, MUSHROOM, SKELETON, FLYING_EYE, HEALER, SKELETON_KING, ENEMYTYPE_MAX
};

/**
 * @brief Base class of all enemies.
 * @details Every enemy runs the same state machine:
 * CHASE (move toward the hero) -> ATTACK (play the attack animation; the attack happens on one frame) -> CHASE ...
 * CHASE may also start a SKILL, an action of its own kind (the skeleton raises its shield).
 * A strong hit (the sword) interrupts everything with HURT; reaching 0 HP switches to DYING,
 * which drops an EXP gem (sometimes also a heart or a potion), charges the hero's ultimate, plays the death animation, fades out, and then the enemy is removed.
 * Child classes set the numbers and animations in their constructor and override the hooks
 * (chase, should_attack, on_attack_start, on_attack_frame, want_skill, ...) to behave differently.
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
	 * @brief Called when an attack of the hero reaches this enemy.
	 * @param angle direction of the attack (from the attacker toward this enemy).
	 * @param knockback push speed in pixels per second. Strong pushes interrupt the enemy.
	 * @return HIT if HP was lost, BLOCKED if a shield stopped it, IGNORED if the enemy is already dying.
	 */
	virtual HitResult take_damage(int damage, double angle, double knockback);
	/**
	 * @brief Multiply the maximum HP (enemies get tougher over time). Also refills HP.
	 */
	void scale_HP(double factor);
	/**
	 * @brief Die at once, without dropping anything and without counting as a kill (used when the boss falls).
	 */
	void kill();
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
	int get_exp_value() const { return exp_value; }
	EnemyType get_type() const { return type; }
	bool is_facing_left() const { return face_left; }
protected:
	enum class State {
		CHASE, ATTACK, SKILL, HURT, DYING
	};
	Enemy(EnemyType type, const Point &pos, double radius);
	State get_state() const { return state; }
	// ---- hooks for child classes ----
	/**
	 * @brief Movement while chasing. Default: walk straight at the hero and stop just inside attack range.
	 */
	virtual void chase(const Hero &hero);
	/**
	 * @brief Whether to start an attack now (checked only when the attack cooldown is over).
	 * Default: the hero is within attack_range.
	 */
	virtual bool should_attack(const Hero &hero) const;
	/**
	 * @brief Called once when an attack starts, e.g. to lock the aim.
	 */
	virtual void on_attack_start(const Hero &hero) { (void)hero; }
	/**
	 * @brief Called once, on the hit frame of the attack animation. Default: melee hit if the hero is in reach.
	 */
	virtual void on_attack_frame(Hero &hero);
	/**
	 * @brief Checked every frame while chasing: return true to start the skill. Default: never.
	 */
	virtual bool want_skill(const Hero &hero) { (void)hero; return false; }
	/**
	 * @brief Called once when the skill starts.
	 */
	virtual void on_skill_start() {}
	/**
	 * @brief Called every frame of the skill. Return false when the skill is over.
	 */
	virtual bool update_skill(Hero &hero) { (void)hero; return false; }
	/**
	 * @brief Animation shown during the skill.
	 */
	virtual Animation &skill_animation() { return anim_idle; }
	/**
	 * @brief Extra drawing on top of the sprite (aim lines, ...).
	 */
	virtual void draw_effects() const {}
	/**
	 * @brief Extra vertical offset of the sprite, e.g. a flying enemy bobbing up and down.
	 */
	virtual double sprite_bob() const { return 0; }
	/**
	 * @brief The animation being shown for the current state.
	 */
	Animation &current_animation();
	const Animation &current_animation() const;
	/**
	 * @brief Called once when the enemy dies from damage. Default: drop an EXP gem, and sometimes a heart next to it.
	 */
	virtual void drop_loot();
	// ---- helpers for child classes ----
	/**
	 * @brief Move by step pixels in direction angle (and play the moving animation this frame).
	 */
	void walk(double angle, double step);
	void face_toward(const Point &target);
	/**
	 * @brief Start sliding in direction angle at speed pixels per second. The slide slows down by itself.
	 */
	void push(double angle, double speed);
	/**
	 * @brief Whether the enemy is inside the visible area, at least margin pixels from its edges.
	 */
	bool on_screen(double margin) const;
	/**
	 * @brief Whether the hero is close enough and on the side the enemy is facing.
	 */
	bool hero_in_reach(const Hero &hero) const;
	/**
	 * @brief Disappear at once: no death animation, no loot, no kill (a healer that reached the boss).
	 */
	void vanish();
	/**
	 * @brief Whether the current attack has already reached its hit frame.
	 */
	bool attack_hit_done() const { return attack_done; }
	/**
	 * @brief Whether the cooldown after the last attack is over.
	 */
	bool attack_ready() const { return cooldown_timer == 0; }
	/**
	 * @brief Frames since the enemy was created.
	 */
	int age = 0;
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
	 * @brief A melee attack hits if the hero is this close on the hit frame.
	 */
	double attack_reach = 0;
	/**
	 * @brief Frame of anim_attack on which the attack happens.
	 */
	int hit_frame = 0;
	/**
	 * @brief Frames to wait after an attack before the next one.
	 */
	int attack_cooldown = 0;
	double draw_scale = 1;
	/**
	 * @brief Where the body center is in the frame, relative to the frame center, in sprite pixels
	 * (x for the sprite facing right). The hit box is centered on the body.
	 */
	double sprite_offset_x = 0, sprite_offset_y = 0;
	/**
	 * @brief How far the feet (or the shadow, for flying enemies) are below the body center, in sprite pixels.
	 */
	double foot_offset = 0;
	/**
	 * @brief How far the top of the body is above the body center, in sprite pixels. The HP bar goes above it.
	 */
	double body_top = 0;
	/**
	 * @brief Value of the EXP gem dropped on death.
	 */
	int exp_value = 1;
	/**
	 * @brief Color the sprite is multiplied with. 1, 1, 1 keeps the original colors.
	 */
	float tint_r = 1, tint_g = 1, tint_b = 1;
	/**
	 * @brief Whether to draw the small HP bar over the head once damaged (the boss has a big one in the HUD instead).
	 */
	bool show_HP_bar = true;
	/**
	 * @brief anim_idle is shown while standing still during CHASE.
	 */
	Animation anim_idle, anim_move, anim_attack, anim_hurt, anim_death;
private:
	/**
	 * @brief Slide by the knockback velocity, which slows down every frame.
	 */
	void apply_knockback();
	EnemyType type;
	State state = State::CHASE;
	bool face_left = false;
	/**
	 * @brief Whether the enemy moved during this frame's CHASE.
	 */
	bool walking = false;
	/**
	 * @brief Whether the current attack has already reached its hit frame.
	 */
	bool attack_done = false;
	/**
	 * @brief Set by vanish(): the enemy is removed without a death animation.
	 */
	bool gone = false;
	int cooldown_timer = 0;
	int flash_timer = 0;
	int fade_timer = 0;
	double knock_vx = 0, knock_vy = 0;
};

#endif
