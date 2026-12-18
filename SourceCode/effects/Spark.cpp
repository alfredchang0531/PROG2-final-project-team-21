#include "Spark.h"
#include "../core/GameMath.h"
#include <allegro5/allegro_primitives.h>

// fixed settings
namespace SparkSetting {
	constexpr int duration = 12;
	constexpr int line_count = 5;
	/**
	 * @brief The lines spread over this angle around the spark's direction.
	 */
	constexpr double spread_deg = 100;
	constexpr double max_distance = 22;
}

Spark::Spark(const Point &pos, double angle) : pos(pos), angle(angle), timer(SparkSetting::duration) {}

void
Spark::update() {
	if(timer > 0) --timer;
}

void
Spark::draw() const {
	using namespace SparkSetting;
	// 0 at the start, 1 at the end
	const double t = 1 - static_cast<double>(timer) / duration;
	const float alpha = static_cast<float>(1 - t);
	const ALLEGRO_COLOR color = al_map_rgba_f(alpha, alpha, alpha * 0.8f, alpha);
	const double spread = GameMath::deg_to_rad(spread_deg);
	for(int i = 0; i < line_count; ++i) {
		const double a = angle - spread / 2 + spread * i / (line_count - 1);
		const Point from = GameMath::offset(pos, a, max_distance * t * 0.5);
		const Point to = GameMath::offset(pos, a, max_distance * t + 4);
		al_draw_line(from.x, from.y, to.x, to.y, color, 2);
	}
}

bool
Spark::is_finished() const {
	return timer == 0;
}
