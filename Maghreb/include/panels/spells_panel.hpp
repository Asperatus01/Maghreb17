#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "registry/spell_registry.hpp"   // SpellId, SpellInfo, SpellRegistry
#include "main/shared_context.hpp"

// Панель заклинаний: четыре группы, кнопки переключения групп,
// список иконок с текстовой справкой. Выбор заклинания передаётся
// игроку и контрольной панели
class SpellsPanel {
public:
	explicit SpellsPanel(SharedContext& context);

	bool isOpen() const { return m_isOpen; }
	void toggle() { m_isOpen = !m_isOpen; }

	// Вызов из handleLeftClick. Возвращает true, если клик съеден панелью
	bool handleClick(const sf::Vector2i& mousePos);
	void render(sf::RenderTarget* target);

	sf::Sprite& getSprite() { return m_panelSprite; }   // для isOverPanel

private:
	void onCreate();
	void loadResources();
	void createPanelButtons();
	void selectSpell(SpellId id);

	void drawGroupButtons(sf::RenderTarget* target);
	void drawSpellList(sf::RenderTarget* target);
	void drawDescription(sf::RenderTarget* target, const std::string& text,
		const sf::IntRect& rect);

	SharedContext& m_context;

	sf::Sprite m_panelSprite;

	// Кнопки групп: отжатый вид — на фоне панели, вдавленный рисуем
	// поверх активной. В Java это были tempImg/tempRect
	std::vector<sf::Sprite> m_buttonSprites;
	std::vector<sf::IntRect> m_buttonRects;

	// Четыре группы заклинаний (в Java — ArrayList<Object>)
	std::vector<std::vector<SpellId>> m_groups;
	size_t m_activeGroup = 0;

	// Ячейки иконок и текстовых справок — до 7 строк на группу
	std::vector<sf::IntRect> m_iconRects;
	std::vector<sf::IntRect> m_textRects;

	// Выбранное заклинание: жёлтая рамка переживает смену группы
	SpellId m_selectedSpell = SpellId::None;

	sf::Text m_information;

	bool m_isOpen = false;
};

