#ifndef SPRITEEFFECT_H_INCLUDED
#define SPRITEEFFECT_H_INCLUDED

#include "Effect.h"
#include "../core/Animation.h"
#include "../shapes/Point.h"

/**
 * @brief Plays a sprite strip once at a fixed place, then disappears.
 */
class SpriteEffect : public Effect
{
public:
	/**
	 * @param animation a non-looping animation.
	 * @param pos center in world coordinates.
	 * @param scale size multiplier.
	 */
	SpriteEffect(const Animation &animation, const Point &pos, double scale);
	void update() override;
	void draw() const override;
	bool is_finished() const override;
private:
	Animation animation;
	Point pos;
	double scale;
};

#endif
