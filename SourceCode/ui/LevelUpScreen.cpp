#include "LevelUpScreen.h"
#include "HUD.h"
#include "../upgrades/UpgradePool.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cstdio>

// fixed settings
namespace LevelUpSetting {
	constexpr int card_count = 3;
	constexpr double card_w = 300, card_h = 330, card_gap = 40;
	constexpr double card_top = 200;
	constexpr double padding = 18;
	/**
	 * @brief The card under the mouse is lifted by this many pixels.
	 */
	constexpr double hover_lift = 8;
	/**
	 * @brief Frames (about 0.4 s) before input counts.
	 */
	constexpr int input_delay = 25;
	/**
	 * @brief Frames the cards take to slide into place, and how far they slide per frame.
	 */
	constexpr int slide_frames = 12;
	constexpr double slide_step = 3;
}

ALLEGRO_COLOR
LevelUpScreen::group_color(UpgradeGroup group) {
	switch(group) {
		case UpgradeGroup::STAT: return al_map_rgb(240, 200, 80);
		case UpgradeGroup::BOW: return al_map_rgb(120, 215, 110);
		case UpgradeGroup::SWORD: return al_map_rgb(110, 170, 255);
	}
	return al_map_rgb(255, 255, 255);
}

void
LevelUpScreen::open(const UpgradePool &pool) {
	choices = pool.roll(LevelUpSetting::card_count);
	hovered = -1;
	input_delay = LevelUpSetting::input_delay;
	age = 0;
}

double
LevelUpScreen::card_x(int i) const {
	using namespace LevelUpSetting;
	const int n = static_cast<int>(choices.size());
	const double total = n * card_w + (n - 1) * card_gap;
	return DataCenter::get_instance()->window_width / 2. - total / 2 + i * (card_w + card_gap);
}

int
LevelUpScreen::card_under_mouse() const {
	using namespace LevelUpSetting;
	const Point m = DataCenter::get_instance()->mouse;
	for(int i = 0; i < static_cast<int>(choices.size()); ++i) {
		const double x = card_x(i);
		if(m.x >= x && m.x <= x + card_w && m.y >= card_top && m.y <= card_top + card_h) return i;
	}
	return -1;
}

int
LevelUpScreen::update() {
	DataCenter *DC = DataCenter::get_instance();
	++age;
	hovered = card_under_mouse();
	if(input_delay > 0) {
		--input_delay;
		return -1;
	}
	for(int i = 0; i < static_cast<int>(choices.size()); ++i) {
		if(DC->key_pressed(ALLEGRO_KEY_1 + i) || DC->key_pressed(ALLEGRO_KEY_PAD_1 + i)) return choices[i];
	}
	if(hovered >= 0 && DC->mouse_pressed(1)) return choices[hovered];
	return -1;
}

void
LevelUpScreen::draw(const UpgradePool &pool, int level) const {
	using namespace LevelUpSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	const double cx = DC->window_width / 2.;
	al_draw_filled_rectangle(0, 0, DC->window_width, DC->window_height, al_premul_rgba(0, 0, 0, 170));
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::LARGE], al_map_rgb(255, 215, 80), cx, 92, ALLEGRO_ALIGN_CENTRE, "LEVEL UP!");
	char text[64];
	snprintf(text, sizeof(text), "Level %d - choose an upgrade", level);
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(255, 255, 255), cx, 140, ALLEGRO_ALIGN_CENTRE, text);
	for(int i = 0; i < static_cast<int>(choices.size()); ++i) draw_card(pool, i);
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::NORMAL], al_map_rgb(200, 200, 200), cx, card_top + card_h + 40,
		ALLEGRO_ALIGN_CENTRE, "Click a card or press 1 - 3");
}

/**
 * @details From top to bottom: key and group, name, level ("NEW" or "Lv 2 -> 3"), description,
 * and one box per level the upgrade can reach (filled boxes are taken, the bright one is the level this card gives).
 */
void
LevelUpScreen::draw_card(const UpgradePool &pool, int i) const {
	using namespace LevelUpSetting;
	FontCenter *FC = FontCenter::get_instance();
	ALLEGRO_FONT *normal = FC->caviar_dreams[FontSize::NORMAL];
	const int index = choices[i];
	const Upgrade &up = pool.get(index);
	const int taken = pool.times_taken(index);
	const ALLEGRO_COLOR color = group_color(up.get_group());
	const bool hover = (i == hovered);

	const double slide = std::max(0, slide_frames - age) * slide_step;
	const double x1 = card_x(i), x2 = x1 + card_w;
	const double y1 = card_top + slide - (hover ? hover_lift : 0), y2 = y1 + card_h;
	const double mid = (x1 + x2) / 2;
	// body and border
	al_draw_filled_rounded_rectangle(x1, y1, x2, y2, 12, 12, hover ? al_map_rgb(48, 56, 82) : al_map_rgb(28, 32, 48));
	al_draw_rounded_rectangle(x1, y1, x2, y2, 12, 12, color, hover ? 5 : 3);

	// key hint and group
	char text[48];
	snprintf(text, sizeof(text), "[%d]", i + 1);
	al_draw_text(normal, al_map_rgb(170, 170, 170), x1 + padding, y1 + 14, ALLEGRO_ALIGN_LEFT, text);
	al_draw_text(normal, color, x2 - padding, y1 + 14, ALLEGRO_ALIGN_RIGHT, Upgrade::group_name(up.get_group()));

	// name: large if it fits
	ALLEGRO_FONT *name_font = FC->caviar_dreams[FontSize::LARGE];
	if(al_get_text_width(name_font, up.get_name()) > card_w - 2 * padding) name_font = FC->caviar_dreams[FontSize::MEDIUM];
	al_draw_text(name_font, al_map_rgb(255, 255, 255), mid, y1 + 56, ALLEGRO_ALIGN_CENTRE, up.get_name());

	// level
	if(taken == 0) snprintf(text, sizeof(text), "NEW");
	else snprintf(text, sizeof(text), "Lv %d  ->  %d", taken, taken + 1);
	al_draw_text(normal, taken == 0 ? al_map_rgb(255, 215, 80) : al_map_rgb(200, 200, 200), mid, y1 + 108, ALLEGRO_ALIGN_CENTRE, text);
	al_draw_line(x1 + padding, y1 + 142, x2 - padding, y1 + 142, al_map_rgb(70, 76, 100), 2);

	// description, wrapped to the card width
	al_draw_multiline_text(normal, al_map_rgb(225, 225, 225), mid, y1 + 160, card_w - 2 * padding,
		al_get_font_line_height(normal) + 6, ALLEGRO_ALIGN_CENTRE, up.get_description());

	// level boxes
	const int max_level = up.get_max_level();
	const double box = 14, gap = 8;
	const double row = max_level * box + (max_level - 1) * gap;
	for(int k = 0; k < max_level; ++k) {
		const double bx = mid - row / 2 + k * (box + gap);
		const double by = y2 - padding - box;
		if(k < taken) al_draw_filled_rectangle(bx, by, bx + box, by + box, al_map_rgb(150, 150, 150));
		else if(k == taken) al_draw_filled_rectangle(bx, by, bx + box, by + box, color);
		al_draw_rectangle(bx, by, bx + box, by + box, al_map_rgb(200, 200, 200), 1);
	}
}
