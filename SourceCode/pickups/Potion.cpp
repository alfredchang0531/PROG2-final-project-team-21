#include "Potion.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../data/ImageCenter.h"
#include "../effects/FloatingText.h"
#include <allegro5/allegro.h>
#include <allegro5/allegro_primitives.h>
#include <cstdlib>
#include <string>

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
	constexpr char img_path[] = "./assets/image/potion_03f.png";
	/**
	 * @brief The 16 x 16 image is drawn this many times larger on the ground.
	 */
	constexpr double draw_scale = 2;
	/**
	 * @brief The image's liquid is red, in three shades (dark, middle, light): that is Fury.
	 * The other buffs get a copy of the image with those pixels in their own shades (indexed by Buff).
	 */
	constexpr unsigned char liquid_shades[3][3][3] = {
		{{25, 110, 170}, {60, 185, 240}, {150, 230, 255}},  // Haste: cyan
		{{175, 115, 15}, {235, 180, 35}, {255, 230, 120}},  // Invincible: gold
		{{162, 63, 23}, {228, 82, 25}, {255, 128, 79}}      // Fury: the image's own red
	};
	/**
	 * @brief Color distance (per channel) still counted as the same shade.
	 */
	constexpr int shade_tolerance = 6;
}

namespace {
	bool same_shade(const unsigned char *pixel, const unsigned char *shade) {
		for(int i = 0; i < 3; ++i)
			if(std::abs(pixel[i] - shade[i]) > PotionSetting::shade_tolerance) return false;
		return true;
	}

	/**
	 * @brief A copy of the potion image with the liquid in the buff's shades, or nullptr if it cannot be made.
	 */
	ALLEGRO_BITMAP *recolor(ALLEGRO_BITMAP *image, Buff buff) {
		using namespace PotionSetting;
		ALLEGRO_BITMAP *copy = al_clone_bitmap(image);
		if(copy == nullptr) return nullptr;
		// RGBA bytes in memory order, so the pixels can be read and written directly
		ALLEGRO_LOCKED_REGION *region = al_lock_bitmap(copy, ALLEGRO_PIXEL_FORMAT_ABGR_8888_LE, ALLEGRO_LOCK_READWRITE);
		if(region == nullptr) {
			al_destroy_bitmap(copy);
			return nullptr;
		}
		const auto &from = liquid_shades[static_cast<int>(Buff::FURY)];
		const auto &to = liquid_shades[static_cast<int>(buff)];
		for(int y = 0; y < al_get_bitmap_height(copy); ++y) {
			unsigned char *row = static_cast<unsigned char*>(region->data) + y * region->pitch;
			for(int x = 0; x < al_get_bitmap_width(copy); ++x) {
				unsigned char *pixel = row + x * 4;
				if(pixel[3] != 255) continue;
				for(int s = 0; s < 3; ++s) {
					if(!same_shade(pixel, from[s])) continue;
					for(int i = 0; i < 3; ++i) pixel[i] = to[s][i];
					break;
				}
			}
		}
		al_unlock_bitmap(copy);
		return copy;
	}

	/**
	 * @brief The potion image for a buff. The recolored copies are made on first use and kept by ImageCenter.
	 */
	ALLEGRO_BITMAP *potion_image(Buff buff) {
		using namespace PotionSetting;
		ImageCenter *IC = ImageCenter::get_instance();
		ALLEGRO_BITMAP *image = IC->get(img_path);
		if(buff == Buff::FURY) return image;
		const std::string key = std::string(img_path) + "#" + BuffInfo::name(buff);
		ALLEGRO_BITMAP *copy = IC->find(key);
		if(copy == nullptr) {
			copy = recolor(image, buff);
			if(copy == nullptr) return image;
			IC->put(key, copy);
		}
		return copy;
	}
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
	ALLEGRO_BITMAP *image = potion_image(buff);
	const double w = al_get_bitmap_width(image), h = al_get_bitmap_height(image);
	const double dw = w * PotionSetting::draw_scale * s, dh = h * PotionSetting::draw_scale * s;
	// a soft glow in the buff's color behind the round part of the bottle (the lower half of the image)
	const ALLEGRO_COLOR c = BuffInfo::color(buff);
	al_draw_filled_circle(x, y + dh * 0.22, dw * 0.45, al_premul_rgba_f(c.r, c.g, c.b, 0.25f));
	al_draw_scaled_bitmap(image, 0, 0, w, h, x - dw / 2, y - dh / 2, dw, dh, 0);
}

void
Potion::draw() {
	if(!visible()) return;
	const Point p = get_position();
	al_draw_filled_ellipse(p.x, p.y + 17, 10, 3, al_map_rgba(0, 0, 0, 60));
	draw_bottle(p.x, p.y + bob(), buff);
	if(DataCenter::get_instance()->debug_mode)
		al_draw_circle(p.x, p.y, PotionSetting::radius, al_map_rgb(255, 0, 0), 1);
}
