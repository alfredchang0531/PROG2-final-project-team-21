#ifndef ULTIMATE_H_INCLUDED
#define ULTIMATE_H_INCLUDED

class Hero;

/**
 * @brief Base class of the hero's ultimate skills (SPACE, once 30 kills have charged it).
 * @details Each weapon makes its own ultimate (Weapon::create_ultimate): the bow an ArrowRain, the sword a Whirlwind.
 * The hero keeps the running skill and calls update() every frame until it is finished.
 * update() counts the time down and calls act(), which each skill overrides with what it does in that frame.
 * A skill may also stop the weapon from being used, make the hero invincible, or change the walking speed.
 */
class Ultimate
{
public:
	virtual ~Ultimate() {}
	/**
	 * @brief Name shown in the HUD.
	 */
	virtual const char *get_name() const = 0;
	/**
	 * @brief Run one frame of the skill.
	 */
	void update(Hero &hero);
	/**
	 * @brief Drawn over the characters (world coordinates). Default: nothing.
	 */
	virtual void draw(const Hero &hero) const { (void)hero; }
	/**
	 * @brief Drawn on the ground under the characters (world coordinates). Default: nothing.
	 */
	virtual void draw_ground(const Hero &hero) const { (void)hero; }
	/**
	 * @brief Whether the weapon cannot attack, block or be switched while the skill runs. Default: no.
	 */
	virtual bool locks_weapon() const { return false; }
	/**
	 * @brief Whether the hero ignores every hit while the skill runs. Default: no.
	 */
	virtual bool makes_invincible() const { return false; }
	/**
	 * @brief Multiplier for the hero's walking speed. Default: 1.
	 */
	virtual double move_speed_factor() const { return 1; }
	bool is_finished() const { return frames_left <= 0; }
	int get_frames_left() const { return frames_left; }
	int get_duration() const { return duration; }
protected:
	/**
	 * @param duration length of the skill in frames.
	 */
	Ultimate(int duration);
	/**
	 * @brief What the skill does in one frame.
	 * @param elapsed frames since the skill started (0 in its first frame).
	 */
	virtual void act(Hero &hero, int elapsed) = 0;
private:
	int duration;
	int frames_left;
};

#endif
