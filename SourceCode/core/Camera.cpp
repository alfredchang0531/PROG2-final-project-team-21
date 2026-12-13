#include "Camera.h"
#include "../data/DataCenter.h"
#include <allegro5/allegro.h>
#include <algorithm>
#include <cmath>

// fixed settings
namespace CameraSetting {
	/**
	 * @brief Fraction of the remaining distance the camera moves each frame. 1 = no smoothing.
	 */
	constexpr double follow_rate = 0.12;
}

Camera::Camera(double world_w, double world_h) : x(0), y(0), world_w(world_w), world_h(world_h) {}

double
Camera::clamp_x(double x) const {
	DataCenter *DC = DataCenter::get_instance();
	return std::max(0.0, std::min(x, world_w - DC->window_width));
}

double
Camera::clamp_y(double y) const {
	DataCenter *DC = DataCenter::get_instance();
	return std::max(0.0, std::min(y, world_h - DC->window_height));
}

void
Camera::update(const Point &target) {
	DataCenter *DC = DataCenter::get_instance();
	double goal_x = clamp_x(target.x - DC->window_width / 2.);
	double goal_y = clamp_y(target.y - DC->window_height / 2.);
	x += (goal_x - x) * CameraSetting::follow_rate;
	y += (goal_y - y) * CameraSetting::follow_rate;
}

void
Camera::snap_to(const Point &target) {
	DataCenter *DC = DataCenter::get_instance();
	x = clamp_x(target.x - DC->window_width / 2.);
	y = clamp_y(target.y - DC->window_height / 2.);
}

void
Camera::apply() const {
	ALLEGRO_TRANSFORM t;
	al_identity_transform(&t);
	// Whole pixels only, otherwise pixel art and tile edges flicker while the camera glides.
	al_translate_transform(&t, -std::round(x), -std::round(y));
	al_use_transform(&t);
}

void
Camera::reset() const {
	ALLEGRO_TRANSFORM t;
	al_identity_transform(&t);
	al_use_transform(&t);
}

Point
Camera::screen_to_world(const Point &p) const {
	return Point{p.x + std::round(x), p.y + std::round(y)};
}

Point
Camera::world_to_screen(const Point &p) const {
	return Point{p.x - std::round(x), p.y - std::round(y)};
}

Rectangle
Camera::view() const {
	DataCenter *DC = DataCenter::get_instance();
	return Rectangle{x, y, x + DC->window_width, y + DC->window_height};
}
