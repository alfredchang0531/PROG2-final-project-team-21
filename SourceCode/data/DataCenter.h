#ifndef DATACENTER_H_INCLUDED
#define DATACENTER_H_INCLUDED

#include <allegro5/keycodes.h>
#include <vector>
#include "../shapes/Point.h"

class Hero;
class Camera;
class WorldMap;
class Enemy;
class SkeletonKing;
class Projectile;
class Spawner;
class Effect;
class Pickup;

/**
 * @brief Stores generic global data and relatively small data structures.
 * @details The globally used data such as FPS (frames per second), window size, and states of input devices (mouse and keyboard).
 * It also owns the objects of the running level: hero, camera, world map, enemies, projectiles, effects, pickups and the spawner.
 * ALLEGRO_BITMAP, fonts and sounds are managed by the other center objects.
 */
class DataCenter
{
public:
	static DataCenter *get_instance() {
		static DataCenter DC;
		return &DC;
	}
	~DataCenter();
public:
	/**
	 * @brief Size of mouse_state. Allegro numbers mouse buttons from 1 (1 = left, 2 = right, 3 = middle).
	 * @details Buttons with a larger number (e.g. side buttons) are ignored by Game::execute().
	 */
	static constexpr int MOUSE_BUTTON_MAX = 8;
public:
	double FPS;
	int window_width, window_height;
	/**
	 * @brief Size of the whole world in pixels. The window shows only part of it.
	 */
	int world_width, world_height;
	/**
	 * @brief Debug view (hit boxes, positions). Toggled with F3 while playing.
	 */
	bool debug_mode;
	/**
	 * @brief Stores the keyboard state whether a key is being pressed.
	 * @details The states will be updated once a key is pressed, asynchronously with frame update.
	 * @see Game::execute()
	 */
	bool key_state[ALLEGRO_KEY_MAX];
	/**
	 * @brief Stores the keyboard states of the previous frame.
	 * @details The states will be updated every frame.
	 * @see Game::game_update()
	 */
	bool prev_key_state[ALLEGRO_KEY_MAX];
	/**
	 * @brief Stores the mouse position relative to the game window.
	 * @details The state will be update once the mouse is moved.
	 * @see Game::execute()
	 */
	Point mouse;
	/**
	 * @brief Stores the state of every mouse button, indexed by Allegro's button number.
	 * @details The state will be update once a mouse button is clicked.
	 * @see Game::execute()
	 */
	bool mouse_state[MOUSE_BUTTON_MAX];
	/**
	 * @brief Stores the state of every mouse button of the previous frame.
	 * @details The state will be update every frame.
	 * @see Game::game_update()
	 */
	bool prev_mouse_state[MOUSE_BUTTON_MAX];
	/**
	 * @brief Whether a key went down in this frame (held keys count only once).
	 */
	bool key_pressed(int keycode) const { return key_state[keycode] && !prev_key_state[keycode]; }
	/**
	 * @brief Whether a mouse button went down in this frame (1 = left, 2 = right).
	 */
	bool mouse_pressed(int button) const { return mouse_state[button] && !prev_mouse_state[button]; }
public:
	/**
	 * @brief The player character. nullptr outside a level.
	 */
	Hero *hero;
	/**
	 * @brief The view that follows the hero. nullptr outside a level.
	 */
	Camera *camera;
	/**
	 * @brief The playing field. nullptr outside a level.
	 */
	WorldMap *world;
	/**
	 * @brief Living enemies. Removed by OperationCenter after their death animation.
	 */
	std::vector<Enemy*> enemies;
	/**
	 * @brief Flying arrows and enemy shots.
	 */
	std::vector<Projectile*> projectiles;
	/**
	 * @brief Visual effects (spore pops, shield sparks). Removed when finished.
	 */
	std::vector<Effect*> effects;
	/**
	 * @brief EXP gems and hearts lying on the ground. Removed once collected or gone.
	 */
	std::vector<Pickup*> pickups;
	/**
	 * @brief The boss while it is in DataCenter::enemies, otherwise nullptr.
	 * @details Set by the spawner when the boss appears, cleared by OperationCenter when the boss is removed.
	 */
	SkeletonKing *boss;
	/**
	 * @brief Creates enemies over time. nullptr outside a level.
	 */
	Spawner *spawner;
	/**
	 * @brief Seconds survived in the current level (does not count while paused).
	 */
	double play_time;
	/**
	 * @brief Enemies the hero has killed in the current level.
	 */
	int kills;
	/**
	 * @brief Cheat: the hero ignores all damage. Toggled with F1.
	 */
	bool cheat_invincible;
	/**
	 * @brief Delete all objects of the current level (used before starting a new one and on exit).
	 */
	void clear_level();
private:
	DataCenter();
};

#endif
