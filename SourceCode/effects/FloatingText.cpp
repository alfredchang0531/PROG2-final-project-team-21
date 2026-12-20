#include "FloatingText.h"
#include "../data/FontCenter.h"
#include <allegro5/allegro_font.h>

// fixed settings
namespace FloatingTextSetting {
	constexpr int life_frames = 70;
	constexpr double rise = 40;
	/**
	 * @brief The text fades out during its last frames.
	 */
	constexpr int fade_frames = 25;
}

FloatingText::FloatingText(const Point &pos, const std::string &text, ALLEGRO_COLOR color) :
	pos(pos), text(text), color(color), timer(FloatingTextSetting::life_frames) {}

void
FloatingText::update() {
	if(timer > 0) --timer;
}

bool
FloatingText::is_finished() const {
	return timer <= 0;
}

void
FloatingText::draw() const {
	using namespace FloatingTextSetting;
	ALLEGRO_FONT *font = FontCenter::get_instance()->caviar_dreams[FontSize::MEDIUM];
	if(font == nullptr) return;
	const double t = 1 - static_cast<double>(timer) / life_frames;
	// rises fast at first, then slows down
	const double y = pos.y - rise * (1 - (1 - t) * (1 - t)) - al_get_font_line_height(font) / 2.;
	const float a = (timer < fade_frames) ? static_cast<float>(timer) / fade_frames : 1;
	al_draw_text(font, al_map_rgba_f(0, 0, 0, a), pos.x + 2, y + 2, ALLEGRO_ALIGN_CENTRE, text.c_str());
	al_draw_text(font, al_map_rgba_f(color.r * a, color.g * a, color.b * a, a), pos.x, y, ALLEGRO_ALIGN_CENTRE, text.c_str());
}
