#ifndef ENTITY_H_INCLUDED
#define ENTITY_H_INCLUDED

#include "../Object.h"
#include "../shapes/Point.h"

/**
 * @brief Facing direction of a character. The order matches the hero sprite folders.
 */
enum class Dir {
	UP, DOWN, LEFT, RIGHT, DIR_MAX
};

/**
 * @brief The one of the four directions closest to the vector (dx, dy).
 * @details Screen y grows downward, so a negative dy means UP.
 */
Dir dir_from_vector(double dx, double dy);

/**
 * @brief What happened when an attack reached a character.
 */
enum class HitResult {
	HIT,     // the character lost HP
	BLOCKED, // stopped by a shield (the hero's sword block, the skeleton's shield)
	IGNORED  // the character is invincible, dying or already dead
};

/**
 * @brief Base class of every character in the world (the hero and the enemies).
 * @details An Entity has a position, a circular hit box, and a facing direction.
 * The hit box (Object::shape) is a Circle centered on the entity's position.
 * Child classes decide how the entity moves (update) and looks (draw).
 */
class Entity : public Object
{
public:
	/**
	 * @param pos position in world coordinates.
	 * @param radius hit box radius in pixels.
	 */
	Entity(const Point &pos, double radius);
	virtual ~Entity() {}
	/**
	 * @brief Called once per frame while the game is running.
	 */
	virtual void update() = 0;
	Point get_position() const;
	void set_position(const Point &p);
	double get_radius() const { return radius; }
	Dir get_facing() const { return facing; }
	/**
	 * @brief Unique number of this entity.
	 * @details Attacks remember which entities they already hit by id: a pointer could be reused by a new entity after the old one is deleted.
	 */
	int get_id() const { return id; }
	/**
	 * @brief Y coordinate of the entity's feet. Entities are drawn from the smallest value to the largest,
	 * so characters lower on the screen appear in front.
	 */
	virtual double get_sort_y() const { return get_position().y + radius; }
	/**
	 * @brief Draw the hit box outline (debug view, toggled with F3).
	 */
	void draw_hitbox() const;
protected:
	double radius;
	Dir facing = Dir::DOWN;
private:
	int id;
	static int next_id;
};

#endif
