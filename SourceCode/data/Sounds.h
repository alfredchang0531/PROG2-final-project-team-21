#ifndef SOUNDS_H_INCLUDED
#define SOUNDS_H_INCLUDED

/**
 * @brief Paths of every sound file, so the classes that play the same sound share one name.
 * @details Arrow, growl and the music come with the course template. The other effects are our own,
 * synthesized by tools/make_sounds.py.
 */
namespace Sounds {
	constexpr char ARROW[] = "./assets/sound/Arrow.wav";
	constexpr char GROWL[] = "./assets/sound/growl.wav";
	constexpr char MUSIC[] = "./assets/sound/BackgroundMusic.ogg";
	constexpr char SWORD_SWING[] = "./assets/sound/sword_swing.wav";
	constexpr char HIT[] = "./assets/sound/hit.wav";
	constexpr char HURT[] = "./assets/sound/hurt.wav";
	constexpr char BLOCK[] = "./assets/sound/block.wav";
	constexpr char EXPLOSION[] = "./assets/sound/explosion.wav";
	constexpr char CAST[] = "./assets/sound/cast.wav";
	constexpr char PICKUP[] = "./assets/sound/pickup.wav";
	constexpr char HEAL[] = "./assets/sound/heal.wav";
	constexpr char POTION[] = "./assets/sound/potion.wav";
	constexpr char LEVEL_UP[] = "./assets/sound/level_up.wav";
	constexpr char ULTIMATE[] = "./assets/sound/ultimate.wav";
	constexpr char MENU_MOVE[] = "./assets/sound/menu_move.wav";
	constexpr char MENU_SELECT[] = "./assets/sound/menu_select.wav";
	constexpr char VICTORY[] = "./assets/sound/victory.wav";
	constexpr char GAME_OVER[] = "./assets/sound/game_over.wav";
}

#endif
