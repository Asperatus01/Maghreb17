#pragma once

#include "main/shared_context.hpp"
#include <SFML/Graphics.hpp>

class ItemEntity;
class Entity;

class MouseHandler {
public:
	explicit MouseHandler(SharedContext& context);
	~MouseHandler();

	// Главная функция: обрабатывает клик и возвращает true, если клик был по чему-то игровому
	bool handleLeftClick();
    bool handleRightClick();
	
	// Получить экранные координаты
	sf::Vector2f getMouseScreenPos() const;
	// Получить мировые координаты
	sf::Vector2f getMouseWorldPos() const;
	

	// Мировые координаты щелчка → указатель на объект (или nullptr)
	Entity* findObjectInWorld(const sf::Vector2f& worldPos) const;

private:
	sf::Vector2i getPixelPos() const;
	sf::Vector2f pixelToWorld(const sf::Vector2i& mousePos) const;
	
	// Клик (экранные координаты) попал в область панели?
	bool isOverPanel(const sf::Vector2f& mouseScreenPos, const sf::Sprite& panelSprite) const;

	// Курсор над какой-либо из известных панелей?
	bool isOverAnyPanel(const sf::Vector2f& mouseScreenPos) const;
	
	
	SharedContext& m_context;
};
