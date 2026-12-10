#ifndef HERO_H_INCLUDED
#define HERO_H_INCLUDED
#include "Object.h"
#include<map>

enum class Herostate{
    LEFT, RIGHT, FRONT, BACK, HERO_STATE_NUM
};

class Hero : public Object{
public:
    void init();
    void update();
    void draw();

private:
    Herostate state = Herostate::FRONT;
    int step = 5;
    std::map<Herostate, std::string> gifPath;
};
#endif
