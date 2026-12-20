#ifndef FLOATINGTEXT_H_INCLUDED
#define FLOATINGTEXT_H_INCLUDED

#include "Effect.h"
#include "../shapes/Point.h"
#include <allegro5/allegro.h>
#include <string>

/**
 * @brief A word that floats up and fades out, e.g. the name of the potion the hero just drank.
 */
class FloatingText : public Effect
{
public:
	/**
	 * @param pos where the text starts (its center), in world coordinates.
	 */
	FloatingText(const Point &pos, const std::string &text, ALLEGRO_COLOR color);
	void update() override;
	void draw() const override;
	bool is_finished() const override;
private:
	Point pos;
	std::string text;
	ALLEGRO_COLOR color;
	int timer;
};

#endif
