#include "Buff.h"

// fixed settings
namespace BuffSetting {
	constexpr const char *name[] = {"Haste", "Invincible", "Fury"};
	constexpr const char *effect[] = {"Attack speed x2", "No damage", "Attack x2"};
	/**
	 * @brief 10 s, 5 s, 10 s.
	 */
	constexpr int duration[] = {600, 300, 600};
	/**
	 * @brief Cyan, gold, red.
	 */
	constexpr unsigned char color[][3] = {{80, 210, 255}, {255, 205, 50}, {240, 60, 50}};
	static_assert(sizeof(name) / sizeof(name[0]) == BuffInfo::count, "one name per Buff");
	static_assert(sizeof(effect) / sizeof(effect[0]) == BuffInfo::count, "one effect per Buff");
	static_assert(sizeof(duration) / sizeof(duration[0]) == BuffInfo::count, "one duration per Buff");
	static_assert(sizeof(color) / sizeof(color[0]) == BuffInfo::count, "one color per Buff");
}

const char *
BuffInfo::name(Buff buff) {
	return BuffSetting::name[static_cast<int>(buff)];
}

const char *
BuffInfo::effect(Buff buff) {
	return BuffSetting::effect[static_cast<int>(buff)];
}

int
BuffInfo::duration(Buff buff) {
	return BuffSetting::duration[static_cast<int>(buff)];
}

ALLEGRO_COLOR
BuffInfo::color(Buff buff) {
	const unsigned char *c = BuffSetting::color[static_cast<int>(buff)];
	return al_map_rgb(c[0], c[1], c[2]);
}
