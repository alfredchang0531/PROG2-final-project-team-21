#ifndef GAME_H_INCLUDED
#define GAME_H_INCLUDED

#include <allegro5/allegro.h>
#include <allegro5/allegro_audio.h>
#include "ui/HUD.h"
#include "ui/MainMenu.h"
#include "ui/HowToScreen.h"
#include "ui/LevelUpScreen.h"
#include "ui/PauseScreen.h"
#include "ui/ResultScreen.h"
#include "upgrades/UpgradePool.h"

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
	 * @brief Draw the running level: the world in world coordinates, then (unless with_hud is false) the HUD on top.
	 */
	void draw_level(bool with_hud = true);
	/**
	 * @brief Open the level-up screen while the hero has level-ups waiting, otherwise go back to LEVEL.
	 * @details Once every upgrade is maxed, a level-up heals one heart instead.
	 */
	void check_level_up();
	/**
	 * @brief Leave the running level for the main menu (the level is deleted).
	 */
	void go_to_menu();
	/**
	 * @brief Play or pause the background music (it is paused together with the game).
	 */
	void set_music_playing(bool playing);
private:
	/**
	 * @brief States of the game process in game_update.
	 * @see Game::game_update()
	 */
	enum class STATE {
		MENU,      // -> LEVEL (start), HOW_TO, END (quit)
		HOW_TO,    // -> MENU
		LEVEL,     // -> LEVEL_UP, PAUSE, GAME_OVER, VICTORY
		LEVEL_UP,  // -> LEVEL (the game waits until an upgrade is chosen)
		PAUSE,     // -> LEVEL (resume or restart), MENU
		GAME_OVER, // -> LEVEL (restart), MENU
		VICTORY,   // -> LEVEL (restart), MENU
		END
	};
	STATE state;
	ALLEGRO_EVENT event;
	ALLEGRO_BITMAP *game_icon;
	/**
	 * @brief Time (al_get_time) when the growl played at start-up ends; the music starts after it.
	 * @details We keep the end time instead of the sample instance, because SoundCenter destroys finished instances.
	 */
	double intro_end_time;
	/**
	 * @brief Looping background music. nullptr until the start-up growl is over.
	 */
	ALLEGRO_SAMPLE_INSTANCE *bgm;
	MainMenu menu;
	HowToScreen how_to;
	HUD hud;
	/**
	 * @brief Every upgrade and how many times it was taken in this run.
	 */
	UpgradePool upgrades;
	LevelUpScreen level_up_screen;
	PauseScreen pause_screen;
	ResultScreen result_screen;
	/**
	 * @brief Frames since the hero's death animation ended. The game over screen appears after a short delay.
	 */
	int game_over_timer;
	/**
	 * @brief Frames since the boss died. The victory screen appears once its death animation is over.
	 */
	int victory_timer;
private:
	ALLEGRO_DISPLAY *display;
	ALLEGRO_TIMER *timer;
	ALLEGRO_EVENT_QUEUE *event_queue;
};

#endif
