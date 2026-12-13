#ifndef GAME_H_INCLUDED
#define GAME_H_INCLUDED

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>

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
	 * @brief Create a fresh world, hero and camera. Any previous level is deleted first.
	 */
	void start_level();
private:
	/**
	 * @brief States of the game process in game_update.
	 * @see Game::game_update()
	 */
	enum class STATE {
		START, // -> LEVEL
		LEVEL, // -> PAUSE, END
		PAUSE, // -> LEVEL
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
private:
	ALLEGRO_DISPLAY *display;
	ALLEGRO_TIMER *timer;
	ALLEGRO_EVENT_QUEUE *event_queue;
};

#endif
