#ifndef HERO_H_INCLUDED
#define HERO_H_INCLUDED

#include "../core/Entity.h"
#include "../core/Animation.h"

/**
 * @brief What the hero is doing. Each state has its own animation.
 * @details Attacking, blocking, getting hurt and dying are added together with combat.
 */
enum class HeroState {
	IDLE, WALK, HERO_STATE_MAX
};

/**
 * @brief Numbers that describe the hero. Upgrades change these values.
 */
struct HeroStats {
	/**
	 * @brief Moving speed in pixels per second.
	 */
	double move_speed;
};

/**
 * @brief The player character.
 * @details Moves with WASD (diagonal movement is not faster) and always faces the mouse cursor,
 * because the mouse is used for aiming.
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
	HeroState get_state() const { return state; }
public:
	HeroStats stats;
private:
	Animation &animation(HeroState s, Dir d);
	HeroState state;
	/**
	 * @brief animations[state][facing direction]
	 */
	Animation animations[static_cast<int>(HeroState::HERO_STATE_MAX)][static_cast<int>(Dir::DIR_MAX)];
};

#endif
