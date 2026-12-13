#include "WorldMap.h"
#include "../data/ImageCenter.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>

// fixed settings
namespace WorldSetting {
	constexpr char ground_img_path[] = "./assets/image/StartBackground.jpg";
	/**
	 * @brief Region of the image used as one ground tile.
	 * @details Only the evenly lit middle of the image is used; its edges are darker.
	 */
	constexpr int tile_src_x = 160, tile_src_y = 90;
	constexpr int tile_w = 960, tile_h = 540;
	/**
	 * @brief Thickness of the dark band that marks the edge of the world.
	 */
	constexpr int border = 16;
}

WorldMap::WorldMap(int width, int height) : width(width), height(height) {
	ImageCenter *IC = ImageCenter::get_instance();
	ground = IC->get(WorldSetting::ground_img_path);
}

void
WorldMap::draw(const Rectangle &view) const {
	using namespace WorldSetting;
	// Only the tiles that overlap the screen are drawn.
	int first_col = std::max(0, static_cast<int>(view.x1) / tile_w);
	int first_row = std::max(0, static_cast<int>(view.y1) / tile_h);
	int last_col = std::min((width - 1) / tile_w, static_cast<int>(view.x2) / tile_w);
	int last_row = std::min((height - 1) / tile_h, static_cast<int>(view.y2) / tile_h);
	for(int row = first_row; row <= last_row; ++row) {
		for(int col = first_col; col <= last_col; ++col) {
			// Mirror every other tile so that touching edges are identical.
			int flags = 0;
			if(col % 2) flags |= ALLEGRO_FLIP_HORIZONTAL;
			if(row % 2) flags |= ALLEGRO_FLIP_VERTICAL;
			al_draw_bitmap_region(
				ground,
				tile_src_x, tile_src_y, tile_w, tile_h,
				col * tile_w, row * tile_h, flags);
		}
	}
	// world border
	const double half = border / 2.;
	al_draw_rectangle(half, half, width - half, height - half, al_map_rgba(0, 0, 0, 90), border);
}

Point
WorldMap::clamp(const Point &p, double margin) const {
	return Point{
		std::max(margin, std::min(p.x, width - margin)),
		std::max(margin, std::min(p.y, height - margin))
	};
}
