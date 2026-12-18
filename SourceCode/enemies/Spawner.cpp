#include "Spawner.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../shapes/Rectangle.h"
#include <algorithm>
#include <cmath>
#include <vector>

// fixed settings
namespace SpawnerSetting {
	/**
	 * @brief Frames before the first enemy appears.
	 */
	constexpr int first_delay = 60;
	/**
	 * @brief The difficulty rises until this time (5:00, when the boss will come), then stays.
	 */
	constexpr double ramp_time = 300;
	/**
	 * @brief Seconds between two enemies at the start and at ramp_time.
	 */
	constexpr double start_interval = 1.5, end_interval = 0.5;
	/**
	 * @brief Maximum number of living enemies at the start and at ramp_time.
	 */
	constexpr int start_max_alive = 40, end_max_alive = 70;
	/**
	 * @brief Enemy HP grows by 100% every this many seconds (x2 at 3:00, x2.67 at 5:00). It keeps growing after ramp_time.
	 */
	constexpr double HP_doubling_time = 180;
	/**
	 * @brief When each enemy type starts to appear (seconds), and how common it is, in the order of EnemyType.
	 */
	constexpr double unlock_time[] = {
		0, 30, 60, 90
	};
	constexpr int weight[] = {
		6, 3, 2, 2
	};
	constexpr int type_count = static_cast<int>(EnemyType::ENEMYTYPE_MAX);
	static_assert(sizeof(unlock_time) / sizeof(unlock_time[0]) == type_count, "one unlock time per EnemyType");
	static_assert(sizeof(weight) / sizeof(weight[0]) == type_count, "one weight per EnemyType");
	/**
	 * @brief Enemies appear this far outside the visible area.
	 */
	constexpr double margin = 60;
	/**
	 * @brief ... and at least this far inside the world.
	 */
	constexpr double world_edge = 30;
}

/**
 * @brief How far t is from 0 to ramp_time: 0 at the start, 1 from ramp_time on.
 */
static double
ramp(double t) {
	return std::max(0.0, std::min(1.0, t / SpawnerSetting::ramp_time));
}

double
Spawner::spawn_interval(double t) {
	using namespace SpawnerSetting;
	return start_interval + (end_interval - start_interval) * ramp(t);
}

int
Spawner::max_alive(double t) {
	using namespace SpawnerSetting;
	return start_max_alive + static_cast<int>(std::lround((end_max_alive - start_max_alive) * ramp(t)));
}

double
Spawner::HP_multiplier(double t) {
	return 1 + std::max(0.0, t) / SpawnerSetting::HP_doubling_time;
}

bool
Spawner::unlocked(EnemyType type, double t) {
	return t >= SpawnerSetting::unlock_time[static_cast<int>(type)];
}

EnemyType
Spawner::choose_type(double t) {
	using namespace SpawnerSetting;
	int total = 0;
	for(int i = 0; i < type_count; ++i)
		if(unlocked(static_cast<EnemyType>(i), t)) total += weight[i];
	// pick a number in [0, total) and find the type whose share contains it
	int r = GameMath::random_int(0, total - 1);
	for(int i = 0; i < type_count; ++i) {
		if(!unlocked(static_cast<EnemyType>(i), t)) continue;
		if(r < weight[i]) return static_cast<EnemyType>(i);
		r -= weight[i];
	}
	return EnemyType::GOBLIN;
}

Spawner::Spawner() : timer(SpawnerSetting::first_delay) {}

void
Spawner::update() {
	if(--timer > 0) return;
	DataCenter *DC = DataCenter::get_instance();
	const double t = DC->play_time;
	timer = static_cast<int>(std::lround(spawn_interval(t) * DC->FPS));
	if(static_cast<int>(DC->enemies.size()) >= max_alive(t)) return;
	spawn(choose_type(t));
}

Enemy*
Spawner::spawn(EnemyType type) {
	return spawn(type, pick_spawn_point());
}

Enemy*
Spawner::spawn(EnemyType type, const Point &pos) {
	DataCenter *DC = DataCenter::get_instance();
	Enemy *enemy = Enemy::create(type, pos);
	enemy->scale_HP(HP_multiplier(DC->play_time));
	DC->enemies.push_back(enemy);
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
