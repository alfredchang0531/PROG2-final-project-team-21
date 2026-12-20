#ifndef EFFECT_H_INCLUDED
#define EFFECT_H_INCLUDED

/**
 * @brief A short visual effect that does nothing to the game (a spore popping, a spark on a shield).
 * @details Effects live in DataCenter::effects. OperationCenter updates and draws them, and deletes them once finished.
 */
class Effect
{
public:
	virtual ~Effect() {}
	/**
	 * @brief Called once per frame.
	 */
	virtual void update() = 0;
	/**
	 * @brief Drawn in world coordinates, on top of the characters.
	 */
	virtual void draw() const = 0;
	/**
	 * @brief Drawn in world coordinates, under every character (e.g. a glowing circle on the ground). Default: nothing.
	 */
	virtual void draw_ground() const {}
	/**
	 * @brief Whether the effect is over and can be deleted.
	 */
	virtual bool is_finished() const = 0;
};

#endif
