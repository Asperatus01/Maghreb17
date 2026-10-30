#include "sound/sound_player.hpp"
#include "main/asset_manager.hpp"
#include <algorithm>
#include <iostream>

SoundPlayer::SoundPlayer(size_t poolSize) {
	m_pool.reserve(poolSize);
	for (size_t i = 0; i < poolSize; ++i) {
		m_pool.emplace_back();
	}

	// »нициализаци€ мапы буферов (лениво: при первом play)
	// ћожно вообще не заполн€ть здесь, а делать это в getBufferFor
}

const sf::SoundBuffer* SoundPlayer::getBufferFor(SoundEffect effect){
	auto it = m_soundBuffers.find(effect);
	if (it != m_soundBuffers.end() && it->second) {
		return it->second;
	}

	const char* path = nullptr;
	switch (effect) {
	case SoundEffect::walk1:       path = "res/sound/player/walk1.wav"; break;
	case SoundEffect::bfire:        path = "res/sound/player/bfire.wav"; break;
	case SoundEffect::damage_player: path = "res/sound/player/damage_player.wav"; break;
	case SoundEffect::bhit1:        path = "res/sound/player/bhit1.wav"; break;
	case SoundEffect::flipbow:      path = "res/sound/items/flipbow.wav"; break;
	default: return nullptr;
	}

	try {
		const sf::SoundBuffer& bufferRef = AssetManager::getSoundBuffer(path);
		// ¬ставл€ем через insert/emplace, без operator[]
		m_soundBuffers.emplace(effect, &bufferRef);
		return &bufferRef;
	}
	catch (const std::exception& e) {
		std::cerr << "[Sound] Failed to load effect " << static_cast<int>(effect) << ": " << e.what() << "\n";
		return nullptr;
	}
}

void SoundPlayer::play(SoundEffect effect) {
	const sf::SoundBuffer* buffer = getBufferFor(effect);
	if (!buffer) return;

	sf::Sound& sound = m_pool[m_nextIndex];
	sound.setBuffer(*buffer);
	sound.play();

	m_nextIndex++;
	if (m_nextIndex >= m_pool.size()) {
		m_nextIndex = 0; // зацикливаем: перезаписываем старые звуки
	}
}

void SoundPlayer::play(const std::string& path) {
	try {
		const sf::SoundBuffer& bufferRef = AssetManager::getSoundBuffer(path);
		const sf::SoundBuffer* buffer = &bufferRef;

		sf::Sound& sound = m_pool[m_nextIndex];
		sound.setBuffer(*buffer);
		sound.play();

		m_nextIndex++;
		if (m_nextIndex >= m_pool.size()) {
			m_nextIndex = 0;
		}
	}
	catch (const std::exception& e) {
		std::cerr << "[Sound] Failed to play from path: " << path << " - " << e.what() << "\n";
	}
}

void SoundPlayer::removeStoppedSounds() {
	// ќставл€ем только если реально нужно (например, дл€ длинных звуков)
	auto newEnd = std::remove_if(m_pool.begin(), m_pool.end(),
		[](const sf::Sound& s) { return s.getStatus() == sf::Sound::Stopped; });
	m_pool.erase(newEnd, m_pool.end());
	m_nextIndex = 0;
}
