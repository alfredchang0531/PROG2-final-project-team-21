#include "ResultScreen.h"
#include "HUD.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <cstdio>

// fixed settings
namespace ResultSetting {
	constexpr double title_y = 190;
	constexpr double subtitle_y = 245;
	constexpr double panel_top = 300, panel_bottom = 440;
	constexpr double panel_width = 620;
	constexpr double keys_y = 490;
}

void
ResultScreen::draw(bool victory, double play_time, int level, int kills) const {
	using namespace ResultSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	ALLEGRO_FONT *large = FC->caviar_dreams[FontSize::LARGE];
	ALLEGRO_FONT *normal = FC->caviar_dreams[FontSize::NORMAL];
	const double cx = DC->window_width / 2.;
	al_draw_filled_rectangle(0, 0, DC->window_width, DC->window_height, al_premul_rgba(0, 0, 0, 170));

	HUD::draw_shadow_text(large, victory ? al_map_rgb(255, 210, 80) : al_map_rgb(230, 50, 50), cx, title_y,
		ALLEGRO_ALIGN_CENTRE, victory ? "VICTORY" : "GAME OVER");
	HUD::draw_shadow_text(normal, al_map_rgb(220, 220, 220), cx, subtitle_y, ALLEGRO_ALIGN_CENTRE,
		victory ? "The Skeleton King has fallen." : "You fell to the horde.");

	// three numbers side by side in a dark box
	const double x1 = cx - panel_width / 2, x2 = cx + panel_width / 2;
	al_draw_filled_rounded_rectangle(x1, panel_top, x2, panel_bottom, 12, 12, al_premul_rgba(20, 24, 38, 230));
	al_draw_rounded_rectangle(x1, panel_top, x2, panel_bottom, 12, 12,
		victory ? al_map_rgb(200, 160, 60) : al_map_rgb(90, 96, 120), 2);
	char value[3][16];
	HUD::format_time(play_time, value[0], sizeof(value[0]));
	snprintf(value[1], sizeof(value[1]), "%d", level);
	snprintf(value[2], sizeof(value[2]), "%d", kills);
	const char *label[3] = {"Time", "Level", "Kills"};
	for(int i = 0; i < 3; ++i) {
		const double x = x1 + panel_width * (i + 0.5) / 3;
		al_draw_text(normal, al_map_rgb(170, 170, 180), x, panel_top + 26, ALLEGRO_ALIGN_CENTRE, label[i]);
		al_draw_text(large, al_map_rgb(255, 255, 255), x, panel_top + 62, ALLEGRO_ALIGN_CENTRE, value[i]);
	}

	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(255, 215, 80), cx, keys_y, ALLEGRO_ALIGN_CENTRE,
		"R  restart          Q  main menu");
}
