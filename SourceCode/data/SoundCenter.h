#ifndef SOUNDCENTER_H_INCLUDED
#define SOUNDCENTER_H_INCLUDED

#include <map>
#include <utility>
#include <string>
#include <vector>
#include <allegro5/allegro_audio.h>

/**
 * @brief Stores and manages audio samples and instances.
 * @details All data related to basic allegro audio (ALLEGRO_SAMPLE and ALLEGRO_SAMPLE_INSTANCE) are all managed by SoundCenter.
 * If any sample instance has finished playing, the sample instance will be destroyed via update function.
 */
class SoundCenter
{
public:
	static SoundCenter *get_instance() {
		static SoundCenter SC;
		return &SC;
	}
	~SoundCenter();
	bool init();
	/**
	 * @brief Destroy every sample and sound instance now (the game calls it before it uninstalls audio).
	 */
	void shutdown();
	void update();
	bool erase_sample(const std::string &path);
	/**
	 * @param gain volume (1 = as recorded).
	 * @param speed playback speed; below 1 also lowers the pitch (a slowed-down growl is the boss's roar).
	 */
	ALLEGRO_SAMPLE_INSTANCE *play(const std::string &path, ALLEGRO_PLAYMODE mode, float gain = 1, float speed = 1);
	/**
	 * @brief Play a sound effect once, unless the same file started less than min_gap seconds ago.
	 * @details Sounds that can fire many times per frame (hits, gem pickups) pass a small gap,
	 * so a crowd of enemies gives one clear sound instead of a deafening pile.
	 * @return Whether the sound was played.
	 */
	bool play_effect(const std::string &path, float gain = 1, float speed = 1, double min_gap = 0);
	bool is_playing(const ALLEGRO_SAMPLE_INSTANCE *const inst);
	void toggle_playing(ALLEGRO_SAMPLE_INSTANCE *inst);
private:
	SoundCenter();
	/**
	 * @brief This map container stores all audio data managed by SoundCenter.
	 * @details Key object of the map is audio path, and the respective value objects are ALLEGRO_SAMPLE* and a list of ALLEGRO_SAMPLE_INSTANCE*. The ALLEGRO_SAMPLE* represents the corresponding audio sample, and the list of ALLEGRO_SAMPLE_INSTANCE* represent all playing samples.
	 * Once the sample (ALLEGRO_SAMPLE*) is created, the sample will not be destroyed until the game process ends.
	 */
	std::map<std::string, std::pair<ALLEGRO_SAMPLE*, std::vector<ALLEGRO_SAMPLE_INSTANCE*>>> samples;
	/**
	 * @brief Time (al_get_time) each sound effect was last started, for play_effect's min_gap.
	 */
	std::map<std::string, double> last_played;
	/**
	 * @brief Sound update period.
	 */
	int update_period;
};

#endif
