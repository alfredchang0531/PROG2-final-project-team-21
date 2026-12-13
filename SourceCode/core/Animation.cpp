#include "Animation.h"
#include "../data/ImageCenter.h"
#include "../Utils.h"
#include <cmath>

Animation::Animation(const std::string &path, int frame_w, int frame_h, int frame_time, bool loop) :
	frame_w(frame_w), frame_h(frame_h), frame_time(frame_time), loop(loop) {
	ImageCenter *IC = ImageCenter::get_instance();
	sheet = IC->get(path);
	frame_count = al_get_bitmap_width(sheet) / frame_w;
	GAME_ASSERT(frame_count > 0, "sprite sheet %s is narrower than one frame.", path.c_str());
	GAME_ASSERT(frame_time > 0, "frame_time of %s must be positive.", path.c_str());
}

void
Animation::update() {
	if(finished || frame_count == 0) return;
	if(++counter < frame_time) return;
	counter = 0;
	if(frame + 1 < frame_count) ++frame;
	else if(loop) frame = 0;
	else finished = true;
}

void
Animation::reset() {
	frame = 0;
	counter = 0;
	finished = false;
}

void
Animation::sync(const Animation &other) {
	// Strips of the same action have the same length in this asset pack, but stay safe if they do not.
	frame = (frame_count > 0) ? other.frame % frame_count : 0;
	counter = other.counter;
	finished = other.finished;
}

void
Animation::draw(double cx, double cy, double scale, bool flip, ALLEGRO_COLOR tint) const {
	if(sheet == nullptr) return;
	// Round the destination so pixel art does not shimmer when it moves by fractions of a pixel.
	al_draw_tinted_scaled_rotated_bitmap_region(
		sheet,
		frame * frame_w, 0, frame_w, frame_h,
		tint,
		frame_w / 2., frame_h / 2.,
		std::round(cx), std::round(cy),
		scale, scale, 0,
		flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
}
