#include "Hero.h"
#include "../data/DataCenter.h"
#include "../core/Camera.h"
#include "../core/WorldMap.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>
#include <cstdio>

// fixed settings
namespace HeroSetting {
	constexpr char img_root_path[] = "./assets/image/hero";
	/**
	 * @brief Folder of each Dir, in the order of Dir.
	 */
	constexpr char dir_folder[][8] = {
		"up", "down", "left", "right"
	};
	/**
	 * @brief Image file of each HeroState, in the order of HeroState.
	 */
	constexpr char state_file[][8] = {
		"idle", "walk"
	};
	/**
	 * @brief Number of game frames each sprite frame is shown, for each HeroState.
	 */
	constexpr int state_frame_time[] = {
		10, 6
	};
	static_assert(sizeof(dir_folder) / sizeof(dir_folder[0]) == static_cast<int>(Dir::DIR_MAX), "one folder per Dir");
	static_assert(sizeof(state_file) / sizeof(state_file[0]) == static_cast<int>(HeroState::HERO_STATE_MAX), "one file per HeroState");
	static_assert(sizeof(state_frame_time) / sizeof(state_frame_time[0]) == static_cast<int>(HeroState::HERO_STATE_MAX), "one frame time per HeroState");

	constexpr int frame_size = 48;
	/**
	 * @brief The 48x48 sprites are drawn this many times larger.
	 */
	constexpr double draw_scale = 2;
	/**
	 * @brief Hit box radius in sprite pixels (before scaling). The body is about 22 pixels wide.
	 */
	constexpr double hitbox_radius = 10;
	/**
	 * @brief Distance from the sprite center down to the feet, in sprite pixels.
	 */
	constexpr double foot_offset = 16;

	constexpr double init_move_speed = 240;
}

Hero::Hero(const Point &pos) :
	Entity(pos, HeroSetting::hitbox_radius * HeroSetting::draw_scale), state(HeroState::IDLE) {
	using namespace HeroSetting;
	stats.move_speed = init_move_speed;
	// load animations[state][dir], e.g. "./assets/image/hero/left/walk.png"
	for(int s = 0; s < static_cast<int>(HeroState::HERO_STATE_MAX); ++s) {
		for(int d = 0; d < static_cast<int>(Dir::DIR_MAX); ++d) {
			char path[64];
			snprintf(path, sizeof(path), "%s/%s/%s.png", img_root_path, dir_folder[d], state_file[s]);
			animations[s][d] = Animation(path, frame_size, frame_size, state_frame_time[s]);
		}
	}
}

Animation&
Hero::animation(HeroState s, Dir d) {
	return animations[static_cast<int>(s)][static_cast<int>(d)];
}

/**
 * @details The update order is: move by WASD, face the mouse, then choose and advance the animation.
 */
void
Hero::update() {
	DataCenter *DC = DataCenter::get_instance();

	// 1. Move with WASD. The direction vector is normalized so diagonal movement is not faster.
	double dx = 0, dy = 0;
	if(DC->key_state[ALLEGRO_KEY_W]) dy -= 1;
	if(DC->key_state[ALLEGRO_KEY_S]) dy += 1;
	if(DC->key_state[ALLEGRO_KEY_A]) dx -= 1;
	if(DC->key_state[ALLEGRO_KEY_D]) dx += 1;
	const bool moving = (dx != 0 || dy != 0);
	if(moving) {
		const double len = std::sqrt(dx * dx + dy * dy);
		const double step = stats.move_speed / DC->FPS;
		Point p = get_position();
		p.x += dx / len * step;
		p.y += dy / len * step;
		set_position(DC->world->clamp(p, radius));
	}

	// 2. Face the mouse cursor. The mouse is in screen coordinates, the hero in world coordinates.
	const Point pos = get_position();
	const Point mouse = DC->camera->screen_to_world(DC->mouse);
	Dir new_facing = facing;
	if(mouse.x != pos.x || mouse.y != pos.y)
		new_facing = dir_from_vector(mouse.x - pos.x, mouse.y - pos.y);

	// 3. Pick the animation. A new action starts from its first frame;
	//    turning while doing the same action keeps the current step.
	const HeroState new_state = moving ? HeroState::WALK : HeroState::IDLE;
	Animation &next = animation(new_state, new_facing);
	if(new_state != state) next.reset();
	else if(new_facing != facing) next.sync(animation(state, facing));
	state = new_state;
	facing = new_facing;
	next.update();
}

void
Hero::draw() {
	using namespace HeroSetting;
	DataCenter *DC = DataCenter::get_instance();
	const Point p = get_position();
	// soft shadow under the feet
	al_draw_filled_ellipse(
		p.x, p.y + foot_offset * draw_scale,
		9 * draw_scale, 3 * draw_scale,
		al_map_rgba(0, 0, 0, 70));
	animation(state, facing).draw(p.x, p.y, draw_scale);
	if(DC->debug_mode) draw_hitbox();
}
