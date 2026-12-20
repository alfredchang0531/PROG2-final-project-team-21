#include "Game.h"
#include "Utils.h"
#include "data/DataCenter.h"
#include "data/OperationCenter.h"
#include "data/SoundCenter.h"
#include "data/ImageCenter.h"
#include "data/FontCenter.h"
#include "hero/Hero.h"
#include "enemies/Spawner.h"
#include "core/Camera.h"
#include "core/WorldMap.h"
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_acodec.h>
#include <cstring>

// fixed settings
constexpr char game_title[] = "Team 21 Final Project";
constexpr char game_icon_img_path[] = "./assets/image/game_icon.png";
constexpr char game_start_sound_path[] = "./assets/sound/growl.wav";
constexpr char background_img_path[] = "./assets/image/StartBackground.jpg";
constexpr char background_sound_path[] = "./assets/sound/BackgroundMusic.ogg";
/**
 * @brief Frames between the end of the hero's death animation and the game over screen.
 */
constexpr int game_over_delay = 60;
/**
 * @brief Frames between the boss's death and the victory screen (its death animation and fade take about 1.6 s).
 */
constexpr int victory_delay = 150;

/**
 * @brief Game entry.
 * @details The function processes all allegro events and update the event state to a generic data storage (i.e. DataCenter).
 * For timer event, the game_update and game_draw function will be called if and only if the current is timer.
 */
void
Game::execute() {
	DataCenter *DC = DataCenter::get_instance();
	// main game loop
	bool run = true;
	while(run) {
		// process all events here
		al_wait_for_event(event_queue, &event);
		switch(event.type) {
			case ALLEGRO_EVENT_TIMER: {
				run &= game_update();
				game_draw();
				break;
			} case ALLEGRO_EVENT_DISPLAY_CLOSE: { // stop game
				run = false;
				break;
			} case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT: {
				// The window lost focus, so the matching KEY_UP / BUTTON_UP events will never arrive.
				// Release everything to avoid keys that stay "pressed".
				memset(DC->key_state, false, sizeof(DC->key_state));
				memset(DC->mouse_state, false, sizeof(DC->mouse_state));
				break;
			} case ALLEGRO_EVENT_KEY_DOWN: {
				DC->key_state[event.keyboard.keycode] = true;
				break;
			} case ALLEGRO_EVENT_KEY_UP: {
				DC->key_state[event.keyboard.keycode] = false;
				break;
			} case ALLEGRO_EVENT_MOUSE_AXES: {
				DC->mouse.x = event.mouse.x;
				DC->mouse.y = event.mouse.y;
				break;
			} case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN: {
				// Ignore buttons that do not fit in mouse_state (e.g. side buttons).
				if(event.mouse.button < static_cast<unsigned int>(DataCenter::MOUSE_BUTTON_MAX))
					DC->mouse_state[event.mouse.button] = true;
				break;
			} case ALLEGRO_EVENT_MOUSE_BUTTON_UP: {
				if(event.mouse.button < static_cast<unsigned int>(DataCenter::MOUSE_BUTTON_MAX))
					DC->mouse_state[event.mouse.button] = false;
				break;
			} default: break;
		}
	}
}

/**
 * @brief Initialize all allegro addons and the game body.
 * @details Only one timer is created since a game and all its data should be processed synchronously.
 */
Game::Game(bool testMode) :
	game_icon(nullptr), background(nullptr),
	start_sound_played(false), start_screen_end_time(0), bgm(nullptr), game_over_timer(0), victory_timer(0) {
	DataCenter *DC = DataCenter::get_instance();
	GAME_ASSERT(al_init(), "failed to initialize allegro.");

	// initialize allegro addons
	bool addon_init = true;
	addon_init &= al_init_primitives_addon();
	addon_init &= al_init_font_addon();
	addon_init &= al_init_ttf_addon();
	addon_init &= al_init_image_addon();
	addon_init &= al_init_acodec_addon();
	GAME_ASSERT(addon_init, "failed to initialize allegro addons.");

	if(testMode) {
		timer = nullptr;
		event_queue = nullptr;
		display = nullptr;
		debug_log("Game initialized in test mode.\n");
		return;
	}

	// initialize events
	bool event_init = true;
	event_init &= al_install_keyboard();
	event_init &= al_install_mouse();
	event_init &= al_install_audio();
	GAME_ASSERT(event_init, "failed to initialize allegro events.");

	// initialize game body
	GAME_ASSERT(
		timer = al_create_timer(1.0 / DC->FPS),
		"failed to create timer.");
	GAME_ASSERT(
		event_queue = al_create_event_queue(),
		"failed to create event queue.");
	GAME_ASSERT(
		display = al_create_display(DC->window_width, DC->window_height),
		"failed to create display.");
	al_set_window_title(display, game_title);

	debug_log("Game initialized.\n");
	game_init();
}

/**
 * @brief Initialize all auxiliary resources.
 */
void
Game::game_init() {
	SoundCenter *SC = SoundCenter::get_instance();
	ImageCenter *IC = ImageCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	// set window icon
	game_icon = IC->get(game_icon_img_path);
	al_set_display_icon(display, game_icon);

	// register events to event_queue
	al_register_event_source(event_queue, al_get_display_event_source(display));
	al_register_event_source(event_queue, al_get_keyboard_event_source());
	al_register_event_source(event_queue, al_get_mouse_event_source());
	al_register_event_source(event_queue, al_get_timer_event_source(timer));

	// init sound setting
	SC->init();

	// init font setting
	FC->init();

	// game start
	background = IC->get(background_img_path);
	debug_log("Game state: change to START\n");
	state = STATE::START;
	al_start_timer(timer);
}

void
Game::start_level() {
	DataCenter *DC = DataCenter::get_instance();
	DC->clear_level();
	DC->world = new WorldMap(DC->world_width, DC->world_height);
	DC->hero = new Hero(Point{DC->world_width / 2., DC->world_height / 2.});
	DC->camera = new Camera(DC->world_width, DC->world_height);
	DC->camera->snap_to(DC->hero->get_position());
	DC->spawner = new Spawner();
	upgrades.reset();
	game_over_timer = 0;
	victory_timer = 0;
	debug_log("<Game> level started.\n");
}

/**
 * @brief The function processes all data update.
 * @details The behavior of the whole game body is determined by its state.
 * @return Whether the game should keep running (true) or reaches the termination criteria (false).
 * @see Game::STATE
 */
bool
Game::game_update() {
	DataCenter *DC = DataCenter::get_instance();
	OperationCenter *OC = OperationCenter::get_instance();
	SoundCenter *SC = SoundCenter::get_instance();

	switch(state) {
		case STATE::START: {
			if(!start_sound_played) {
				ALLEGRO_SAMPLE_INSTANCE *instance = SC->play(game_start_sound_path, ALLEGRO_PLAYMODE_ONCE);
				start_screen_end_time = al_get_time() + al_get_sample_instance_time(instance);
				start_sound_played = true;
			}
			if(al_get_time() >= start_screen_end_time) {
				start_level();
				debug_log("<Game> state: change to LEVEL\n");
				state = STATE::LEVEL;
			}
			break;
		} case STATE::LEVEL: {
			if(bgm == nullptr) {
				bgm = SC->play(background_sound_path, ALLEGRO_PLAYMODE_LOOP);
			}
			if(DC->key_pressed(ALLEGRO_KEY_F3)) {
				DC->debug_mode = !DC->debug_mode;
				debug_log("<Game> debug view %s\n", DC->debug_mode ? "on" : "off");
			}
			if(DC->key_pressed(ALLEGRO_KEY_F1)) {
				DC->cheat_invincible = !DC->cheat_invincible;
				debug_log("<Game> invincible cheat %s\n", DC->cheat_invincible ? "on" : "off");
			}
			if(DC->key_pressed(ALLEGRO_KEY_F2)) {
				DC->spawner->skip_to_boss();
				debug_log("<Game> skip to boss cheat, time %.0f s\n", DC->play_time);
			}
			// Debug view only: keys 1-5 spawn a goblin / mushroom / skeleton / flying eye / healer at the mouse,
			// L gives exactly the EXP the next level needs.
			if(DC->debug_mode && !DC->hero->is_dead()) {
				for(int i = 0; i < static_cast<int>(EnemyType::SKELETON_KING); ++i) {
					if(!DC->key_pressed(ALLEGRO_KEY_1 + i)) continue;
					const Point at = DC->world->clamp(DC->camera->screen_to_world(DC->mouse), 30);
					DC->spawner->spawn(static_cast<EnemyType>(i), at);
				}
				if(DC->key_pressed(ALLEGRO_KEY_L)) {
					Experience &xp = DC->hero->experience;
					xp.add(xp.get_needed() - xp.get_exp());
				}
			}
			if(DC->hero->death_animation_finished() && ++game_over_timer >= game_over_delay) {
				debug_log("<Game> state: change to GAME_OVER\n");
				state = STATE::GAME_OVER;
			} else if(!DC->hero->is_dead() && DC->spawner->boss_defeated() && ++victory_timer >= victory_delay) {
				debug_log("<Game> state: change to VICTORY\n");
				state = STATE::VICTORY;
			} else if(!DC->hero->is_dead() && DC->key_pressed(ALLEGRO_KEY_ESCAPE)) {
				SC->toggle_playing(bgm);
				debug_log("<Game> state: change to PAUSE\n");
				state = STATE::PAUSE;
			}
			break;
		} case STATE::LEVEL_UP: {
			const int choice = level_up_screen.update();
			if(choice >= 0) {
				upgrades.take(choice, *DC->hero);
				DC->hero->experience.spend_level_up();
				debug_log("<Game> upgrade chosen: %s\n", upgrades.get(choice).get_name());
				check_level_up();
			}
			break;
		} case STATE::PAUSE: {
			if(DC->key_pressed(ALLEGRO_KEY_ESCAPE)) {
				SC->toggle_playing(bgm);
				debug_log("<Game> state: change to LEVEL\n");
				state = STATE::LEVEL;
			} else if(DC->key_pressed(ALLEGRO_KEY_R)) {
				SC->toggle_playing(bgm);
				start_level();
				debug_log("<Game> restart, state: change to LEVEL\n");
				state = STATE::LEVEL;
			} else if(DC->key_pressed(ALLEGRO_KEY_Q)) {
				debug_log("<Game> state: change to END\n");
				state = STATE::END;
			}
			break;
		} case STATE::GAME_OVER:
		case STATE::VICTORY: {
			if(DC->key_pressed(ALLEGRO_KEY_R)) {
				start_level();
				debug_log("<Game> state: change to LEVEL\n");
				state = STATE::LEVEL;
			} else if(DC->key_pressed(ALLEGRO_KEY_Q)) {
				debug_log("<Game> state: change to END\n");
				state = STATE::END;
			}
			break;
		} case STATE::END: {
			return false;
		}
	}
	if(state != STATE::PAUSE) SC->update();
	// The world only moves while playing (and on the game over screen, behind the text).
	// It stays frozen on the start, pause, level-up and victory screens.
	if(state == STATE::LEVEL || state == STATE::GAME_OVER) OC->update();
	// No more level-ups once the boss is beaten: the victory screen is coming.
	if(state == STATE::LEVEL && !DC->spawner->boss_defeated()) check_level_up();
	// game_update is finished. The states of current frame will be previous states of the next frame.
	memcpy(DC->prev_key_state, DC->key_state, sizeof(DC->key_state));
	memcpy(DC->prev_mouse_state, DC->mouse_state, sizeof(DC->mouse_state));
	return true;
}

/**
 * @brief Draw the whole game and objects.
 */
void
Game::game_draw() {
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	ALLEGRO_FONT *title_font = FC->caviar_dreams[FontSize::LARGE];
	const double cx = DC->window_width / 2.;
	// al_draw_text uses y as the top of the text, so move up by half a line to center it vertically.
	const double cy = DC->window_height / 2. - al_get_font_line_height(title_font) / 2.;

	// Flush the screen first.
	al_clear_to_color(al_map_rgb(100, 100, 100));
	switch(state) {
		case STATE::START: {
			// background, stretched to fill the window
			al_draw_scaled_bitmap(
				background,
				0, 0, al_get_bitmap_width(background), al_get_bitmap_height(background),
				0, 0, DC->window_width, DC->window_height, 0);
			// title with a simple drop shadow so it stays readable on the bright background
			al_draw_text(
				title_font, al_map_rgb(0, 0, 0),
				cx + 2, cy + 2, ALLEGRO_ALIGN_CENTRE, game_title);
			al_draw_text(
				title_font, al_map_rgb(255, 255, 255),
				cx, cy, ALLEGRO_ALIGN_CENTRE, game_title);
			break;
		} case STATE::LEVEL: {
			draw_level();
			break;
		} case STATE::LEVEL_UP: {
			draw_level();
			level_up_screen.draw(upgrades, DC->hero->experience.get_level());
			break;
		} case STATE::PAUSE: {
			// The pause screen shows the same numbers, so the HUD is left out.
			draw_level(false);
			pause_screen.draw(upgrades, *DC->hero, DC->play_time);
			break;
		} case STATE::GAME_OVER:
		case STATE::VICTORY: {
			// The result screen shows the same numbers, so the HUD is left out.
			draw_level(false);
			result_screen.draw(state == STATE::VICTORY, DC->play_time, DC->hero->experience.get_level(), DC->kills);
			break;
		} case STATE::END: {
			break;
		}
	}
	al_flip_display();
}

void
Game::check_level_up() {
	DataCenter *DC = DataCenter::get_instance();
	Hero &hero = *DC->hero;
	if(hero.is_dead()) return;
	// Nothing left to choose: each level-up heals instead.
	while(hero.experience.get_unspent() > 0 && !upgrades.any_available()) {
		hero.experience.spend_level_up();
		hero.heal(1);
	}
	if(hero.experience.get_unspent() > 0) {
		level_up_screen.open(upgrades);
		if(state != STATE::LEVEL_UP) debug_log("<Game> state: change to LEVEL_UP\n");
		state = STATE::LEVEL_UP;
	} else if(state == STATE::LEVEL_UP) {
		debug_log("<Game> state: change to LEVEL\n");
		state = STATE::LEVEL;
	}
}

void
Game::draw_level(bool with_hud) {
	DataCenter *DC = DataCenter::get_instance();
	// the world, in world coordinates
	DC->camera->apply();
	OperationCenter::get_instance()->draw();
	// UI, in screen coordinates
	DC->camera->reset();
	if(with_hud) hud.draw();
}

Game::~Game() {
	if(display) al_destroy_display(display);
	if(timer) al_destroy_timer(timer);
	if(event_queue) al_destroy_event_queue(event_queue);
}
