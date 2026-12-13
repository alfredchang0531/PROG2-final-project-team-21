#ifndef CAMERA_H_INCLUDED
#define CAMERA_H_INCLUDED

#include "../shapes/Point.h"
#include "../shapes/Rectangle.h"

/**
 * @brief The view into the world. It follows a target (the hero) and never shows anything outside the world.
 * @details World objects are stored in world coordinates. Before drawing them, call apply() so Allegro
 * shifts everything by the camera position; call reset() before drawing UI in screen coordinates.
 * The mouse position in DataCenter is in screen coordinates; use screen_to_world() to get where it points in the world.
 */
class Camera
{
public:
	/**
	 * @param world_w width of the world in pixels.
	 * @param world_h height of the world in pixels.
	 */
	Camera(double world_w, double world_h);
	/**
	 * @brief Move smoothly toward centering on target. Call once per frame.
	 */
	void update(const Point &target);
	/**
	 * @brief Center on target immediately (e.g. when a level starts).
	 */
	void snap_to(const Point &target);
	/**
	 * @brief Draw in world coordinates from now on.
	 */
	void apply() const;
	/**
	 * @brief Draw in screen coordinates from now on (for UI).
	 */
	void reset() const;
	Point screen_to_world(const Point &p) const;
	Point world_to_screen(const Point &p) const;
	/**
	 * @brief The part of the world that is visible on screen.
	 */
	Rectangle view() const;
private:
	/**
	 * @brief Limit a top-left camera position so the view stays inside the world.
	 */
	double clamp_x(double x) const;
	double clamp_y(double y) const;
	/**
	 * @brief Top-left corner of the view in world coordinates.
	 */
	double x, y;
	double world_w, world_h;
};

#endif
