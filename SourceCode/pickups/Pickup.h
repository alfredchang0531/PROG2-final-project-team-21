#ifndef PICKUP_H_INCLUDED
#define PICKUP_H_INCLUDED

#include "../Object.h"
#include "../shapes/Point.h"

class Hero;

/**
 * @brief Base class of everything enemies drop that the hero can pick up (EXP gems, hearts).
 * @details A pickup lies on the ground until the hero comes close. Then it flies to the hero, faster and faster,
 * and is collected on touch. Child classes decide what collecting does (on_collect), whether the hero
 * wants it right now (wanted_by), whether it disappears after a while (lifetime), and how it looks (draw).
 * Pickups live in DataCenter::pickups; OperationCenter updates them and deletes them once finished.
 */
class Pickup : public Object
{
public:
	/**
	 * @param pos position in world coordinates.
	 * @param radius touching distance, added to the hero's hit box radius.
	 */
	Pickup(const Point &pos, double radius);
	virtual ~Pickup() {}
	/**
	 * @brief Called once per frame: wait, fly to the hero once close, and get collected on touch.
	 */
	void update();
	/**
	 * @brief Whether the pickup was collected or has disappeared, so it can be deleted.
	 */
	bool is_finished() const { return finished; }
	/**
	 * @brief Whether the pickup is flying to the hero.
	 */
	bool is_attracted() const { return attracted; }
	Point get_position() const;
protected:
	/**
	 * @brief What the pickup does to the hero (add EXP, heal...).
	 */
	virtual void on_collect(Hero &hero) = 0;
	/**
	 * @brief Whether the hero can take the pickup now. An unwanted pickup stays where it is. Default: always.
	 */
	virtual bool wanted_by(const Hero &hero) const { (void)hero; return true; }
	/**
	 * @brief Frames before the pickup disappears by itself, or -1 to stay forever. Default: forever.
	 */
	virtual int lifetime() const { return -1; }
	/**
	 * @brief Vertical offset for drawing, so pickups bob up and down.
	 */
	double bob() const;
	/**
	 * @brief Whether to draw the pickup this frame: it blinks during its last seconds.
	 */
	bool visible() const;
	/**
	 * @brief Frames since the pickup was dropped.
	 */
	int age = 0;
private:
	bool attracted = false;
	bool finished = false;
	/**
	 * @brief Flying speed toward the hero, in pixels per second.
	 */
	double speed = 0;
	/**
	 * @brief Random start of the bobbing, so pickups do not all move together.
	 */
	double bob_phase;
};

#endif
