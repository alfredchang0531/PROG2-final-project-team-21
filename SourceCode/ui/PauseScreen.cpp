#include "PauseScreen.h"
#include "HUD.h"
#include "LevelUpScreen.h"
#include "../upgrades/UpgradePool.h"
#include "../hero/Hero.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <cmath>
#include <cstdio>
#include <cstring>

// fixed settings
namespace PauseSetting {
	constexpr double panel_top = 170, panel_bottom = 600;
	constexpr double panel_gap = 40;
	constexpr double left_panel_w = 440, right_panel_w = 380;
	constexpr double padding = 22;
	constexpr double row_height = 30;
	/**
	 * @brief The sword deals this many times the attack (see Sword).
	 */
	constexpr int sword_damage_factor = 2;
}

/**
 * @brief Dark rounded box with a title, used for both panels.
 */
static void
draw_panel(double x1, double y1, double x2, double y2, const char *title) {
	FontCenter *FC = FontCenter::get_instance();
	al_draw_filled_rounded_rectangle(x1, y1, x2, y2, 12, 12, al_premul_rgba(20, 24, 38, 230));
	al_draw_rounded_rectangle(x1, y1, x2, y2, 12, 12, al_map_rgb(90, 96, 120), 2);
	al_draw_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(255, 255, 255),
		x1 + PauseSetting::padding, y1 + 16, ALLEGRO_ALIGN_LEFT, title);
}

void
PauseScreen::draw(const UpgradePool &pool, const Hero &hero, double play_time) const {
	using namespace PauseSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	const double cx = DC->window_width / 2.;
	al_draw_filled_rectangle(0, 0, DC->window_width, DC->window_height, al_premul_rgba(0, 0, 0, 170));
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::LARGE], al_map_rgb(255, 255, 255), cx, 60, ALLEGRO_ALIGN_CENTRE, "GAME PAUSED");

	char time_text[16], text[96];
	HUD::format_time(play_time, time_text, sizeof(time_text));
	const Experience &xp = hero.experience;
	snprintf(text, sizeof(text), "Level %d     EXP %d / %d     Time %s     Kills %d",
		xp.get_level(), xp.get_exp(), xp.get_needed(), time_text, DC->kills);
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::NORMAL], al_map_rgb(220, 220, 220), cx, 115, ALLEGRO_ALIGN_CENTRE, text);

	const double total = left_panel_w + panel_gap + right_panel_w;
	const double left = cx - total / 2;
	draw_upgrade_list(pool, left, panel_top, left + left_panel_w, panel_bottom);
	draw_hero_numbers(hero, left + left_panel_w + panel_gap, panel_top, left + total, panel_bottom);

	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(255, 215, 80), cx, panel_bottom + 40, ALLEGRO_ALIGN_CENTRE,
		"ESC  resume          R  restart          Q  main menu");
}

void
PauseScreen::draw_upgrade_list(const UpgradePool &pool, double x1, double y1, double x2, double y2) const {
	using namespace PauseSetting;
	ALLEGRO_FONT *normal = FontCenter::get_instance()->caviar_dreams[FontSize::NORMAL];
	draw_panel(x1, y1, x2, y2, "Upgrades");
	const std::vector<int> &order = pool.get_taken_order();
	double y = y1 + 64;
	if(order.empty()) {
		al_draw_text(normal, al_map_rgb(160, 160, 160), x1 + padding, y, ALLEGRO_ALIGN_LEFT, "None yet - collect EXP gems to level up.");
		return;
	}
	char text[32];
	for(int index : order) {
		const Upgrade &up = pool.get(index);
		const ALLEGRO_COLOR color = LevelUpScreen::group_color(up.get_group());
		// colored square for the group, the name, and the level on the right
		const double mid = y + al_get_font_line_height(normal) / 2.;
		al_draw_filled_rectangle(x1 + padding, mid - 5, x1 + padding + 10, mid + 5, color);
		al_draw_text(normal, al_map_rgb(255, 255, 255), x1 + padding + 22, y, ALLEGRO_ALIGN_LEFT, up.get_name());
		if(up.get_max_level() == 1) snprintf(text, sizeof(text), "unlocked");
		else snprintf(text, sizeof(text), "Lv %d / %d", pool.times_taken(index), up.get_max_level());
		al_draw_text(normal, al_map_rgb(200, 200, 200), x2 - padding, y, ALLEGRO_ALIGN_RIGHT, text);
		y += row_height;
	}
}

void
PauseScreen::draw_hero_numbers(const Hero &hero, double x1, double y1, double x2, double y2) const {
	using namespace PauseSetting;
	ALLEGRO_FONT *normal = FontCenter::get_instance()->caviar_dreams[FontSize::NORMAL];
	draw_panel(x1, y1, x2, y2, "Hero");
	const HeroStats &s = hero.stats;
	constexpr int rows = 11;
	char value[rows][48];
	const char *label[rows] = {
		"Hearts", "Arrow damage", "Slash damage", "Attack speed", "Move speed",
		"Sword reach", "Arrows", "Arrow pierce", "Weapon", "Ultimate", "Potions"
	};
	snprintf(value[0], sizeof(value[0]), "%d / %d", hero.get_HP(), s.max_HP);
	// damage and speed as they are right now, with Fury / Haste (those rows take the potion's color)
	ALLEGRO_COLOR color[rows];
	for(ALLEGRO_COLOR &c : color) c = al_map_rgb(255, 255, 255);
	snprintf(value[1], sizeof(value[1]), "%d", hero.attack_damage());
	snprintf(value[2], sizeof(value[2]), "%d", hero.attack_damage() * sword_damage_factor);
	snprintf(value[3], sizeof(value[3]), "x%.2f", hero.attack_speed());
	if(hero.has_buff(Buff::FURY)) color[1] = color[2] = BuffInfo::color(Buff::FURY);
	if(hero.has_buff(Buff::HASTE)) color[3] = BuffInfo::color(Buff::HASTE);
	snprintf(value[4], sizeof(value[4]), "%.0f", s.move_speed);
	snprintf(value[5], sizeof(value[5]), "%.0f", s.melee_range);
	snprintf(value[6], sizeof(value[6]), "%d front, %d back", s.front_arrows, s.back_arrows);
	snprintf(value[7], sizeof(value[7]), "%d", s.arrow_pierce);
	snprintf(value[8], sizeof(value[8]), "%s", hero.get_weapon().get_name());
	if(hero.get_ultimate() != nullptr) snprintf(value[9], sizeof(value[9]), "%s", hero.get_ultimate()->get_name());
	else if(hero.ultimate_ready()) snprintf(value[9], sizeof(value[9]), "ready (SPACE)");
	else snprintf(value[9], sizeof(value[9]), "%d / %d kills", hero.get_ultimate_charge(), Hero::ultimate_cost());
	// active potions with their seconds left, e.g. "Haste 6s  Fury 3s"
	value[10][0] = '\0';
	for(int i = 0; i < BuffInfo::count; ++i) {
		const Buff b = static_cast<Buff>(i);
		const int left = hero.buff_frames_left(b);
		if(left == 0) continue;
		char part[24];
		snprintf(part, sizeof(part), "%s%s %ds", value[10][0] ? "  " : "", BuffInfo::name(b),
			static_cast<int>(std::ceil(left / DataCenter::get_instance()->FPS)));
		strncat(value[10], part, sizeof(value[10]) - strlen(value[10]) - 1);
	}
	if(value[10][0] == '\0') snprintf(value[10], sizeof(value[10]), "none");
	ALLEGRO_FONT *small = FontCenter::get_instance()->caviar_dreams[FontSize::SMALL];
	double y = y1 + 64;
	for(int i = 0; i < rows; ++i) {
		al_draw_text(normal, al_map_rgb(190, 190, 190), x1 + padding, y, ALLEGRO_ALIGN_LEFT, label[i]);
		// a value too long for the row (three potions at once) uses the small font
		const double room = (x2 - padding) - (x1 + padding + al_get_text_width(normal, label[i]) + 16);
		const bool fits = al_get_text_width(normal, value[i]) <= room;
		ALLEGRO_FONT *font = fits ? normal : small;
		const double dy = fits ? 0 : (al_get_font_line_height(normal) - al_get_font_line_height(small)) / 2.;
		al_draw_text(font, color[i], x2 - padding, y + dy, ALLEGRO_ALIGN_RIGHT, value[i]);
		y += row_height;
	}
}
