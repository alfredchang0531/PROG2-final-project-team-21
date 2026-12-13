#ifndef WORLDMAP_H_INCLUDED
#define WORLDMAP_H_INCLUDED

#include <allegro5/allegro.h>
#include "../shapes/Point.h"
#include "../shapes/Rectangle.h"

/**
 * @brief The playing field: a bounded rectangle of grass larger than the screen.
 * @details The ground is made of tiles cut from the grass background. Neighbouring tiles are mirrored,
 * so their edges always match and no seams show.
 */
class WorldMap
{
public:
	WorldMap(int width, int height);
	/**
	 * @brief Draw the ground tiles that overlap the visible region, plus the world border.
	 * @param view visible region in world coordinates (Camera::view()).
	 */
	void draw(const Rectangle &view) const;
	/**
	 * @brief Move p inside the world, keeping at least margin pixels from every edge.
	 */
	Point clamp(const Point &p, double margin) const;
	int get_width() const { return width; }
	int get_height() const { return height; }
private:
	int width, height;
	ALLEGRO_BITMAP *ground;
};

#endif
