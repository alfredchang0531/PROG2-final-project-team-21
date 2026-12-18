#ifndef SPARK_H_INCLUDED
#define SPARK_H_INCLUDED

#include "Effect.h"
#include "../shapes/Point.h"

/**
 * @brief A burst of short white lines, shown when an attack is blocked by a shield.
 */
class Spark : public Effect
{
public:
	/**
	 * @param pos center in world coordinates.
	 * @param angle the lines fly out around this direction (radians).
	 */
	Spark(const Point &pos, double angle);
	void update() override;
	void draw() const override;
	bool is_finished() const override;
private:
	Point pos;
	double angle;
	int timer;
};

#endif
