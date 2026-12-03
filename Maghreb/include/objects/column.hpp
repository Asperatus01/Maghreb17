#pragma once

#include "entities/entity.hpp"
#include <string>

class Column : public Entity {
public:
	explicit Column(SharedContext& context) : Entity(context)
	{
		m_name = L"Колона";
		m_description = L"Колона";
		m_solidAreaWorld = { 0.f, 64.f, 32.f, 32.f };
		sf::Texture& tex = AssetManager::getTexture("res/objects/column/column.png");
		m_staticSprite.setTexture(tex);
		m_type = EntityType::type_architecture;
		m_collision = true;
	}

	void setPosition(const sf::Vector2f& pos) override;
	void setPosition(float x, float y) override;

	void draw(sf::RenderTarget& target) const override;

	virtual ~Column() = default;

private:
	// Спрайт живёт здесь, внутри Column.
	// Пока жив объект Column, адрес &m_staticSprite валиден.
	sf::Sprite m_staticSprite;
};

