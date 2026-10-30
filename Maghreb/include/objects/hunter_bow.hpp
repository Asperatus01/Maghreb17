// entities/hunter_bow.hpp
#pragma once
#include "bow.hpp"

class HunterBow : public Bow {
private:
	//ANIMATION
	sf::Texture m_texture, m_strokeTexture, m_redTexture, m_primaryTexture;
	sf::Sprite m_primarySprite, m_redSprite, m_outputSprite;
	sf::Sprite m_firstFrame, m_secondFrame, m_lastFrame;
	sf::Sprite m_strokeSprite; // Подсветка предметов

	std::vector<sf::Sprite> m_spriteVect;
	SharedContext& m_context;
	// Анимация выпадения предметов
	sf::Sprite m_sprite;
	Animator m_animator;

public:
	HunterBow(SharedContext& context);
	~HunterBow();
		
	void update(sf::Time const dt) override;

	void draw(sf::RenderTarget& target) const override;
};

