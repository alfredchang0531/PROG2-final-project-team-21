#include "DataCenter.h"
#include <cstring>
#include "../hero/Hero.h"
#include "../core/Camera.h"
#include "../core/WorldMap.h"
#include "../enemies/Enemy.h"
#include "../enemies/Spawner.h"
#include "../projectiles/Projectile.h"
#include "../effects/Effect.h"
#include "../pickups/Pickup.h"

// fixed settings
namespace DataSetting {
	constexpr double FPS = 60;
	constexpr int window_width = 1280;
	constexpr int window_height = 720;
	// 3 x 3 screens
	constexpr int world_width = 3840;
	constexpr int world_height = 2160;
}

DataCenter::DataCenter() {
	this->FPS = DataSetting::FPS;
	this->window_width = DataSetting::window_width;
	this->window_height = DataSetting::window_height;
	this->world_width = DataSetting::world_width;
	this->world_height = DataSetting::world_height;
	debug_mode = false;
	memset(key_state, false, sizeof(key_state));
	memset(prev_key_state, false, sizeof(prev_key_state));
	mouse = Point(0, 0);
	memset(mouse_state, false, sizeof(mouse_state));
	memset(prev_mouse_state, false, sizeof(prev_mouse_state));
	hero = nullptr;
	camera = nullptr;
	world = nullptr;
	spawner = nullptr;
	boss = nullptr;
	play_time = 0;
	kills = 0;
	cheat_invincible = false;
}

DataCenter::~DataCenter() {
	clear_level();
}

void
DataCenter::clear_level() {
	delete hero;
	delete camera;
	delete world;
	delete spawner;
	hero = nullptr;
	camera = nullptr;
	world = nullptr;
	spawner = nullptr;
	for(Enemy *e : enemies) delete e;
	enemies.clear();
	boss = nullptr;
	for(Projectile *p : projectiles) delete p;
	projectiles.clear();
	for(Effect *e : effects) delete e;
	effects.clear();
	for(Pickup *p : pickups) delete p;
	pickups.clear();
	play_time = 0;
	kills = 0;
}
