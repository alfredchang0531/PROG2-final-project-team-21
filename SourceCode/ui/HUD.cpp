#include "HUD.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include "../data/ImageCenter.h"
#include "../hero/Hero.h"
#include "../enemies/Spawner.h"
#include "../enemies/SkeletonKing.h"
#include "../core/Camera.h"
#include "../pickups/Potion.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <cmath>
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
	/**
	 * @brief The EXP bar runs along the top edge of the window; everything else starts below it.
	 */
	constexpr double exp_bar_height = 18;
	constexpr double top = exp_bar_height + margin;
	constexpr char controls_hint[] =
		"WASD move  Mouse aim  Left attack  Right aim/block  F switch  SPACE ultimate  ESC pause    F1 invincible  F2 skip to 4:50  F3 debug";
	/**
	 * @brief The ultimate's charge bar under the weapon name.
	 */
	constexpr double ultimate_bar_width = 230;
	constexpr double ultimate_bar_height = 12;
	/**
	 * @brief Width of one active buff (bottle and seconds) in the row under the ultimate bar.
	 */
	constexpr double buff_slot_width = 150;
	/**
	 * @brief The boss's HP bar, centered under the clock.
	 */
	constexpr double boss_bar_width = 560;
	constexpr double boss_bar_height = 16;
	/**
	 * @brief The warning and the boss's announcements are centered at this height (part of the window height).
	 */
	constexpr double message_height = 0.27;
}

void
HUD::draw_shadow_text(ALLEGRO_FONT *font, ALLEGRO_COLOR color, double x, double y, int align, const char *text) {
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

	draw_exp_bar();
	draw_hearts();
	// equipped weapon, under the hearts
	char text[64];
	snprintf(text, sizeof(text), "Weapon: %s  [F]", DC->hero->get_weapon().get_name());
	const double heart_size = al_get_bitmap_height(ImageCenter::get_instance()->get(heart_img_path)) * heart_scale;
	const double weapon_y = top + heart_size + 6;
	draw_shadow_text(medium, white, margin, weapon_y, ALLEGRO_ALIGN_LEFT, text);
	const double below_ultimate = draw_ultimate(weapon_y + al_get_font_line_height(medium) + 8);
	draw_buffs(below_ultimate + 4);

	// survival time, top center
	char time_text[16];
	format_time(DC->play_time, time_text, sizeof(time_text));
	draw_shadow_text(FC->caviar_dreams[FontSize::LARGE], white, DC->window_width / 2., top, ALLEGRO_ALIGN_CENTRE, time_text);
	double below_clock = top + 44;
	if(DC->boss != nullptr && !DC->boss->is_dead()) below_clock = draw_boss_bar(below_clock);
	if(DC->cheat_invincible) {
		draw_shadow_text(medium, al_map_rgb(255, 220, 60), DC->window_width / 2., below_clock,
			ALLEGRO_ALIGN_CENTRE, "INVINCIBLE (F1)");
	}
	draw_boss_message();

	// control hints, bottom left
	draw_shadow_text(small, white, margin, DC->window_height - margin - al_get_font_line_height(small),
		ALLEGRO_ALIGN_LEFT, controls_hint);
	if(DC->debug_mode) draw_debug_info();
}

double
HUD::draw_ultimate(double y) const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	ALLEGRO_FONT *normal = FontCenter::get_instance()->caviar_dreams[FontSize::NORMAL];
	const Hero &hero = *DC->hero;
	const Ultimate *running = hero.get_ultimate();
	char text[64];
	double fill;
	ALLEGRO_COLOR color, text_color = al_map_rgb(255, 255, 255);
	if(running != nullptr) {
		// the running skill: its name and a bar that empties
		fill = static_cast<double>(running->get_frames_left()) / running->get_duration();
		color = al_map_rgb(150, 220, 255);
		snprintf(text, sizeof(text), "%s!", running->get_name());
		text_color = al_map_rgb(170, 230, 255);
	} else if(hero.ultimate_ready()) {
		// charged: gold, blinking
		fill = 1;
		const bool bright = static_cast<int>(al_get_time() * 3) % 2 == 0;
		color = bright ? al_map_rgb(255, 215, 70) : al_map_rgb(215, 160, 30);
		snprintf(text, sizeof(text), "Ultimate READY - SPACE");
		text_color = al_map_rgb(255, 220, 90);
	} else {
		fill = static_cast<double>(hero.get_ultimate_charge()) / Hero::ultimate_cost();
		color = al_map_rgb(140, 120, 255);
		snprintf(text, sizeof(text), "Ultimate  %d / %d kills", hero.get_ultimate_charge(), Hero::ultimate_cost());
	}
	draw_shadow_text(normal, text_color, margin, y, ALLEGRO_ALIGN_LEFT, text);
	const double y1 = y + al_get_font_line_height(normal) + 4;
	const double x1 = margin, x2 = margin + ultimate_bar_width;
	al_draw_filled_rectangle(x1 - 2, y1 - 2, x2 + 2, y1 + ultimate_bar_height + 2, al_map_rgb(0, 0, 0));
	al_draw_filled_rectangle(x1, y1, x2, y1 + ultimate_bar_height, al_map_rgb(30, 28, 55));
	al_draw_filled_rectangle(x1, y1, x1 + ultimate_bar_width * fill, y1 + ultimate_bar_height, color);
	al_draw_filled_rectangle(x1, y1, x1 + ultimate_bar_width * fill, y1 + ultimate_bar_height * 0.35, al_premul_rgba(255, 255, 255, 70));
	return y1 + ultimate_bar_height + 6;
}

void
HUD::draw_buffs(double y) const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	ALLEGRO_FONT *normal = FontCenter::get_instance()->caviar_dreams[FontSize::NORMAL];
	double x = margin;
	for(int i = 0; i < BuffInfo::count; ++i) {
		const Buff b = static_cast<Buff>(i);
		const int left = DC->hero->buff_frames_left(b);
		if(left == 0) continue;
		Potion::draw_bottle(x + 11, y + 16, b, 0.9);
		char text[32];
		snprintf(text, sizeof(text), "%s %ds", BuffInfo::name(b), static_cast<int>(std::ceil(left / DC->FPS)));
		draw_shadow_text(normal, BuffInfo::color(b), x + 26, y + 16 - al_get_font_line_height(normal) / 2., ALLEGRO_ALIGN_LEFT, text);
		x += buff_slot_width;
	}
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
			margin + i * (w * heart_scale + heart_gap), top, w * heart_scale, h * heart_scale, 0);
	}
}

double
HUD::draw_boss_bar(double y) const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	const SkeletonKing &boss = *DC->boss;
	ALLEGRO_FONT *name_font = FC->caviar_dreams[FontSize::MEDIUM];
	ALLEGRO_FONT *small = FC->courier_new[FontSize::SMALL];
	const double cx = DC->window_width / 2.;
	draw_shadow_text(name_font, al_map_rgb(235, 190, 255), cx, y, ALLEGRO_ALIGN_CENTRE,
		boss.is_enraged() ? "The Skeleton King  -  ENRAGED" : "The Skeleton King");
	const double y1 = y + al_get_font_line_height(name_font) + 4;
	const double x1 = cx - boss_bar_width / 2, x2 = cx + boss_bar_width / 2;
	const double fill = static_cast<double>(boss.get_HP()) / boss.get_max_HP();
	al_draw_filled_rectangle(x1 - 3, y1 - 3, x2 + 3, y1 + boss_bar_height + 3, al_map_rgb(0, 0, 0));
	al_draw_filled_rectangle(x1, y1, x2, y1 + boss_bar_height, al_map_rgb(50, 15, 30));
	// red, darker purple-red once enraged; lighter upper part for a little shine
	const ALLEGRO_COLOR color = boss.is_enraged() ? al_map_rgb(190, 30, 110) : al_map_rgb(210, 40, 50);
	al_draw_filled_rectangle(x1, y1, x1 + boss_bar_width * fill, y1 + boss_bar_height, color);
	al_draw_filled_rectangle(x1, y1, x1 + boss_bar_width * fill, y1 + boss_bar_height * 0.35, al_premul_rgba(255, 255, 255, 60));
	// mark at half HP, where the boss calls its army
	al_draw_line(cx, y1 - 3, cx, y1 + boss_bar_height + 3, al_map_rgb(255, 230, 150), 2);
	char text[32];
	snprintf(text, sizeof(text), "%d / %d", boss.get_HP(), boss.get_max_HP());
	draw_shadow_text(small, al_map_rgb(255, 255, 255), cx, y1 + (boss_bar_height - al_get_font_line_height(small)) / 2,
		ALLEGRO_ALIGN_CENTRE, text);
	return y1 + boss_bar_height + 10;
}

void
HUD::draw_boss_message() const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	const double cx = DC->window_width / 2.;
	const double y = DC->window_height * message_height;
	if(DC->spawner != nullptr && DC->spawner->get_boss_stage() == BossStage::WARNING) {
		ALLEGRO_FONT *large = FC->caviar_dreams[FontSize::LARGE];
		// blinks twice a second
		const double left = DC->spawner->warning_seconds_left();
		const bool bright = static_cast<int>(left * 4) % 2 == 0;
		draw_shadow_text(large, bright ? al_map_rgb(255, 60, 60) : al_map_rgb(190, 30, 30), cx, y,
			ALLEGRO_ALIGN_CENTRE, "The Skeleton King approaches!");
		char text[8];
		snprintf(text, sizeof(text), "%d", static_cast<int>(std::ceil(left)));
		draw_shadow_text(large, al_map_rgb(255, 255, 255), cx, y + al_get_font_line_height(large) + 6, ALLEGRO_ALIGN_CENTRE, text);
		return;
	}
	if(DC->boss == nullptr) return;
	const char *announcement = DC->boss->get_announcement();
	if(announcement != nullptr) {
		draw_shadow_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(255, 215, 120), cx, y, ALLEGRO_ALIGN_CENTRE, announcement);
	}
}

void
HUD::draw_exp_bar() const {
	using namespace HUDSetting;
	DataCenter *DC = DataCenter::get_instance();
	const Experience &xp = DC->hero->experience;
	const double w = DC->window_width;
	const double filled = w * xp.get_progress();
	al_draw_filled_rectangle(0, 0, w, exp_bar_height, al_premul_rgba(10, 15, 40, 210));
	al_draw_filled_rectangle(0, 0, filled, exp_bar_height, al_map_rgb(60, 140, 250));
	// lighter upper part for a little shine
	al_draw_filled_rectangle(0, 0, filled, exp_bar_height * 0.35, al_map_rgb(140, 200, 255));
	al_draw_line(0, exp_bar_height, w, exp_bar_height, al_map_rgb(0, 0, 0), 2);
	ALLEGRO_FONT *small = FontCenter::get_instance()->courier_new[FontSize::SMALL];
	char text[48];
	snprintf(text, sizeof(text), "LV %d   %d / %d EXP", xp.get_level(), xp.get_exp(), xp.get_needed());
	const double y = (exp_bar_height - al_get_font_line_height(small)) / 2;
	draw_shadow_text(small, al_map_rgb(255, 255, 255), w / 2, y, ALLEGRO_ALIGN_CENTRE, text);
}

void
HUD::draw_debug_info() const {
	DataCenter *DC = DataCenter::get_instance();
	ALLEGRO_FONT *small = FontCenter::get_instance()->courier_new[FontSize::SMALL];
	const Point hero_pos = DC->hero->get_position();
	const Point mouse_world = DC->camera->screen_to_world(DC->mouse);
	char text[160];
	snprintf(text, sizeof(text), "hero (%.0f, %.0f)  mouse (%.0f, %.0f)  enemies %d  projectiles %d  kills %d",
		hero_pos.x, hero_pos.y, mouse_world.x, mouse_world.y,
		static_cast<int>(DC->enemies.size()), static_cast<int>(DC->projectiles.size()), DC->kills);
	const double right = DC->window_width - HUDSetting::margin;
	const double line = al_get_font_line_height(small) + 4;
	draw_shadow_text(small, al_map_rgb(255, 255, 255), right, HUDSetting::top, ALLEGRO_ALIGN_RIGHT, text);
	const double t = DC->play_time;
	snprintf(text, sizeof(text), "difficulty: enemy HP x%.2f  new enemy every %.2f s  max %d alive",
		Spawner::HP_multiplier(t), Spawner::spawn_interval(t), Spawner::max_alive(t));
	draw_shadow_text(small, al_map_rgb(255, 255, 255), right, HUDSetting::top + line, ALLEGRO_ALIGN_RIGHT, text);
	snprintf(text, sizeof(text), "pickups %d  1-5: spawn goblin / mushroom / skeleton / flying eye / healer at the mouse  L: level up  U: charge ultimate",
		static_cast<int>(DC->pickups.size()));
	draw_shadow_text(small, al_map_rgb(255, 255, 255), right, HUDSetting::top + 2 * line, ALLEGRO_ALIGN_RIGHT, text);
}
