#include "OperationCenter.h"
#include "DataCenter.h"
#include "../hero/Hero.h"
#include "../core/Camera.h"
#include "../core/WorldMap.h"

/**
 * @details The hero moves first, then the camera follows the hero's new position.
 */
void OperationCenter::update() {
	DataCenter *DC = DataCenter::get_instance();
	if(DC->hero == nullptr) return;
	DC->hero->update();
	DC->camera->update(DC->hero->get_position());
}

/**
 * @details Called in world coordinates (Camera::apply). Things drawn later appear on top.
 */
void OperationCenter::draw() {
	DataCenter *DC = DataCenter::get_instance();
	if(DC->hero == nullptr) return;
	DC->world->draw(DC->camera->view());
	DC->hero->draw();
}
