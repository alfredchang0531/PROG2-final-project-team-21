#include "HeartPickup.h"
#include "../hero/Hero.h"
#include "../data/DataCenter.h"
#include "../data/ImageCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include <allegro5/allegro_primitives.h>

// fixed settings
namespace HeartSetting {
	constexpr char img_path[] = "./assets/image/love.png";
	constexpr double radius = 10;
	/**
	 * @brief The 12x12 heart image is drawn this many times larger.
	 */
	constexpr double draw_scale = 2;
	/**
	 * @brief Frames before an untouched heart disappears (15 s).
	 */
	constexpr int lifetime = 900;
}

HeartPickup::HeartPickup(const Point &pos) : Pickup(pos, HeartSetting::radius) {}

void
HeartPickup::on_collect(Hero &hero) {
	hero.heal(1);
	SoundCenter::get_instance()->play_effect(Sounds::HEAL, 0.8f);
}

bool
HeartPickup::wanted_by(const Hero &hero) const {
	return hero.get_HP() < hero.stats.max_HP;
}

int
HeartPickup::lifetime() const {
	return HeartSetting::lifetime;
}

void
HeartPickup::draw() {
	using namespace HeartSetting;
	if(!visible()) return;
	const Point p = get_position();
	ALLEGRO_BITMAP *img = ImageCenter::get_instance()->get(img_path);
	const double w = al_get_bitmap_width(img) * draw_scale;
	const double h = al_get_bitmap_height(img) * draw_scale;
	al_draw_filled_ellipse(p.x, p.y + h / 2 + 3, w * 0.35, 2.5, al_map_rgba(0, 0, 0, 60));
	al_draw_scaled_bitmap(img, 0, 0, al_get_bitmap_width(img), al_get_bitmap_height(img),
		p.x - w / 2, p.y - h / 2 + bob(), w, h, 0);
	if(DataCenter::get_instance()->debug_mode)
		al_draw_circle(p.x, p.y, radius, al_map_rgb(255, 0, 0), 1);
}
