#ifndef SKELETON_H_INCLUDED
#define SKELETON_H_INCLUDED

#include "Enemy.h"

/**
 * @brief Slow, tough melee enemy with a shield.
 * @details The skeleton raises its shield (its SKILL) when an arrow flies at it from the front,
 * or right after it gets hit. While the shield is up it stands still, and attacks from the front
 * are blocked: arrows break and sword slashes bounce off. Attacks from behind still hurt.
 * The shield then needs a few seconds before it can be raised again.
 * Its sword swing is slow to start but reaches far.
 */
class Skeleton : public Enemy
{
public:
	Skeleton(const Point &pos);
	void update() override;
	HitResult take_damage(int damage, double angle, double knockback) override;
	bool is_shielding() const { return get_state() == State::SKILL; }
	/**
	 * @brief Whether an attack moving in direction attack_angle comes from the side the skeleton faces.
	 */
	bool from_front(double attack_angle) const;
protected:
	bool want_skill(const Hero &hero) override;
	void on_skill_start() override;
	bool update_skill(Hero &hero) override;
	Animation &skill_animation() override { return anim_shield; }
private:
	/**
	 * @brief Whether one of the hero's arrows is about to hit the skeleton from the front.
	 */
	bool arrow_incoming() const;
	Animation anim_shield;
	/**
	 * @brief Frames left with the shield up.
	 */
	int shield_timer = 0;
	/**
	 * @brief Frames until the shield can be raised again.
	 */
	int shield_cooldown = 0;
	/**
	 * @brief Set when the skeleton gets hit while the shield is ready: it raises the shield as soon as it can
	 * (after the hurt animation).
	 */
	bool wants_guard = false;
};

#endif
