#pragma once

#include <SFML/Audio.hpp>
#include <map>
#include <vector>
#include <string>

class AssetManager;

enum class SoundEffect {
	walk1,
	bfire,
	damage_player,
	bhit1,
	flipbow
};

class SoundPlayer : private sf::NonCopyable {
public:
	explicit SoundPlayer(size_t poolSize = 32);

	void play(SoundEffect effect);
	void play(const std::string& path);

	// removeStoppedSounds теперь опционален и нужен только для редких случаев
	void removeStoppedSounds();

private:
	std::map<SoundEffect, const sf::SoundBuffer*> m_soundBuffers;
	std::vector<sf::Sound> m_pool;
	size_t m_nextIndex = 0;

	const sf::SoundBuffer* getBufferFor(SoundEffect effect);
};
