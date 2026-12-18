#include "SpriteEffect.h"

SpriteEffect::SpriteEffect(const Animation &animation, const Point &pos, double scale) :
	animation(animation), pos(pos), scale(scale) {
	this->animation.reset();
}

void
SpriteEffect::update() {
	animation.update();
}

void
SpriteEffect::draw() const {
	animation.draw(pos.x, pos.y, scale);
}

bool
SpriteEffect::is_finished() const {
	return animation.is_finished();
}
