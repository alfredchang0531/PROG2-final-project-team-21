#include "Spawner.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../shapes/Rectangle.h"
#include <algorithm>
#include <vector>

// fixed settings
namespace SpawnerSetting {
	/**
	 * @brief Frames before the first enemy appears.
	 */
	constexpr int first_delay = 60;
	/**
	 * @brief Frames between two enemies.
	 */
	constexpr int interval = 90;
	/**
	 * @brief No new enemy appears while this many are alive.
	 */
	constexpr int max_alive = 40;
	/**
	 * @brief Enemies appear this far outside the visible area.
	 */
	constexpr double margin = 60;
	/**
	 * @brief ... and at least this far inside the world.
	 */
	constexpr double world_edge = 30;
}

Spawner::Spawner() : timer(SpawnerSetting::first_delay) {}

void
Spawner::update() {
	if(timer > 0) {
		--timer;
		return;
	}
	timer = SpawnerSetting::interval;
	if(static_cast<int>(DataCenter::get_instance()->enemies.size()) >= SpawnerSetting::max_alive) return;
	spawn(EnemyType::GOBLIN);
}

Enemy*
Spawner::spawn(EnemyType type) {
	Enemy *enemy = Enemy::create(type, pick_spawn_point());
	DataCenter::get_instance()->enemies.push_back(enemy);
	return enemy;
}

/**
 * @details Pick a random point on a random side of the visible area, pushed out by margin.
 * Near the world edge some sides are outside the world, so only the sides inside it are used
 * (the world is much larger than the screen, so at least two sides are always available).
 */
Point
Spawner::pick_spawn_point() const {
	using namespace SpawnerSetting;
	using GameMath::random_real;
	DataCenter *DC = DataCenter::get_instance();
	const Rectangle v = DC->camera->view();
	const double min_x = world_edge, max_x = DC->world_width - world_edge;
	const double min_y = world_edge, max_y = DC->world_height - world_edge;
	const double above = v.y1 - margin, below = v.y2 + margin;
	const double left = v.x1 - margin, right = v.x2 + margin;
	enum Side { ABOVE, BELOW, LEFT, RIGHT };
	std::vector<Side> sides;
	if(above >= min_y) sides.push_back(ABOVE);
	if(below <= max_y) sides.push_back(BELOW);
	if(left >= min_x) sides.push_back(LEFT);
	if(right <= max_x) sides.push_back(RIGHT);
	// position along the side, kept inside the world
	const double x = random_real(std::max(v.x1, min_x), std::min(v.x2, max_x));
	const double y = random_real(std::max(v.y1, min_y), std::min(v.y2, max_y));
	if(sides.empty()) return Point{x, y}; // only if the world were smaller than the screen
	switch(sides[GameMath::random_int(0, static_cast<int>(sides.size()) - 1)]) {
		case ABOVE: return Point{x, above};
		case BELOW: return Point{x, below};
		case LEFT: return Point{left, y};
		default: return Point{right, y};
	}
}
