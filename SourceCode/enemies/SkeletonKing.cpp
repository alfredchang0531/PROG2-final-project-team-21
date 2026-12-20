#include "SkeletonKing.h"
#include "Spawner.h"
#include "../hero/Hero.h"
#include "../core/GameMath.h"
#include "../core/WorldMap.h"
#include "../data/DataCenter.h"
#include "../data/SoundCenter.h"
#include "../data/Sounds.h"
#include "../projectiles/DarkOrb.h"
#include "../projectiles/Meteor.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <vector>

// fixed settings
namespace SkeletonKingSetting {
	constexpr char img_root_path[] = "./assets/image/enemy/skeleton/";
	constexpr int frame_size = 150;
	/**
	 * @brief Twice the size of a normal skeleton.
	 */
	constexpr double draw_scale = 3;
	constexpr double radius = 40;
	// same body layout as the skeleton
	constexpr double sprite_offset_x = 5;
	constexpr double sprite_offset_y = 1;
	constexpr double foot_offset = 25;
	constexpr double body_top = 26;
	constexpr float tint[] = {0.8f, 0.62f, 1.0f};

	constexpr int HP = 6000;
	constexpr double speed = 55;
	constexpr int damage = 1;

	// ---- slash ----
	/**
	 * @brief The slash starts when the hero is this close...
	 */
	constexpr double attack_range = 150;
	/**
	 * @brief ... and hits everything this close inside the fan.
	 */
	constexpr double slash_reach = 180;
	constexpr double slash_half_angle_deg = 65;
	/**
	 * @brief The blade lands on frame 6 of 8; at 8 game frames per sprite frame the warning lasts 0.8 s.
	 */
	constexpr int hit_frame = 6;
	constexpr int attack_frame_time = 8;
	constexpr int attack_cooldown = 45;
	constexpr int slash_flash_frames = 12;
	constexpr int death_frame_time = 16;

	// ---- skills ----
	/**
	 * @brief Frames after appearing before the first skill.
	 */
	constexpr int first_skill_delay = 120;
	/**
	 * @brief Frames of walking between two skills (2.5 s, 1.67 s when enraged).
	 */
	constexpr int skill_cooldown = 150, enraged_skill_cooldown = 100;
	/**
	 * @brief Barrage: the first wave leaves on frame 20, then one every 25 frames.
	 * Waves take turns: a fan aimed at the hero, then a full ring.
	 */
	constexpr int barrage_first = 20, barrage_gap = 25;
	constexpr int barrage_waves = 3, enraged_barrage_waves = 4;
	constexpr int fan_count = 7, enraged_fan_count = 9;
	constexpr double fan_spread_deg = 11;
	constexpr int ring_count = 16, enraged_ring_count = 20;
	/**
	 * @brief The orbs come out of the chest, this far above the body center.
	 */
	constexpr double orb_height = 30;
	/**
	 * @brief Meteors: dropped on frame 15 of the 50-frame cast. One lands on the hero, the others around,
	 * at most meteor_scatter away and at least meteor_min_gap apart.
	 */
	constexpr int meteor_frames = 50, meteor_drop_frame = 15;
	constexpr int meteor_count = 4, enraged_meteor_count = 6;
	constexpr double meteor_scatter = 260, meteor_min_gap = 100;
	/**
	 * @brief Summon: a 1.5 s roar; the army appears halfway through it.
	 */
	constexpr int summon_frames = 90, summon_spawn_frame = 45;
	/**
	 * @brief The army stands in a ring this far around the hero. Every third one is a skeleton, the others goblins.
	 */
	constexpr int wave_size = 12;
	constexpr double wave_radius = 420;
	/**
	 * @brief The healers come 6 s after the army, from this far around the boss.
	 */
	constexpr int heal_wave_delay = 360;
	constexpr int heal_wave_size = 6;
	constexpr double healer_distance = 560;
	constexpr int announce_frames = 180;
	/**
	 * @brief Middle of the top of the skull in each frame of the strips, relative to the body center,
	 * in sprite pixels (sprite facing right). Measured from the images: the crown sits there.
	 * The cast uses the idle strip.
	 */
	struct Spot {
		double dx, dy;
	};
	constexpr Spot idle_head[] = {{5, -26}, {5, -25}, {5, -24}, {5, -25}};
	constexpr Spot walk_head[] = {{5, -26}, {5, -25}, {5, -25}, {5, -26}};
	constexpr Spot attack_head[] = {{5, -26}, {0, -27}, {-11, -30}, {-11, -30}, {-11, -30}, {-4, -30}, {17, -24}, {17, -24}};
	constexpr Spot roar_head[] = {{17, -21}, {13, -21}, {15, -21}, {17, -21}};
	/**
	 * @brief The crown covers this many sprite pixels of the skull's top.
	 */
	constexpr double crown_sink = 2;
}

/**
 * @brief The entry of a head table for an animation frame (the last one if the strip is longer than the table).
 */
template<int N> static SkeletonKingSetting::Spot
head_at(const SkeletonKingSetting::Spot (&table)[N], int frame) {
	return table[std::max(0, std::min(frame, N - 1))];
}

static void draw_crown(double cx, double base, double size);

SkeletonKing::SkeletonKing(const Point &pos) :
	Enemy(EnemyType::SKELETON_KING, pos, SkeletonKingSetting::radius),
	skill_cooldown(SkeletonKingSetting::first_skill_delay) {
	using namespace SkeletonKingSetting;
	const std::string root = img_root_path;
	HP = max_HP = SkeletonKingSetting::HP;
	speed = SkeletonKingSetting::speed;
	damage = SkeletonKingSetting::damage;
	attack_range = SkeletonKingSetting::attack_range;
	attack_reach = SkeletonKingSetting::slash_reach;
	hit_frame = SkeletonKingSetting::hit_frame;
	attack_cooldown = SkeletonKingSetting::attack_cooldown;
	draw_scale = SkeletonKingSetting::draw_scale;
	sprite_offset_x = SkeletonKingSetting::sprite_offset_x;
	sprite_offset_y = SkeletonKingSetting::sprite_offset_y;
	foot_offset = SkeletonKingSetting::foot_offset;
	body_top = SkeletonKingSetting::body_top;
	exp_value = 0;
	tint_r = tint[0];
	tint_g = tint[1];
	tint_b = tint[2];
	show_HP_bar = false;
	anim_idle = Animation(root + "idle.png", frame_size, frame_size, 12);
	anim_move = Animation(root + "walk.png", frame_size, frame_size, 12);
	anim_attack = Animation(root + "attack.png", frame_size, frame_size, attack_frame_time, false);
	anim_hurt = Animation(root + "hurt.png", frame_size, frame_size, 5, false);
	anim_death = Animation(root + "death.png", frame_size, frame_size, death_frame_time, false);
	anim_cast = Animation(root + "idle.png", frame_size, frame_size, 5);
	anim_roar = Animation(root + "shield.png", frame_size, frame_size, 6);
}

int
SkeletonKing::healer_count() {
	return SkeletonKingSetting::heal_wave_size;
}

bool
SkeletonKing::is_summoning() const {
	return get_state() == State::SKILL && skill == Skill::SUMMON;
}

const char*
SkeletonKing::get_announcement() const {
	return (announce_timer > 0) ? announcement : nullptr;
}

void
SkeletonKing::announce(const char *text) {
	announcement = text;
	announce_timer = SkeletonKingSetting::announce_frames;
}

void
SkeletonKing::update() {
	if(get_state() == State::CHASE && skill_cooldown > 0) --skill_cooldown;
	if(get_state() == State::ATTACK) ++slash_timer;
	if(slash_flash > 0) --slash_flash;
	if(announce_timer > 0) --announce_timer;
	if(heal_wave_timer > 0 && --heal_wave_timer == 0 && !is_dying()) summon_heal_wave();
	Enemy::update();
}

HitResult
SkeletonKing::take_damage(int damage, double angle, double knockback) {
	(void)knockback;
	if(is_summoning()) return HitResult::IGNORED;
	// Too heavy to be pushed or interrupted.
	return Enemy::take_damage(damage, angle, 0);
}

void
SkeletonKing::heal(int amount) {
	if(is_dying()) return;
	HP = std::min(max_HP, HP + amount);
}

// ---------------- slash ----------------

bool
SkeletonKing::should_attack(const Hero &hero) const {
	return Point::dist(get_position(), hero.get_position()) <= attack_range;
}

void
SkeletonKing::on_attack_start(const Hero &hero) {
	slash_angle = GameMath::angle_to(get_position(), hero.get_position());
	slash_timer = 0;
}

bool
SkeletonKing::in_slash_area(const Hero &hero) const {
	const Point p = get_position();
	const Point h = hero.get_position();
	const double d = Point::dist(p, h);
	const double r = hero.get_radius();
	if(d > SkeletonKingSetting::slash_reach + r) return false;
	if(d <= r) return true;
	// Widen the fan by the angle the hero's body covers, so touching the edge counts.
	const double allowed = GameMath::deg_to_rad(SkeletonKingSetting::slash_half_angle_deg) + std::asin(std::min(1.0, r / d));
	return std::abs(GameMath::angle_diff(GameMath::angle_to(p, h), slash_angle)) <= allowed;
}

void
SkeletonKing::on_attack_frame(Hero &hero) {
	slash_flash = SkeletonKingSetting::slash_flash_frames;
	if(in_slash_area(hero)) hero.take_hit(damage, get_position());
}

// ---------------- skills ----------------

bool
SkeletonKing::want_skill(const Hero &hero) {
	if(!summoned && HP * 2 <= max_HP) {
		skill = Skill::SUMMON;
		return true;
	}
	if(skill_cooldown > 0 || !on_screen(0)) return false;
	// A close hero gets the slash first.
	if(attack_ready() && should_attack(hero)) return false;
	skill = next_skill;
	next_skill = (skill == Skill::BARRAGE) ? Skill::METEORS : Skill::BARRAGE;
	return true;
}

void
SkeletonKing::on_skill_start() {
	skill_timer = 0;
	if(skill == Skill::SUMMON) {
		summoned = true;
		announce("The Skeleton King calls his army!");
		// the template's growl, slowed down into a deep roar
		SoundCenter::get_instance()->play_effect(Sounds::GROWL, 1, 0.6f);
	}
}

Animation&
SkeletonKing::skill_animation() {
	return (skill == Skill::SUMMON) ? anim_roar : anim_cast;
}

bool
SkeletonKing::update_skill(Hero &hero) {
	using namespace SkeletonKingSetting;
	++skill_timer;
	face_toward(hero.get_position());
	bool going = true;
	switch(skill) {
		case Skill::BARRAGE: {
			const int waves = summoned ? enraged_barrage_waves : barrage_waves;
			const int since = skill_timer - barrage_first;
			if(since >= 0 && since % barrage_gap == 0 && since / barrage_gap < waves) {
				const int wave = since / barrage_gap;
				SoundCenter::get_instance()->play_effect(Sounds::CAST, 0.5f);
				if(wave % 2 == 0) {
					fire_fan(GameMath::angle_to(orb_origin(), hero.get_position()), summoned ? enraged_fan_count : fan_count);
				} else {
					const int count = summoned ? enraged_ring_count : ring_count;
					fire_ring(count, GameMath::random_real(0, 2 * GameMath::PI / count));
				}
			}
			going = skill_timer < barrage_first + waves * barrage_gap;
			break;
		} case Skill::METEORS: {
			if(skill_timer == meteor_drop_frame) drop_meteors(hero);
			going = skill_timer < meteor_frames;
			break;
		} case Skill::SUMMON: {
			if(skill_timer == summon_spawn_frame) {
				summon_attack_wave(hero);
				heal_wave_timer = heal_wave_delay;
			}
			going = skill_timer < summon_frames;
			break;
		}
	}
	if(!going) skill_cooldown = summoned ? enraged_skill_cooldown : SkeletonKingSetting::skill_cooldown;
	return going;
}

Point
SkeletonKing::crown_position() const {
	using namespace SkeletonKingSetting;
	const Animation &a = current_animation();
	Spot head;
	if(&a == &anim_attack) head = head_at(attack_head, a.get_frame());
	else if(&a == &anim_roar) head = head_at(roar_head, a.get_frame());
	else if(&a == &anim_move) head = head_at(walk_head, a.get_frame());
	else head = head_at(idle_head, a.get_frame());
	const Point p = get_position();
	return Point{
		p.x + head.dx * draw_scale * (is_facing_left() ? -1 : 1),
		p.y + (head.dy + crown_sink) * draw_scale};
}

Point
SkeletonKing::orb_origin() const {
	const Point p = get_position();
	return Point{p.x, p.y - SkeletonKingSetting::orb_height};
}

void
SkeletonKing::fire_fan(double center_angle, int count) {
	const double spread = GameMath::deg_to_rad(SkeletonKingSetting::fan_spread_deg);
	DataCenter *DC = DataCenter::get_instance();
	for(int i = 0; i < count; ++i) {
		const double a = center_angle + (i - (count - 1) / 2.0) * spread;
		DC->projectiles.push_back(new DarkOrb(orb_origin(), a, damage));
	}
}

void
SkeletonKing::fire_ring(int count, double offset) {
	DataCenter *DC = DataCenter::get_instance();
	for(int i = 0; i < count; ++i) {
		const double a = offset + 2 * GameMath::PI * i / count;
		DC->projectiles.push_back(new DarkOrb(orb_origin(), a, damage));
	}
}

void
SkeletonKing::drop_meteors(const Hero &hero) {
	using namespace SkeletonKingSetting;
	DataCenter *DC = DataCenter::get_instance();
	const Point h = hero.get_position();
	const int count = summoned ? enraged_meteor_count : meteor_count;
	std::vector<Point> spots{h};
	// Random spots around the hero that do not overlap the others; give up after a few tries.
	for(int tries = 0; tries < 80 && static_cast<int>(spots.size()) < count; ++tries) {
		const double a = GameMath::random_real(0, 2 * GameMath::PI);
		const double d = GameMath::random_real(meteor_min_gap, meteor_scatter);
		const Point spot = DC->world->clamp(GameMath::offset(h, a, d), Meteor::blast_radius() / 2);
		bool apart = true;
		for(const Point &s : spots) apart = apart && Point::dist(s, spot) >= meteor_min_gap;
		if(apart) spots.push_back(spot);
	}
	for(const Point &s : spots) DC->projectiles.push_back(new Meteor(s, damage));
	SoundCenter::get_instance()->play_effect(Sounds::CAST, 0.6f, 0.75f);
}

void
SkeletonKing::summon_attack_wave(const Hero &hero) {
	using namespace SkeletonKingSetting;
	DataCenter *DC = DataCenter::get_instance();
	const double base = GameMath::random_real(0, 2 * GameMath::PI);
	for(int i = 0; i < wave_size; ++i) {
		const double a = base + 2 * GameMath::PI * i / wave_size;
		const Point spot = DC->world->clamp(GameMath::offset(hero.get_position(), a, wave_radius), 30);
		Spawner::spawn((i % 3 == 0) ? EnemyType::SKELETON : EnemyType::GOBLIN, spot);
	}
}

void
SkeletonKing::summon_heal_wave() {
	using namespace SkeletonKingSetting;
	DataCenter *DC = DataCenter::get_instance();
	const double base = GameMath::random_real(0, 2 * GameMath::PI);
	for(int i = 0; i < heal_wave_size; ++i) {
		const double a = base + 2 * GameMath::PI * i / heal_wave_size;
		Spawner::spawn(EnemyType::HEALER, DC->world->clamp(GameMath::offset(get_position(), a, healer_distance), 30));
	}
	announce("Healers! Stop them before they reach the King!");
}

// ---------------- drawing ----------------

void
SkeletonKing::draw_ground() {
	using namespace SkeletonKingSetting;
	const Point p = get_position();
	const double feet = p.y + foot_offset * draw_scale;
	const bool casting = get_state() == State::SKILL;
	// dark aura under the feet, brighter while casting
	const float pulse = 0.75f + 0.25f * static_cast<float>(std::sin(age * 0.12));
	const double rx = radius * (casting ? 2.1 : 1.7);
	al_draw_filled_ellipse(p.x, feet, rx, rx * 0.35, al_premul_rgba(90, 20, 140, static_cast<int>((casting ? 150 : 90) * pulse)));
	al_draw_ellipse(p.x, feet, rx, rx * 0.35, al_premul_rgba(190, 100, 255, static_cast<int>((casting ? 230 : 120) * pulse)), 2);
	// roaring: shock rings spreading out
	if(is_summoning()) {
		for(int i = 0; i < 3; ++i) {
			const double t = std::fmod(skill_timer / 30.0 + i / 3.0, 1.0);
			al_draw_ellipse(p.x, feet, radius * (1.5 + 5 * t), radius * (1.5 + 5 * t) * 0.35,
				al_map_rgba_f(0.75f * (1 - t), 0.4f * (1 - t), 1 * (1 - t), 1 - t), 4);
		}
	}
	const double half = GameMath::deg_to_rad(slash_half_angle_deg);
	// slash warning: the red fan fills up until the blade lands
	if(get_state() == State::ATTACK && !attack_hit_done()) {
		const double t = std::min(1.0, static_cast<double>(slash_timer) / (hit_frame * attack_frame_time));
		al_draw_filled_pieslice(p.x, p.y, slash_reach, slash_angle - half, 2 * half, al_premul_rgba(230, 30, 30, 50));
		al_draw_filled_pieslice(p.x, p.y, slash_reach * t, slash_angle - half, 2 * half, al_premul_rgba(255, 60, 40, 90));
		al_draw_arc(p.x, p.y, slash_reach, slash_angle - half, 2 * half, al_premul_rgba(255, 80, 60, 220), 3);
	}
	if(slash_flash > 0) {
		const float a = static_cast<float>(slash_flash) / slash_flash_frames;
		al_draw_filled_pieslice(p.x, p.y, slash_reach, slash_angle - half, 2 * half, al_map_rgba_f(a * 0.6f, a * 0.5f, a * 0.4f, a * 0.6f));
	}
}

void
SkeletonKing::draw_effects() const {
	// glow in front of the chest while casting a barrage or meteors
	if(get_state() == State::SKILL && skill != Skill::SUMMON) {
		const Point o = orb_origin();
		const double r = 14 + 4 * std::sin(age * 0.5);
		al_draw_filled_circle(o.x, o.y, r + 8, al_premul_rgba(160, 70, 255, 90));
		al_draw_filled_circle(o.x, o.y, r, al_premul_rgba(220, 170, 255, 200));
	}
	const Point crown = crown_position();
	draw_crown(crown.x, crown.y, 1);
}

/**
 * @brief Golden crown with three points and jewels. (cx, base) is the middle of its bottom edge;
 * size 1 fits the boss in the game.
 */
static void
draw_crown(double cx, double base, double size) {
	const double w = 12 * size, h = 7 * size, spike = 12 * size;
	const double line = 1.5 * size;
	const ALLEGRO_COLOR gold = al_map_rgb(245, 200, 60);
	const ALLEGRO_COLOR dark = al_map_rgb(130, 85, 15);
	for(int i = -1; i <= 1; ++i) {
		const double x = cx + i * w * 0.7;
		const double top = base - h - spike * (i == 0 ? 1.2 : 0.9);
		al_draw_filled_triangle(x - w * 0.35, base - h + size, x + w * 0.35, base - h + size, x, top, gold);
		al_draw_triangle(x - w * 0.35, base - h + size, x + w * 0.35, base - h + size, x, top, dark, line);
	}
	al_draw_filled_rectangle(cx - w, base - h, cx + w, base, gold);
	al_draw_rectangle(cx - w, base - h, cx + w, base, dark, line);
	al_draw_filled_circle(cx, base - h / 2, 2.5 * size, al_map_rgb(220, 30, 40));
	al_draw_filled_circle(cx - w * 0.6, base - h / 2, 2 * size, al_map_rgb(60, 120, 255));
	al_draw_filled_circle(cx + w * 0.6, base - h / 2, 2 * size, al_map_rgb(60, 120, 255));
}

void
SkeletonKing::draw_portrait(const Animation &idle, const Point &pos, double scale, bool face_left) {
	// The settings are spelled out: inside SkeletonKing, the bare names would mean the (non-static) members.
	namespace S = SkeletonKingSetting;
	const double side = face_left ? -1 : 1;
	const double r = S::radius * scale / S::draw_scale;
	al_draw_filled_ellipse(pos.x, pos.y + S::foot_offset * scale, r * 0.8, r * 0.3, al_map_rgba(0, 0, 0, 80));
	idle.draw(pos.x - S::sprite_offset_x * scale * side, pos.y - S::sprite_offset_y * scale, scale, face_left,
		al_map_rgba_f(S::tint[0], S::tint[1], S::tint[2], 1));
	const S::Spot head = head_at(S::idle_head, idle.get_frame());
	draw_crown(pos.x + head.dx * scale * side, pos.y + (head.dy + S::crown_sink) * scale, scale / S::draw_scale);
}
