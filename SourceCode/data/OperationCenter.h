#ifndef OPERATIONCENTER_H_INCLUDED
#define OPERATIONCENTER_H_INCLUDED

/**
 * @brief Class that defines functions for all object operations.
 * @details Object self-update, draw, and object-to-object interactions are handled here:
 * projectiles hitting characters, enemies pushing each other apart, and removing finished objects.
 * Melee attacks (the sword, enemy stabs) are handled by the attacker itself.
 */
class OperationCenter
{
public:
	static OperationCenter *get_instance() {
		static OperationCenter OC;
		return &OC;
	}
	/**
	 * @brief Highest level update function.
	 * @details Calls all other update functions.
	 */
	void update();
	/**
	 * @brief Highest level draw function.
	 * @details Calls all other draw functions. Expects the camera transform to be applied.
	 */
	void draw();
private:
	OperationCenter() {}
	/**
	 * @brief Player projectiles damage enemies, enemy projectiles damage the hero.
	 */
	void handle_projectile_hits();
	/**
	 * @brief Push overlapping enemies apart, and push enemies out of the hero, so they do not stack up.
	 */
	void separate_characters();
	/**
	 * @brief Delete enemies whose death animation is over and projectiles that are gone.
	 */
	void remove_finished();
};

#endif
