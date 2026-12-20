#ifndef BUFF_H_INCLUDED
#define BUFF_H_INCLUDED

#include <allegro5/allegro.h>

/**
 * @brief Timed effects a potion gives the hero.
 * @details HASTE doubles the attack speed, INVINCIBLE ignores every hit, FURY doubles the attack.
 * Each one runs on its own timer; drinking the same potion again starts its timer over.
 */
enum class Buff {
	HASTE, INVINCIBLE, FURY, BUFF_MAX
};

/**
 * @brief Name, look and length of each Buff, shared by the potion, the hero, the HUD and the how-to page.
 */
namespace BuffInfo {
	constexpr int count = static_cast<int>(Buff::BUFF_MAX);
	/**
	 * @brief Short name, e.g. "Haste".
	 */
	const char *name(Buff buff);
	/**
	 * @brief What it does, e.g. "Attack speed x2".
	 */
	const char *effect(Buff buff);
	/**
	 * @brief How long it lasts, in frames.
	 */
	int duration(Buff buff);
	/**
	 * @brief Color of the potion and of its glow around the hero.
	 */
	ALLEGRO_COLOR color(Buff buff);
}

#endif
