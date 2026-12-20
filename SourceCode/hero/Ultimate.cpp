#include "Ultimate.h"

Ultimate::Ultimate(int duration) : duration(duration), frames_left(duration) {}

void
Ultimate::update(Hero &hero) {
	if(frames_left <= 0) return;
	act(hero, duration - frames_left);
	--frames_left;
}
