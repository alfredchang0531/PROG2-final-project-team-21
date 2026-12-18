#include "Entity.h"
#include "../shapes/Circle.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>

Dir
dir_from_vector(double dx, double dy) {
	if(std::abs(dx) > std::abs(dy))
		return (dx < 0) ? Dir::LEFT : Dir::RIGHT;
	return (dy < 0) ? Dir::UP : Dir::DOWN;
}

int Entity::next_id = 0;

Entity::Entity(const Point &pos, double radius) : radius(radius), id(next_id++) {
	shape.reset(new Circle{pos.x, pos.y, radius});
}

Point
Entity::get_position() const {
	return Point{shape->center_x(), shape->center_y()};
}

void
Entity::set_position(const Point &p) {
	shape->update_center_x(p.x);
	shape->update_center_y(p.y);
}

void
Entity::draw_hitbox() const {
	al_draw_circle(shape->center_x(), shape->center_y(), radius, al_map_rgb(255, 0, 0), 2);
}
