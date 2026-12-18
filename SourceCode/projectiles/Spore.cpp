#include "Spore.h"
#include "../data/DataCenter.h"
#include "../effects/SpriteEffect.h"

// fixed settings
namespace SporeSetting {
	constexpr char fly_img_path[] = "./assets/image/enemy/mushroom/spore.png";
	constexpr char pop_img_path[] = "./assets/image/enemy/mushroom/spore_pop.png";
	constexpr int frame_size = 50;
	/**
	 * @brief The ball is about 10 sprite pixels wide.
	 */
	constexpr double draw_scale = 2;
	constexpr double radius = 9;
	constexpr double speed = 230;
	constexpr double range = 650;
}

Spore::Spore(const Point &pos, double angle, int damage) :
	Projectile(pos, angle, SporeSetting::speed, SporeSetting::range, damage, Faction::ENEMY, SporeSetting::radius, 0),
	animation(SporeSetting::fly_img_path, SporeSetting::frame_size, SporeSetting::frame_size, 6) {}

void
Spore::update() {
	Projectile::update();
	animation.update();
}

void
Spore::draw() {
	const Point p = get_position();
	animation.draw(p.x, p.y, SporeSetting::draw_scale);
	if(DataCenter::get_instance()->debug_mode) draw_hitbox();
}

void
Spore::on_destroy() {
	using namespace SporeSetting;
	const Animation pop(pop_img_path, frame_size, frame_size, 4, false);
	DataCenter::get_instance()->effects.push_back(new SpriteEffect(pop, get_position(), draw_scale));
}
