#include "HUD.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include "../data/ImageCenter.h"
#include "../hero/Hero.h"
#include "../enemies/Spawner.h"
#include "../core/Camera.h"
#include <allegro5/allegro_font.h>
#include <cstdio>

// fixed settings
namespace HUDSetting {
	constexpr char heart_img_path[] = "./assets/image/love.png";
	/**
	 * @brief The 12x12 heart is drawn this many times larger.
	 */
	constexpr double heart_scale = 3;
	constexpr double heart_gap = 6;
	constexpr double margin = 16;
	constexpr char controls_hint[] =
		"WASD move   Mouse aim   Left attack   Right aim/block   F switch weapon   ESC pause   F1 invincible   F3 debug";
}

/**
 * @brief Text with a 2-pixel black shadow, readable on the bright grass.
 */
static void
draw_shadow_text(ALLEGRO_FONT *font, ALLEGRO_COLOR color, double x, double y, int align, const char *text) {
	al_draw_text(font, al_map_rgb(0, 0, 0), x + 2, y + 2, align, text);
	al_draw_text(font, color, x, y, align, text);
}

void
HUD::format_time(double seconds, char *buf, int size) {
	const int total = static_cast<int>(seconds);
	snprintf(buf, size, "%02d:%02d", total / 60, total % 60);
}

void
HUD::draw() const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	ALLEGRO_FONT *medium = FC->caviar_dreams[FontSize::MEDIUM];
	ALLEGRO_FONT *small = FC->courier_new[FontSize::SMALL];
	const ALLEGRO_COLOR white = al_map_rgb(255, 255, 255);

	draw_hearts();
	// equipped weapon, under the hearts
	char text[64];
	snprintf(text, sizeof(text), "Weapon: %s  [F]", DC->hero->get_weapon().get_name());
	const double heart_size = al_get_bitmap_height(ImageCenter::get_instance()->get(heart_img_path)) * heart_scale;
	draw_shadow_text(medium, white, margin, margin + heart_size + 6, ALLEGRO_ALIGN_LEFT, text);

	// survival time, top center
	char time_text[16];
	format_time(DC->play_time, time_text, sizeof(time_text));
	draw_shadow_text(FC->caviar_dreams[FontSize::LARGE], white, DC->window_width / 2., margin, ALLEGRO_ALIGN_CENTRE, time_text);
	if(DC->cheat_invincible) {
		draw_shadow_text(medium, al_map_rgb(255, 220, 60), DC->window_width / 2., margin + 44,
			ALLEGRO_ALIGN_CENTRE, "INVINCIBLE (F1)");
	}

	// control hints, bottom left
	draw_shadow_text(small, white, margin, DC->window_height - margin - al_get_font_line_height(small),
		ALLEGRO_ALIGN_LEFT, controls_hint);
	if(DC->debug_mode) draw_debug_info();
}

void
HUD::draw_hearts() const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	ALLEGRO_BITMAP *heart = ImageCenter::get_instance()->get(heart_img_path);
	const int w = al_get_bitmap_width(heart), h = al_get_bitmap_height(heart);
	const Hero &hero = *DC->hero;
	for(int i = 0; i < hero.stats.max_HP; ++i) {
		// lost hearts are drawn dark and see-through (tint colors are premultiplied by alpha)
		const ALLEGRO_COLOR tint = (i < hero.get_HP())
			? al_map_rgb(255, 255, 255)
			: al_map_rgba_f(0.15f, 0.15f, 0.15f, 0.5f);
		al_draw_tinted_scaled_bitmap(heart, tint, 0, 0, w, h,
			margin + i * (w * heart_scale + heart_gap), margin, w * heart_scale, h * heart_scale, 0);
	}
}

void
HUD::draw_debug_info() const {
	DataCenter *DC = DataCenter::get_instance();
	ALLEGRO_FONT *small = FontCenter::get_instance()->courier_new[FontSize::SMALL];
	const Point hero_pos = DC->hero->get_position();
	const Point mouse_world = DC->camera->screen_to_world(DC->mouse);
	char text[160];
	snprintf(text, sizeof(text), "hero (%.0f, %.0f)  mouse (%.0f, %.0f)  enemies %d  projectiles %d",
		hero_pos.x, hero_pos.y, mouse_world.x, mouse_world.y,
		static_cast<int>(DC->enemies.size()), static_cast<int>(DC->projectiles.size()));
	const double right = DC->window_width - HUDSetting::margin;
	const double line = al_get_font_line_height(small) + 4;
	draw_shadow_text(small, al_map_rgb(255, 255, 255), right, HUDSetting::margin, ALLEGRO_ALIGN_RIGHT, text);
	const double t = DC->play_time;
	snprintf(text, sizeof(text), "difficulty: enemy HP x%.2f  new enemy every %.2f s  max %d alive",
		Spawner::HP_multiplier(t), Spawner::spawn_interval(t), Spawner::max_alive(t));
	draw_shadow_text(small, al_map_rgb(255, 255, 255), right, HUDSetting::margin + line, ALLEGRO_ALIGN_RIGHT, text);
	draw_shadow_text(small, al_map_rgb(255, 255, 255), right, HUDSetting::margin + 2 * line, ALLEGRO_ALIGN_RIGHT,
		"1-4: spawn goblin / mushroom / skeleton / flying eye at the mouse");
}
