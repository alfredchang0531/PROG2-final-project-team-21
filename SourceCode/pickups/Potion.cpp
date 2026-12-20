#include "Potion.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../effects/FloatingText.h"
#include <allegro5/allegro_primitives.h>

// fixed settings
namespace PotionSetting {
	constexpr double radius = 11;
	/**
	 * @brief Frames before an untouched potion disappears (20 s).
	 */
	constexpr int lifetime = 1200;
	/**
	 * @brief The name of the buff floats up from this far above the hero.
	 */
	constexpr double text_height = 50;
}

Potion::Potion(const Point &pos, Buff buff) : Pickup(pos, PotionSetting::radius), buff(buff) {}

Potion *
Potion::random(const Point &pos) {
	return new Potion(pos, static_cast<Buff>(GameMath::random_int(0, BuffInfo::count - 1)));
}

void
Potion::on_collect(Hero &hero) {
	hero.add_buff(buff);
	SoundCenter::get_instance()->play_effect(Sounds::POTION, 0.9f);
	const Point h = hero.get_position();
	char text[32];
	snprintf(text, sizeof(text), "%s!", BuffInfo::name(buff));
	DataCenter::get_instance()->effects.push_back(
		new FloatingText(Point{h.x, h.y - PotionSetting::text_height}, text, BuffInfo::color(buff)));
}

int
Potion::lifetime() const {
	return PotionSetting::lifetime;
}

void
Potion::draw_bottle(double x, double y, Buff buff, double s) {
	const ALLEGRO_COLOR liquid = BuffInfo::color(buff);
	const ALLEGRO_COLOR outline = al_map_rgb(30, 25, 35);
	const double body_r = 8 * s;
	const double body_y = y + 4 * s;
	// glow behind the bottle in its color
	al_draw_filled_circle(x, body_y, body_r + 5 * s, al_premul_rgba_f(liquid.r, liquid.g, liquid.b, 0.25f));
	// neck and cork
	al_draw_filled_rectangle(x - 3 * s, y - 9 * s, x + 3 * s, body_y - body_r + 2 * s, al_map_rgb(200, 225, 235));
	al_draw_rectangle(x - 3 * s, y - 9 * s, x + 3 * s, body_y - body_r + 2 * s, outline, 1.5 * s);
	al_draw_filled_rectangle(x - 3.5 * s, y - 13 * s, x + 3.5 * s, y - 9 * s, al_map_rgb(150, 100, 55));
	al_draw_rectangle(x - 3.5 * s, y - 13 * s, x + 3.5 * s, y - 9 * s, outline, 1.5 * s);
	// round body: glass, then the liquid filling its lower part
	al_draw_filled_circle(x, body_y, body_r, al_map_rgb(200, 225, 235));
	al_draw_filled_pieslice(x, body_y, body_r - 1.5 * s, -0.35, GameMath::PI + 0.7, liquid);
	al_draw_circle(x, body_y, body_r, outline, 1.5 * s);
	// shine
	al_draw_filled_circle(x - 3 * s, body_y - 3 * s, 1.8 * s, al_map_rgb(255, 255, 255));
}

void
Potion::draw() {
	if(!visible()) return;
	const Point p = get_position();
	al_draw_filled_ellipse(p.x, p.y + 14, 8, 2.5, al_map_rgba(0, 0, 0, 60));
	draw_bottle(p.x, p.y + bob(), buff);
	if(DataCenter::get_instance()->debug_mode)
		al_draw_circle(p.x, p.y, PotionSetting::radius, al_map_rgb(255, 0, 0), 1);
}
