#ifndef GAME_H_INCLUDED
#define GAME_H_INCLUDED

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include "ui/HUD.h"

/**
 * @brief Main class that runs the whole game.
 * @details All game procedures must be processed through this class.
 */
class Game
{
public:
	void execute();
public:
	Game(bool testMode = false);
	~Game();
	void game_init();
	bool game_update();
	void game_draw();
private:
	/**
	 * @brief Create a fresh world, hero, camera and spawner. Any previous level is deleted first.
	 */
	void start_level();
	/**
	 * @brief Draw the running level: the world in world coordinates, then the HUD on top.
	 */
	void draw_level();
private:
	/**
	 * @brief States of the game process in game_update.
	 * @see Game::game_update()
	 */
	enum class STATE {
		START,     // -> LEVEL
		LEVEL,     // -> PAUSE, GAME_OVER, END
		PAUSE,     // -> LEVEL
		GAME_OVER, // -> LEVEL (restart)
		END
	};
	STATE state;
	ALLEGRO_EVENT event;
	ALLEGRO_BITMAP *game_icon;
	ALLEGRO_BITMAP *background;
	/**
	 * @brief Whether the start sound has been played on the START screen.
	 */
	bool start_sound_played;
	/**
	 * @brief Time (al_get_time) when the start sound ends and the game moves on to LEVEL.
	 * @details We keep the end time instead of the sample instance, because SoundCenter destroys finished instances.
	 */
	double start_screen_end_time;
	/**
	 * @brief Looping background music. nullptr until the level starts.
	 */
	ALLEGRO_SAMPLE_INSTANCE *bgm;
	HUD hud;
	/**
	 * @brief Frames since the hero's death animation ended. The game over screen appears after a short delay.
	 */
	int game_over_timer;
private:
	ALLEGRO_DISPLAY *display;
	ALLEGRO_TIMER *timer;
	ALLEGRO_EVENT_QUEUE *event_queue;
};

#endif
