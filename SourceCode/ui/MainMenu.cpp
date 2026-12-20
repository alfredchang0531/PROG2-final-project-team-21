#include "MainMenu.h"
#include "HUD.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include "../data/ImageCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../enemies/SkeletonKing.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <cmath>

// fixed settings
namespace MainMenuSetting {
	constexpr char background_img_path[] = "./assets/image/StartBackground.jpg";
	constexpr int button_count = 3;
	constexpr const char *button_text[button_count] = {"Start Game", "How to Play", "Quit"};
	constexpr double left = 100;
	constexpr double title_y = 110;
	constexpr double button_top = 330, button_w = 330, button_h = 56, button_gap = 16;
	constexpr int input_delay_frames = 12;
}

void
MainMenu::init() {
	hero_idle = Animation("./assets/image/hero/right/idle.png", 48, 48, 10);
	king_idle = Animation("./assets/image/enemy/skeleton/idle.png", 150, 150, 12);
	goblin_run = Animation("./assets/image/enemy/goblin/run.png", 150, 150, 6);
	skeleton_walk = Animation("./assets/image/enemy/skeleton/idle.png", 150, 150, 10);
	mushroom_idle = Animation("./assets/image/enemy/mushroom/idle.png", 150, 150, 9);
	eye_flight = Animation("./assets/image/enemy/flying_eye/flight.png", 150, 150, 6);
}

void
MainMenu::open() {
	selected = 0;
	input_delay = MainMenuSetting::input_delay_frames;
	last_mouse = DataCenter::get_instance()->mouse;
}

int
MainMenu::button_under_mouse() const {
	using namespace MainMenuSetting;
	const Point m = DataCenter::get_instance()->mouse;
	for(int i = 0; i < button_count; ++i) {
		const double y = button_top + i * (button_h + button_gap);
		if(m.x >= left && m.x <= left + button_w && m.y >= y && m.y <= y + button_h) return i;
	}
	return -1;
}

MainMenu::Choice
MainMenu::update() {
	using namespace MainMenuSetting;
	DataCenter *DC = DataCenter::get_instance();
	SoundCenter *SC = SoundCenter::get_instance();
	++age;
	for(Animation *a : {&hero_idle, &king_idle, &goblin_run, &skeleton_walk, &mushroom_idle, &eye_flight}) a->update();
	if(input_delay > 0) {
		--input_delay;
		last_mouse = DC->mouse;
		return Choice::NONE;
	}
	const int before = selected;
	if(DC->key_pressed(ALLEGRO_KEY_W) || DC->key_pressed(ALLEGRO_KEY_UP)) selected = (selected + button_count - 1) % button_count;
	if(DC->key_pressed(ALLEGRO_KEY_S) || DC->key_pressed(ALLEGRO_KEY_DOWN)) selected = (selected + 1) % button_count;
	const int hovered = button_under_mouse();
	const bool mouse_moved = DC->mouse.x != last_mouse.x || DC->mouse.y != last_mouse.y;
	last_mouse = DC->mouse;
	if(hovered >= 0 && mouse_moved) selected = hovered;
	if(selected != before) SC->play_effect(Sounds::MENU_MOVE, 0.7f);

	const bool confirm = DC->key_pressed(ALLEGRO_KEY_ENTER) || DC->key_pressed(ALLEGRO_KEY_PAD_ENTER)
		|| DC->key_pressed(ALLEGRO_KEY_SPACE) || (DC->mouse_pressed(1) && hovered >= 0);
	if(!confirm) return Choice::NONE;
	if(DC->mouse_pressed(1) && hovered >= 0) selected = hovered;
	SC->play_effect(Sounds::MENU_SELECT, 0.8f);
	switch(selected) {
		case 0: return Choice::START;
		case 1: return Choice::HOW_TO;
		default: return Choice::QUIT;
	}
}

void
MainMenu::draw_scene() const {
	// the Skeleton King with its monsters on the right, the hero facing them
	SkeletonKing::draw_portrait(king_idle, Point{1050, 345}, 4.5, true);
	const ALLEGRO_COLOR white = al_map_rgb(255, 255, 255);
	auto shadow = [](double x, double y, double w) {
		al_draw_filled_ellipse(x, y, w, w * 0.32, al_map_rgba(0, 0, 0, 70));
	};
	// the monsters at about the size they have next to the hero in the game (they stand a little farther back)
	shadow(1200, 272, 30);
	eye_flight.draw(1200, 160 + 6 * std::sin(age * 0.06), 2.5, true, white);
	shadow(880, 598, 42);
	goblin_run.draw(880, 547, 2.8, true, white);
	shadow(1175, 622, 45);
	skeleton_walk.draw(1182, 562, 2.8, true, white);
	shadow(1025, 655, 40);
	mushroom_idle.draw(1025, 594, 2.8, true, white);
	shadow(720, 512, 34);
	hero_idle.draw(720, 435, 5, false, white);
}

void
MainMenu::draw_button(int i) const {
	using namespace MainMenuSetting;
	ALLEGRO_FONT *font = FontCenter::get_instance()->caviar_dreams[FontSize::MEDIUM];
	const double y = button_top + i * (button_h + button_gap);
	const bool on = (i == selected);
	// selected: brighter, gold edge, slightly pushed right, with a marker
	const double x = left + (on ? 10 : 0);
	al_draw_filled_rounded_rectangle(x, y, x + button_w, y + button_h, 10, 10,
		on ? al_premul_rgba(60, 50, 25, 235) : al_premul_rgba(20, 24, 38, 210));
	al_draw_rounded_rectangle(x, y, x + button_w, y + button_h, 10, 10,
		on ? al_map_rgb(255, 210, 80) : al_map_rgb(90, 96, 120), on ? 3 : 2);
	if(on) {
		const double my = y + button_h / 2;
		al_draw_filled_triangle(x + 18, my - 9, x + 18, my + 9, x + 32, my, al_map_rgb(255, 210, 80));
	}
	al_draw_text(font, on ? al_map_rgb(255, 225, 130) : al_map_rgb(230, 230, 230),
		x + 48, y + (button_h - al_get_font_line_height(font)) / 2, ALLEGRO_ALIGN_LEFT, button_text[i]);
}

void
MainMenu::draw(const char *title) const {
	using namespace MainMenuSetting;
	DataCenter *DC = DataCenter::get_instance();
	FontCenter *FC = FontCenter::get_instance();
	ALLEGRO_BITMAP *background = ImageCenter::get_instance()->get(background_img_path);
	const double w = DC->window_width, h = DC->window_height;
	al_draw_scaled_bitmap(background, 0, 0, al_get_bitmap_width(background), al_get_bitmap_height(background), 0, 0, w, h, 0);
	// darker toward the left, where the text is
	al_draw_filled_rectangle(0, 0, w, h, al_premul_rgba(0, 0, 0, 60));
	const int strips = 32;
	for(int i = 0; i < strips; ++i) {
		const double x1 = i * 640.0 / strips;
		al_draw_filled_rectangle(x1, 0, x1 + 640.0 / strips, h, al_premul_rgba(0, 0, 0, static_cast<int>(130 * (1 - static_cast<double>(i) / strips))));
	}
	draw_scene();

	// title and tagline
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::TITLE], al_map_rgb(255, 230, 150), left, title_y, ALLEGRO_ALIGN_LEFT, title);
	HUD::draw_shadow_text(FC->caviar_dreams[FontSize::MEDIUM], al_map_rgb(235, 235, 235), left + 4, title_y + 100,
		ALLEGRO_ALIGN_LEFT, "Survive the horde. Defeat the Skeleton King.");
	for(int i = 0; i < button_count; ++i) draw_button(i);

	ALLEGRO_FONT *small = FC->courier_new[FontSize::SMALL];
	HUD::draw_shadow_text(small, al_map_rgb(230, 230, 230), left, h - 50, ALLEGRO_ALIGN_LEFT,
		"W / S or mouse: choose     ENTER, SPACE or click: confirm");
	HUD::draw_shadow_text(small, al_map_rgb(230, 230, 230), w - 20, h - 30, ALLEGRO_ALIGN_RIGHT,
		"CSI2P Final Project - Team 21");
}
