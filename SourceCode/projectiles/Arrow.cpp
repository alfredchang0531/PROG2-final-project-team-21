#include "Arrow.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include <allegro5/allegro_primitives.h>
#include <cmath>

// fixed settings
namespace ArrowSetting {
	constexpr double hitbox_radius = 6;
	constexpr double length = 30;
	constexpr double head_length = 9;
	constexpr double head_half_width = 5;
}

Arrow::Arrow(const Point &pos, double angle, double speed, double range, int damage, int pierce) :
	Projectile(pos, angle, speed, range, damage, Faction::PLAYER, ArrowSetting::hitbox_radius, pierce) {}

void
Arrow::draw() {
	using namespace ArrowSetting;
	using GameMath::offset;
	// The position is the middle of the arrow.
	const Point center = get_position();
	const Point tip = offset(center, angle, length / 2);
	const Point tail = offset(center, angle, -length / 2);
	const Point head_base = offset(tip, angle, -head_length);
	const double side = angle + GameMath::PI / 2;
	// shaft
	al_draw_line(tail.x, tail.y, head_base.x, head_base.y, al_map_rgb(120, 82, 45), 3);
	// head
	const Point h1 = offset(head_base, side, head_half_width);
	const Point h2 = offset(head_base, side, -head_half_width);
	al_draw_filled_triangle(tip.x, tip.y, h1.x, h1.y, h2.x, h2.y, al_map_rgb(215, 215, 225));
	// feathers
	const Point f = offset(tail, angle, 6);
	const Point f1 = offset(tail, side, 4);
	const Point f2 = offset(tail, side, -4);
	al_draw_line(f.x, f.y, f1.x, f1.y, al_map_rgb(240, 240, 240), 2);
	al_draw_line(f.x, f.y, f2.x, f2.y, al_map_rgb(240, 240, 240), 2);
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}
