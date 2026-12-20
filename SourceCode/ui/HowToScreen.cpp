#include "HowToScreen.h"
#include "HUD.h"
#include "../data/DataCenter.h"
#include "../data/FontCenter.h"
#include "../data/ImageCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../enemies/SkeletonKing.h"
#include "../hero/Buff.h"
#include "../pickups/ExpGem.h"
#include "../pickups/Potion.h"
#include "../core/GameMath.h"
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <cmath>

// fixed settings
namespace HowToSetting {
	constexpr char background_img_path[] = "./assets/image/StartBackground.jpg";
	constexpr char heart_img_path[] = "./assets/image/love.png";
	constexpr int pages = 3;
	constexpr const char *tab_text[pages] = {"Controls & Goal", "Items & Ultimate", "Enemies"};
	constexpr double tab_y = 100, tab_w = 230, tab_h = 42, tab_gap = 16;
	constexpr double panel_x1 = 70, panel_x2 = 1210, panel_y1 = 160, panel_y2 = 640;
	constexpr double back_w = 150, back_h = 40, back_y = 662;
	constexpr int input_delay_frames = 12;
}

namespace {
	ALLEGRO_FONT *font(int size) { return FontCenter::get_instance()->caviar_dreams[size]; }

	/**
	 * @brief Headings, the selected tab and the "when" of each monster.
	 */
	ALLEGRO_COLOR gold() { return al_map_rgb(255, 210, 80); }

	double tab_x(int i) {
		using namespace HowToSetting;
		const double total = pages * tab_w + (pages - 1) * tab_gap;
		return DataCenter::get_instance()->window_width / 2. - total / 2 + i * (tab_w + tab_gap);
	}

	double back_x() {
		return DataCenter::get_instance()->window_width / 2. - HowToSetting::back_w / 2;
	}

	/**
	 * @brief A section heading in gold with a thin line under it.
	 */
	void heading(double x, double y, double w, const char *text) {
		al_draw_text(font(FontSize::MEDIUM), gold(), x, y, ALLEGRO_ALIGN_LEFT, text);
		const double line_y = y + al_get_font_line_height(font(FontSize::MEDIUM)) + 4;
		al_draw_line(x, line_y, x + w, line_y, al_map_rgb(110, 100, 70), 1);
	}

	/**
	 * @brief Text wrapped to max_width. Returns the y below it.
	 */
	double paragraph(double x, double y, double max_width, const char *text, ALLEGRO_COLOR color = al_map_rgb(230, 230, 230)) {
		ALLEGRO_FONT *f = font(FontSize::NORMAL);
		const double line = al_get_font_line_height(f) + 4;
		int lines = 0;
		// count the lines the text takes, then draw it
		struct Counter { int *n; };
		Counter counter{&lines};
		al_do_multiline_text(f, max_width, text, [](int, const char *, int, void *extra) {
			++*static_cast<Counter*>(extra)->n;
			return true;
		}, &counter);
		al_draw_multiline_text(f, color, x, y, max_width, line, ALLEGRO_ALIGN_LEFT, text);
		return y + lines * line;
	}

	/**
	 * @brief A key name in a small box, e.g. [ W A S D ]. Returns its width.
	 */
	double key_box(double x, double y, const char *key) {
		ALLEGRO_FONT *f = font(FontSize::NORMAL);
		const double w = al_get_text_width(f, key) + 18;
		const double h = al_get_font_line_height(f) + 8;
		al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 6, 6, al_map_rgb(60, 62, 80));
		al_draw_rounded_rectangle(x, y, x + w, y + h, 6, 6, al_map_rgb(150, 150, 170), 1.5);
		al_draw_text(f, al_map_rgb(255, 255, 255), x + 9, y + 4, ALLEGRO_ALIGN_LEFT, key);
		return w;
	}
}

int
HowToScreen::page_count() {
	return HowToSetting::pages;
}

void
HowToScreen::init() {
	const std::string root = "./assets/image/enemy/";
	goblin = Animation(root + "goblin/run.png", 150, 150, 6);
	mushroom = Animation(root + "mushroom/idle.png", 150, 150, 9);
	skeleton = Animation(root + "skeleton/walk.png", 150, 150, 8);
	eye = Animation(root + "flying_eye/flight.png", 150, 150, 6);
	king = Animation(root + "skeleton/idle.png", 150, 150, 12);
	healer = Animation(root + "mushroom/run.png", 150, 150, 6);
}

void
HowToScreen::open() {
	page = 0;
	input_delay = HowToSetting::input_delay_frames;
}

int
HowToScreen::tab_under_mouse() const {
	using namespace HowToSetting;
	const Point m = DataCenter::get_instance()->mouse;
	for(int i = 0; i < pages; ++i)
		if(m.x >= tab_x(i) && m.x <= tab_x(i) + tab_w && m.y >= tab_y && m.y <= tab_y + tab_h) return i;
	if(m.x >= back_x() && m.x <= back_x() + back_w && m.y >= back_y && m.y <= back_y + back_h) return pages;
	return -1;
}

bool
HowToScreen::update() {
	using namespace HowToSetting;
	DataCenter *DC = DataCenter::get_instance();
	SoundCenter *SC = SoundCenter::get_instance();
	++age;
	for(Animation *a : {&goblin, &mushroom, &skeleton, &eye, &king, &healer}) a->update();
	if(input_delay > 0) {
		--input_delay;
		return false;
	}
	const int before = page;
	if(DC->key_pressed(ALLEGRO_KEY_A) || DC->key_pressed(ALLEGRO_KEY_LEFT)) page = (page + pages - 1) % pages;
	if(DC->key_pressed(ALLEGRO_KEY_D) || DC->key_pressed(ALLEGRO_KEY_RIGHT)) page = (page + 1) % pages;
	const int clicked = DC->mouse_pressed(1) ? tab_under_mouse() : -1;
	if(clicked >= 0 && clicked < pages) page = clicked;
	if(page != before) SC->play_effect(Sounds::MENU_MOVE, 0.7f);
	const bool back = clicked == pages || DC->key_pressed(ALLEGRO_KEY_ESCAPE) || DC->key_pressed(ALLEGRO_KEY_ENTER)
		|| DC->key_pressed(ALLEGRO_KEY_PAD_ENTER) || DC->key_pressed(ALLEGRO_KEY_BACKSPACE);
	if(back) SC->play_effect(Sounds::MENU_SELECT, 0.8f);
	return back;
}

void
HowToScreen::draw_tabs() const {
	using namespace HowToSetting;
	const int hovered = tab_under_mouse();
	ALLEGRO_FONT *f = font(FontSize::NORMAL);
	for(int i = 0; i < pages; ++i) {
		const double x = tab_x(i);
		const bool on = (i == page);
		al_draw_filled_rounded_rectangle(x, tab_y, x + tab_w, tab_y + tab_h, 8, 8,
			on ? al_premul_rgba(60, 50, 25, 240) : al_premul_rgba(20, 24, 38, (hovered == i) ? 240 : 200));
		al_draw_rounded_rectangle(x, tab_y, x + tab_w, tab_y + tab_h, 8, 8, on ? gold() : al_map_rgb(90, 96, 120), on ? 3 : 2);
		al_draw_text(f, on ? al_map_rgb(255, 225, 130) : al_map_rgb(220, 220, 220), x + tab_w / 2,
			tab_y + (tab_h - al_get_font_line_height(f)) / 2, ALLEGRO_ALIGN_CENTRE, tab_text[i]);
	}
	const double bx = back_x();
	al_draw_filled_rounded_rectangle(bx, back_y, bx + back_w, back_y + back_h, 8, 8,
		al_premul_rgba(20, 24, 38, (hovered == pages) ? 245 : 210));
	al_draw_rounded_rectangle(bx, back_y, bx + back_w, back_y + back_h, 8, 8, al_map_rgb(150, 150, 170), 2);
	al_draw_text(f, al_map_rgb(240, 240, 240), bx + back_w / 2, back_y + (back_h - al_get_font_line_height(f)) / 2,
		ALLEGRO_ALIGN_CENTRE, "Back");
}

void
HowToScreen::draw_controls_page() const {
	using namespace HowToSetting;
	// left: controls, one key per row
	const double x = panel_x1 + 30, w = 560;
	heading(x, panel_y1 + 18, w, "Controls");
	struct Row { const char *key; const char *what; };
	const Row rows[] = {
		{"W A S D", "Move"},
		{"Mouse", "Aim"},
		{"F", "Switch between bow and sword"},
		{"Left click", "Bow: shoot (hold to keep shooting)   Sword: slash"},
		{"Right click", "Bow: aim - slower walk, faster arrows   Sword: block"},
		{"SPACE", "Ultimate skill, once it is charged"},
		{"1 / 2 / 3", "Choose an upgrade when you level up"},
		{"ESC", "Pause (R restart, Q main menu)"},
	};
	double y = panel_y1 + 66;
	ALLEGRO_FONT *f = font(FontSize::NORMAL);
	for(const Row &r : rows) {
		key_box(x, y, r.key);
		al_draw_text(f, al_map_rgb(230, 230, 230), x + 130, y + 4, ALLEGRO_ALIGN_LEFT, r.what);
		y += 44;
	}

	// right: how to win and lose, and the cheats for the demo
	const double rx = panel_x1 + 640, rw = panel_x2 - rx - 30;
	heading(rx, panel_y1 + 18, rw, "Goal");
	y = panel_y1 + 66;
	y = paragraph(rx, y, rw, "Survive until 5:00. Then the Skeleton King appears: defeat it to win.") + 10;
	y = paragraph(rx, y, rw, "A hit costs one heart (then you are safe for 1 s). Lose every heart and the run is over.") + 10;
	y = paragraph(rx, y, rw, "Monsters drop EXP gems. Each level up lets you choose 1 of 3 upgrades. Monsters keep coming faster and get tougher.") + 26;
	heading(rx, y, rw, "Cheats (for the demo)");
	y += 48;
	const Row cheats[] = {
		{"F1", "Invincible on / off"},
		{"F2", "Jump to 4:50 (the boss comes at 5:00)"},
		{"F3", "Debug view: L level up, U charge ultimate"},
	};
	for(const Row &r : cheats) {
		key_box(rx, y, r.key);
		al_draw_text(f, al_map_rgb(230, 230, 230), rx + 60, y + 4, ALLEGRO_ALIGN_LEFT, r.what);
		y += 42;
	}
}

void
HowToScreen::draw_items_page() const {
	using namespace HowToSetting;
	ALLEGRO_FONT *f = font(FontSize::NORMAL);
	const ALLEGRO_COLOR text = al_map_rgb(230, 230, 230);
	// left: things monsters drop
	const double x = panel_x1 + 30, w = 560, tx = x + 90;
	heading(x, panel_y1 + 18, w, "Items");
	double y = panel_y1 + 70;
	const double bob = 3 * std::sin(age * 0.08);
	ExpGem::draw_gem(x + 16, y + 20 + bob, 1);
	ExpGem::draw_gem(x + 40, y + 20 + bob, 2);
	ExpGem::draw_gem(x + 64, y + 20 + bob, 3);
	paragraph(tx, y, w - 90, "EXP gem: every monster drops one, worth 1 / 2 / 3. Gems fly to you when you come close.", text);
	y += 78;
	ALLEGRO_BITMAP *heart = ImageCenter::get_instance()->get(heart_img_path);
	al_draw_scaled_bitmap(heart, 0, 0, al_get_bitmap_width(heart), al_get_bitmap_height(heart), x + 22, y + 4 + bob, 36, 36, 0);
	paragraph(tx, y, w - 90, "Heart (5%): heals one heart. It waits while your hearts are full and vanishes after 15 s.", text);
	y += 78;
	al_draw_text(f, al_map_rgb(255, 255, 255), x, y, ALLEGRO_ALIGN_LEFT, "Potion (2%): drink it for one of these effects:");
	y += 40;
	for(int i = 0; i < BuffInfo::count; ++i) {
		const Buff b = static_cast<Buff>(i);
		Potion::draw_bottle(x + 40, y + 16 + bob, b, 1.2);
		char line[64];
		snprintf(line, sizeof(line), "%s:", BuffInfo::name(b));
		al_draw_text(f, BuffInfo::color(b), tx, y + 6, ALLEGRO_ALIGN_LEFT, line);
		snprintf(line, sizeof(line), "%s for %d s", BuffInfo::effect(b), BuffInfo::duration(b) / 60);
		al_draw_text(f, text, tx + 120, y + 6, ALLEGRO_ALIGN_LEFT, line);
		y += 52;
	}

	// right: the ultimate of each weapon
	const double rx = panel_x1 + 640, rw = panel_x2 - rx - 30, rtx = rx + 90;
	heading(rx, panel_y1 + 18, rw, "Ultimate");
	y = panel_y1 + 70;
	y = paragraph(rx, y, rw, "Every kill adds 1 charge (shown under your weapon). At 30, press SPACE. Your weapon decides the skill:", text) + 24;
	// Arrow Rain: a dashed circle with arrows coming down
	const double cx = rx + 40, cy = y + 34;
	al_draw_circle(cx, cy, 32, al_map_rgb(200, 230, 255), 2);
	for(int i = 0; i < 3; ++i) {
		const double ax = cx - 16 + i * 16;
		const double ay = cy - 14 + std::fmod(age * 1.5 + i * 11, 26);
		al_draw_line(ax, ay - 14, ax, ay, al_map_rgb(150, 100, 55), 2);
		al_draw_filled_triangle(ax - 4, ay, ax + 4, ay, ax, ay + 7, al_map_rgb(220, 220, 230));
	}
	al_draw_text(f, al_map_rgb(150, 220, 255), rtx, y, ALLEGRO_ALIGN_LEFT, "Bow - Arrow Rain");
	y = paragraph(rtx, y + 28, rw - 90, "For 3 s arrows rain on a wide circle at the mouse, hitting every monster inside. The circle follows the mouse.", text) + 34;
	// Whirlwind: two blades turning around a dot
	const double wy = y + 34;
	const double spin = age * 0.25;
	al_draw_filled_circle(cx, wy, 5, al_map_rgb(255, 255, 255));
	al_draw_arc(cx, wy, 30, spin, 1.2, al_map_rgb(255, 255, 255), 4);
	al_draw_arc(cx, wy, 30, spin + GameMath::PI, 1.2, al_map_rgb(255, 255, 255), 4);
	al_draw_text(f, al_map_rgb(150, 220, 255), rtx, y, ALLEGRO_ALIGN_LEFT, "Sword - Whirlwind");
	paragraph(rtx, y + 28, rw - 90, "Spin with the sword for 3 s, hitting and knocking back everything around you. Nothing can hurt you while you spin.", text);
}

void
HowToScreen::draw_enemies_page() const {
	using namespace HowToSetting;
	ALLEGRO_FONT *f = font(FontSize::NORMAL);
	ALLEGRO_FONT *name_font = font(FontSize::MEDIUM);
	const ALLEGRO_COLOR white = al_map_rgb(255, 255, 255);
	struct Row {
		const Animation *anim;
		double scale, dy;
		const char *name, *when, *text;
		ALLEGRO_COLOR tint;
	};
	const Row rows[] = {
		{&goblin, 1.1, 6, "Goblin", "from 0:00", "Fast and many. Runs at you and swings its blade. Shoot it from afar or knock it back with the sword.", white},
		{&mushroom, 1.1, 6, "Mushroom", "from 0:30", "Keeps its distance and spits spores, backing away when you come close. Dodge or block them.", white},
		{&skeleton, 1.1, 0, "Skeleton", "from 1:00", "Slow and tough. Raises its shield when arrows fly at its face: hit it from the side.", white},
		{&eye, 1.1, 2, "Flying Eye", "from 1:30", "Circles around you and charges a laser. Step aside when it glows, or block the beam.", white},
		{&healer, 1.1, 6, "Healer", "boss fight", "Walks to the Skeleton King and heals it by 5%. Stop it before it gets there!", al_map_rgba_f(0.45f, 1.0f, 0.55f, 1)},
	};
	const double x = panel_x1 + 30;
	double y = panel_y1 + 22;
	const double row_h = 70;
	for(const Row &r : rows) {
		al_draw_filled_ellipse(x + 60, y + 52, 22, 7, al_map_rgba(0, 0, 0, 70));
		r.anim->draw(x + 60, y + 30 + r.dy, r.scale, false, r.tint);
		al_draw_text(name_font, white, x + 130, y + 6, ALLEGRO_ALIGN_LEFT, r.name);
		al_draw_text(f, gold(), x + 130, y + 36, ALLEGRO_ALIGN_LEFT, r.when);
		paragraph(x + 300, y + 10, 480, r.text);
		y += row_h;
	}
	// the boss, larger, on the right
	const double bx = panel_x1 + 820;
	al_draw_line(bx - 20, panel_y1 + 20, bx - 20, panel_y2 - 20, al_map_rgb(90, 96, 120), 1);
	SkeletonKing::draw_portrait(king, Point{bx + 170, panel_y1 + 120}, 2.2, true);
	al_draw_text(name_font, al_map_rgb(235, 190, 255), bx, panel_y1 + 200, ALLEGRO_ALIGN_LEFT, "The Skeleton King");
	al_draw_text(f, gold(), bx, panel_y1 + 232, ALLEGRO_ALIGN_LEFT, "boss, at 5:00");
	paragraph(bx, panel_y1 + 262, panel_x2 - bx - 20,
		"Fires rings of dark orbs (block them), drops meteors on red circles (get out!) and slashes up close. "
		"At half HP it calls an army and healers, then gets angrier.");
}

void
HowToScreen::draw() const {
	using namespace HowToSetting;
	DataCenter *DC = DataCenter::get_instance();
	ALLEGRO_BITMAP *background = ImageCenter::get_instance()->get(background_img_path);
	const double w = DC->window_width, h = DC->window_height;
	al_draw_scaled_bitmap(background, 0, 0, al_get_bitmap_width(background), al_get_bitmap_height(background), 0, 0, w, h, 0);
	al_draw_filled_rectangle(0, 0, w, h, al_premul_rgba(0, 0, 0, 120));
	HUD::draw_shadow_text(font(FontSize::LARGE), al_map_rgb(255, 255, 255), w / 2, 36, ALLEGRO_ALIGN_CENTRE, "HOW TO PLAY");
	draw_tabs();
	al_draw_filled_rounded_rectangle(panel_x1, panel_y1, panel_x2, panel_y2, 12, 12, al_premul_rgba(20, 24, 38, 230));
	al_draw_rounded_rectangle(panel_x1, panel_y1, panel_x2, panel_y2, 12, 12, al_map_rgb(90, 96, 120), 2);
	switch(page) {
		case 0: draw_controls_page(); break;
		case 1: draw_items_page(); break;
		default: draw_enemies_page(); break;
	}
	HUD::draw_shadow_text(FontCenter::get_instance()->courier_new[FontSize::SMALL], al_map_rgb(220, 220, 220),
		panel_x2, back_y + 14, ALLEGRO_ALIGN_RIGHT, "A / D: switch page     ESC: back");
}
