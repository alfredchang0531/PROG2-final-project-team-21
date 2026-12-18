#ifndef GAMEMATH_H_INCLUDED
#define GAMEMATH_H_INCLUDED

#include <chrono>
#include <cmath>
#include <random>
#include "../shapes/Point.h"

/**
 * @brief Small math helpers shared by weapons, enemies and the spawner.
 * @details Angles are in radians and follow screen coordinates: 0 points right and
 * positive angles turn clockwise (PI/2 points down), the same convention as atan2 and Allegro's arcs.
 */
namespace GameMath {
	constexpr double PI = 3.14159265358979323846;

	inline double deg_to_rad(double deg) { return deg * PI / 180; }

	/**
	 * @brief Direction of the vector from `from` to `to`.
	 */
	inline double angle_to(const Point &from, const Point &to) {
		return std::atan2(to.y - from.y, to.x - from.x);
	}

	/**
	 * @brief Signed difference a - b, wrapped into [-PI, PI].
	 */
	inline double angle_diff(double a, double b) {
		double d = std::fmod(a - b, 2 * PI);
		if(d > PI) d -= 2 * PI;
		if(d < -PI) d += 2 * PI;
		return d;
	}

	/**
	 * @brief The point `dist` pixels away from p in direction `angle`.
	 */
	inline Point offset(const Point &p, double angle, double dist) {
		return Point{p.x + std::cos(angle) * dist, p.y + std::sin(angle) * dist};
	}

	/**
	 * @brief Distance from point p to the line segment from a to b.
	 */
	inline double dist_to_segment(const Point &p, const Point &a, const Point &b) {
		const double dx = b.x - a.x, dy = b.y - a.y;
		const double len2 = dx * dx + dy * dy;
		double t = (len2 > 0) ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2 : 0;
		t = (t < 0) ? 0 : (t > 1 ? 1 : t);
		return Point::dist(p, Point{a.x + dx * t, a.y + dy * t});
	}

	/**
	 * @brief Shared random engine.
	 * @details Seeded from the clock: std::random_device of the bundled MinGW (GCC 8) returns the same numbers every run.
	 */
	inline std::mt19937 &rng() {
		static std::mt19937 engine{static_cast<unsigned>(
			std::chrono::high_resolution_clock::now().time_since_epoch().count())};
		return engine;
	}
	inline double random_real(double lo, double hi) {
		return std::uniform_real_distribution<double>(lo, hi)(rng());
	}
	inline int random_int(int lo, int hi) {
		return std::uniform_int_distribution<int>(lo, hi)(rng());
	}
}

#endif
