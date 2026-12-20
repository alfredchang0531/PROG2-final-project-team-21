#include "ExpGem.h"
#include "../hero/Hero.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>

// fixed settings
namespace ExpGemSetting {
	constexpr double radius = 8;
	/**
	 * @brief Half height of the diamond for a value-1 gem, and how much each extra point adds.
	 */
	constexpr double base_size = 9;
	constexpr double size_per_value = 2;
}

ExpGem::ExpGem(const Point &pos, int value) : Pickup(pos, ExpGemSetting::radius), value(value) {}

void
ExpGem::on_collect(Hero &hero) {
	hero.experience.add(value);
	// many gems arrive together: at most one blip every 40 ms
	SoundCenter::get_instance()->play_effect(Sounds::PICKUP, 0.5f, 1, 0.04);
}

void
ExpGem::draw() {
	using namespace ExpGemSetting;
	const Point p = get_position();
	const double h = base_size + size_per_value * (std::min(value, 3) - 1);
	const double w = h * 0.65;
	// shadow on the ground, then the gem bobbing above it
	al_draw_filled_ellipse(p.x, p.y + h + 3, w * 0.8, 2.5, al_map_rgba(0, 0, 0, 60));
	draw_gem(p.x, p.y + bob(), value);
	if(DataCenter::get_instance()->debug_mode)
		al_draw_circle(p.x, p.y, ExpGemSetting::radius, al_map_rgb(255, 0, 0), 1);
}

void
ExpGem::draw_gem(double x, double y, int value) {
	using namespace ExpGemSetting;
	const Point p{x, y};
	const double h = base_size + size_per_value * (std::min(value, 3) - 1);
	const double w = h * 0.65;
	ALLEGRO_COLOR light, dark;
	if(value <= 1) {
		light = al_map_rgb(120, 200, 255);
		dark = al_map_rgb(40, 110, 220);
	} else if(value == 2) {
		light = al_map_rgb(130, 240, 150);
		dark = al_map_rgb(30, 160, 70);
	} else {
		light = al_map_rgb(240, 140, 255);
		dark = al_map_rgb(150, 50, 190);
	}
	// the two halves of the diamond (lit left side, dark right side)
	al_draw_filled_triangle(p.x, y - h, p.x - w, y, p.x, y + h, light);
	al_draw_filled_triangle(p.x, y - h, p.x + w, y, p.x, y + h, dark);
	// outline and a small shine
	const ALLEGRO_COLOR edge = al_map_rgb(255, 255, 255);
	al_draw_line(p.x, y - h, p.x - w, y, edge, 1);
	al_draw_line(p.x - w, y, p.x, y + h, edge, 1);
	al_draw_line(p.x, y + h, p.x + w, y, edge, 1);
	al_draw_line(p.x + w, y, p.x, y - h, edge, 1);
	al_draw_filled_circle(p.x - w * 0.35, y - h * 0.3, 1.5, edge);
}
