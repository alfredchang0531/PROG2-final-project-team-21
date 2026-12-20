#include "Spawner.h"
#include "SkeletonKing.h"
#include "../hero/Hero.h"
#include "../core/Camera.h"
#include "../core/GameMath.h"
#include "../core/WorldMap.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../effects/SummonPortal.h"
#include "../projectiles/Projectile.h"
#include "../shapes/Rectangle.h"
#include <algorithm>
#include <cmath>
#include <limits>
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
	constexpr double never = std::numeric_limits<double>::infinity();
	/**
	 * @brief When each enemy type starts to appear (seconds), and how common it is, in the order of EnemyType.
	 * The healer and the boss never appear on their own.
	 */
	constexpr double unlock_time[] = {
		0, 30, 60, 90, never, never
	};
	constexpr int weight[] = {
		6, 3, 2, 2, 0, 0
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
	/**
	 * @brief The boss appears at 5:00, after a 3 s warning.
	 */
	constexpr double boss_time = 300;
	constexpr int warning_frames = 180;
	/**
	 * @brief F2 jumps the clock to this many seconds before the boss.
	 */
	constexpr double skip_lead = 10;
	/**
	 * @brief The boss appears this far from the hero...
	 */
	constexpr double boss_distance = 300;
	/**
	 * @brief ... and at least this far inside the world.
	 */
	constexpr double boss_world_edge = 120;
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

double
Spawner::boss_time() {
	return SpawnerSetting::boss_time;
}

double
Spawner::warning_seconds_left() const {
	return static_cast<double>(warning_timer) / DataCenter::get_instance()->FPS;
}

void
Spawner::skip_to_boss() {
	using namespace SpawnerSetting;
	DataCenter *DC = DataCenter::get_instance();
	if(stage == BossStage::WAITING) DC->play_time = std::max(DC->play_time, SpawnerSetting::boss_time - skip_lead);
}

void
Spawner::update() {
	DataCenter *DC = DataCenter::get_instance();
	switch(stage) {
		case BossStage::WAITING: {
			if(DC->play_time >= SpawnerSetting::boss_time - SpawnerSetting::warning_frames / DC->FPS) start_warning();
			break;
		} case BossStage::WARNING: {
			if(--warning_timer <= 0) summon_boss();
			break;
		} case BossStage::FIGHT: {
			if(DC->boss == nullptr || DC->boss->is_dying()) end_boss_fight();
			break;
		} case BossStage::DEFEATED: break;
	}
	// Normal enemies stop once the boss is out.
	if(stage == BossStage::FIGHT || stage == BossStage::DEFEATED) return;
	if(--timer > 0) return;
	const double t = DC->play_time;
	timer = static_cast<int>(std::lround(spawn_interval(t) * DC->FPS));
	if(static_cast<int>(DC->enemies.size()) >= max_alive(t)) return;
	spawn(choose_type(t));
}

void
Spawner::start_warning() {
	DataCenter *DC = DataCenter::get_instance();
	stage = BossStage::WARNING;
	warning_timer = SpawnerSetting::warning_frames;
	boss_point = pick_boss_point();
	DC->effects.push_back(new SummonPortal(boss_point, warning_timer));
	SoundCenter::get_instance()->play_effect(Sounds::GROWL, 0.8f, 0.75f);
}

void
Spawner::summon_boss() {
	DataCenter *DC = DataCenter::get_instance();
	stage = BossStage::FIGHT;
	SkeletonKing *king = new SkeletonKing(boss_point);
	DC->enemies.push_back(king);
	DC->boss = king;
	SoundCenter::get_instance()->play_effect(Sounds::EXPLOSION, 0.7f, 0.6f);
}

void
Spawner::end_boss_fight() {
	DataCenter *DC = DataCenter::get_instance();
	stage = BossStage::DEFEATED;
	SoundCenter::get_instance()->play_effect(Sounds::GROWL, 1, 0.45f);
	for(Enemy *e : DC->enemies) if(e != DC->boss) e->kill();
	for(Projectile *p : DC->projectiles) if(p->get_faction() == Faction::ENEMY) p->destroy();
}

Point
Spawner::pick_boss_point() const {
	using namespace SpawnerSetting;
	DataCenter *DC = DataCenter::get_instance();
	const Point h = DC->hero->get_position();
	// Left or right of the hero (the HUD covers the top of the screen), on the side toward the middle of the world.
	const double angle = (h.x <= DC->world_width / 2.) ? 0 : GameMath::PI;
	return DC->world->clamp(GameMath::offset(h, angle, boss_distance), boss_world_edge);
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
