#include "Hero.h"


namespace HeroSetting {
	static constexpr char Hero_imgs_root_path[40] = {
		"./assets/gif/Hero/dragonite_"
	};
	static constexpr char dir_path_prefix[][10] = {
		"left", "right", "front", "back"
	};
}

void Hero::init() {
    int Hero_state_num = static_cast<int>(Herostate::HERO_MAX);
    
}

void Hero::update() {
    // Update the hero's position and state based on user input or game logic
    // This is a placeholder for the actual update logic
}

void Hero::draw() {

}