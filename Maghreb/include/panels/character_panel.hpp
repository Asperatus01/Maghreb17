#pragma once

#include "main/shared_context.hpp"
#include <SFML/Graphics.hpp>
#include <string>

// Панель характеристик персонажа: имя, профессия, опыт, базовые
// и текущие значения. При наличии очков распределения — кнопки
// повышения характеристик вместо значений силы/магии/ловкости
class CharacterPanel {
public:
	explicit CharacterPanel(SharedContext& context);

	void onCreate();

	bool isOpen() const { return m_isOpen; }
	void toggle() { m_isOpen = !m_isOpen; }

	// Вызов из handleLeftClick. Возвращает true, если клик съеден панелью
	// (открыта) и кнопкой распределения (стат повышен)
	bool handleClick(const sf::Vector2i& mousePos);

	void render(sf::RenderTarget* target);

	sf::Sprite& getSprite() { return m_panelSprite; }   // для isOverPanel

private:

	void loadResources();
	void createPanelButtons();

	// Надпись по центру ячейки (по образцу getCoordText из оригинала)
	void drawText(sf::RenderTarget* target, const std::string& text,
		const sf::IntRect& rect, const sf::Color& color = sf::Color::White);
	sf::Vector2i coordText(const std::string& text, const sf::IntRect& rect) const;

	// Цвет текущего значения против номинала: красный — отжато дебафом,
	// синий — усилено. Замена changeColorText: возвращает цвет,
	// а не трогает состояние рендера
	sf::Color statColor(int param, int nominal) const;

	void drawCurrentStats(sf::RenderTarget* target);
	void drawDistributionButtons(sf::RenderTarget* target, const sf::Vector2i& mouse, bool leftPressed);
	void drawButton(sf::RenderTarget* target, const sf::IntRect& rect, const sf::Vector2i& mouse, bool leftPressed);

	SharedContext& m_context;

	sf::Sprite m_panelSprite;      // фон панели
	sf::Sprite m_buttonUpSprite;   // отжатая кнопка повышения
	sf::Sprite m_buttonDownSprite; // нажатая кнопка

	sf::Text m_information;

	bool m_isOpen = false;

	// Ячейки панели — смещения от левого верхнего угла, как в оригинале
	sf::IntRect m_nameRect, m_profRect;
	sf::IntRect m_levelRect, m_expRect, m_nextExpRect;
	sf::IntRect m_defaultStrengthRect, m_defaultMagicRect, m_defaultDexterityRect, m_defaultVitalityRect;
	sf::IntRect m_pointToDistributeRect, m_maxLifeRect, m_maxManaRect;
	sf::IntRect m_goldRect;
	sf::IntRect m_armorClassRect, m_accuracyRect, m_damageRect;
	sf::IntRect m_resistMagicRect, m_resistFireRect, m_resistLightingRect;
	sf::IntRect m_strengthRect, m_magicRect, m_dexterityRect, m_vitalityRect;
	sf::IntRect m_lifeRect, m_manaRect;
	
};

