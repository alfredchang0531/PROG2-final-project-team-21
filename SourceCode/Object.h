#ifndef OBJECT_H_INCLUDED
#define OBJECT_H_INCLUDED

#include "shapes/Shape.h"
#include <memory>

class Object
{
public:
	Object() {}
	virtual ~Object() {}
public:
	// pure function for drawing the object
	virtual void draw() = 0;
	/**
	 * @brief Things that lie on the ground under the object (warning circles, aim fans).
	 * @details Drawn before every character, so characters walk over it. Default: nothing.
	 */
	virtual void draw_ground() {}
public:
	std::unique_ptr<Shape> shape;
};

#endif
