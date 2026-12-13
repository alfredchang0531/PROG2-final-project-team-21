#ifndef ANIMATION_H_INCLUDED
#define ANIMATION_H_INCLUDED

#include <allegro5/allegro.h>
#include <string>

/**
 * @brief Plays a sprite sheet: one image holding equally sized frames in a horizontal strip.
 * @details Both asset packs store each animation this way (hero: 48x48 per frame, monsters: 150x150 per frame).
 * The number of frames is the image width divided by the frame width, so strips of different lengths just work.
 * The animation advances once per update() call (once per game frame), so it stops while the game is paused.
 * The bitmap belongs to ImageCenter; copying an Animation is cheap and safe.
 */
class Animation
{
public:
	Animation() {}
	/**
	 * @param path image path of the strip.
	 * @param frame_w width of one frame in pixels.
	 * @param frame_h height of one frame in pixels.
	 * @param frame_time number of game frames each sprite frame is shown.
	 * @param loop whether to start over after the last frame. Otherwise the animation stays on its last frame.
	 */
	Animation(const std::string &path, int frame_w, int frame_h, int frame_time, bool loop = true);
	/**
	 * @brief Advance the animation by one game frame.
	 */
	void update();
	/**
	 * @brief Go back to the first frame.
	 */
	void reset();
	/**
	 * @brief Continue from the same frame as another animation (e.g. walking left -> walking up keeps the step).
	 */
	void sync(const Animation &other);
	/**
	 * @brief Draw the current frame with its center at (cx, cy).
	 * @param scale size multiplier. Integer values keep pixel art sharp.
	 * @param flip mirror horizontally (the monster sprites only face right).
	 * @param tint color multiplied with the image. White keeps the original colors.
	 */
	void draw(double cx, double cy, double scale = 1, bool flip = false,
		ALLEGRO_COLOR tint = al_map_rgb(255, 255, 255)) const;
	/**
	 * @brief Whether a non-looping animation has shown all of its frames.
	 */
	bool is_finished() const { return finished; }
	int get_frame() const { return frame; }
	int get_frame_count() const { return frame_count; }
	int get_frame_w() const { return frame_w; }
	int get_frame_h() const { return frame_h; }
private:
	ALLEGRO_BITMAP *sheet = nullptr;
	int frame_w = 0, frame_h = 0;
	int frame_count = 0;
	int frame_time = 1;
	bool loop = true;
	/**
	 * @brief Index of the frame being shown.
	 */
	int frame = 0;
	/**
	 * @brief Number of game frames the current frame has been shown.
	 */
	int counter = 0;
	bool finished = false;
};

#endif
