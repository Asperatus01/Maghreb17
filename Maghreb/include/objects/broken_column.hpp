#pragma once

#include "entities/entity.hpp"
#include <string>

class BrokenColumn : public Entity {
public:
	explicit BrokenColumn(SharedContext& context) : Entity(context)
	{
		m_name = L"Сломанная колона";
		m_description = L"Сломанная колона";

		m_solidAreaWorld = { 0.f, 64.f, 32.f, 32.f };

		sf::Texture& tex = AssetManager::getTexture("res/objects/column/broken_column.png");
		m_staticSprite.setTexture(tex);
		m_type = EntityType::type_architecture;
		m_collision = true;
	}

	void setPosition(const sf::Vector2f& pos) override;
	void setPosition(float x, float y) override;
	void draw(sf::RenderTarget& target) const override;

	virtual ~BrokenColumn() = default;

private:
	sf::Sprite m_staticSprite;
};
