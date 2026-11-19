#pragma once

#include <entities/entity.hpp>

class Tree : public Entity {
public:
	explicit Tree(
		SharedContext& context,
		const wchar_t* name,
		const std::string& texturePath,
		sf::FloatRect defaultArea = { 61.f, 118.f, 6.f, 6.f }
	) : Entity(context) {
		
		m_name = name;
			
		m_solidAreaWorldDefault = defaultArea;
		m_solidAreaWorld = defaultArea;
		sf::Texture& tex = AssetManager::getTexture(texturePath);
		m_staticSprite.setTexture(tex);

		m_type = EntityType::type_landscape;
		m_collision = true;
	}

	void setPosition(const sf::Vector2f& pos) override;
	void setPosition(float x, float y) override;
	void draw(sf::RenderTarget& target) const override;
	virtual ~Tree() = default;

private:
	// Спрайт живёт здесь, внутри Tree.
	// Пока жив объект Tree, адрес &m_staticSprite валиден для указателя в Entity.
	sf::Sprite m_staticSprite;
};
