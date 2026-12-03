#include "panels/character_panel.hpp"
#include "panels/inventory.hpp"
#include "main/asset_manager.hpp"
#include "entities/player.hpp"
#include "main/window.hpp"
#include <cassert>

CharacterPanel::CharacterPanel(SharedContext& context) : m_context(context) 
{
	onCreate();
}

// =========================================================================
// onCreate
// =========================================================================

void CharacterPanel::onCreate() {
	loadResources();

	const sf::RenderWindow* window = m_context.m_windowPtr->getRenderWindow();
	assert(window && "CharacterPanel::onCreate: окно не создано — "
		"панель создаётся раньше окна, проверь порядок инициализации");

	const sf::Vector2f winSize(static_cast<float>(window->getSize().x),
		static_cast<float>(window->getSize().y));

	const float width = m_panelSprite.getGlobalBounds().width;
	const float height = m_panelSprite.getGlobalBounds().height;

	m_panelSprite.setPosition(winSize.x / 2.f - width, winSize.y - height - 144.f);

	createPanelButtons();

	
	m_information.setFont(*m_context.m_fontPtr);
	m_information.setStyle(sf::Text::Italic);
	m_information.setCharacterSize(14);
	m_information.setFillColor(sf::Color::White);

    assert(m_context.m_fontPtr && "CharacterPanel: шрифт не задан");
}


void CharacterPanel::loadResources() {
	m_panelSprite.setTexture(AssetManager::getTexture("res/character/character.png"));
	m_buttonUpSprite.setTexture(AssetManager::getTexture("res/character/charUp.png"));
	m_buttonDownSprite.setTexture(AssetManager::getTexture("res/character/charDown.png"));
}

void CharacterPanel::createPanelButtons() {
	const sf::Vector2i p(static_cast<int>(m_panelSprite.getPosition().x),
		static_cast<int>(m_panelSprite.getPosition().y));

	m_nameRect = sf::IntRect(p.x + 18, p.y + 18, 138, 18);
	m_profRect = sf::IntRect(p.x + 166, p.y + 18, 138, 18);
	m_levelRect = sf::IntRect(p.x + 63, p.y + 55, 50, 18);
	m_expRect = sf::IntRect(p.x + 214, p.y + 55, 92, 18);
	m_nextExpRect = sf::IntRect(p.x + 214, p.y + 83, 92, 18);
	m_defaultStrengthRect = sf::IntRect(p.x + 93, p.y + 140, 38, 18);
	m_defaultMagicRect = sf::IntRect(p.x + 93, p.y + 168, 38, 18);
	m_defaultDexterityRect = sf::IntRect(p.x + 93, p.y + 196, 38, 18);
	m_defaultVitalityRect = sf::IntRect(p.x + 93, p.y + 225, 38, 18);
	m_pointToDistributeRect = sf::IntRect(p.x + 93, p.y + 252, 38, 18);
	m_maxLifeRect = sf::IntRect(p.x + 93, p.y + 289, 38, 18);
	m_maxManaRect = sf::IntRect(p.x + 93, p.y + 317, 38, 18);
	m_goldRect = sf::IntRect(p.x + 214, p.y + 132, 92, 18);
	m_armorClassRect = sf::IntRect(p.x + 255, p.y + 168, 50, 18);
	m_accuracyRect = sf::IntRect(p.x + 255, p.y + 196, 50, 18);
	m_damageRect = sf::IntRect(p.x + 255, p.y + 225, 50, 18);
	m_resistMagicRect = sf::IntRect(p.x + 255, p.y + 262, 50, 18);
	m_resistFireRect = sf::IntRect(p.x + 255, p.y + 289, 50, 18);
	m_resistLightingRect = sf::IntRect(p.x + 255, p.y + 317, 50, 18);
	m_strengthRect = sf::IntRect(p.x + 140, p.y + 140, 38, 18);
	m_magicRect = sf::IntRect(p.x + 140, p.y + 168, 38, 18);
	m_dexterityRect = sf::IntRect(p.x + 140, p.y + 196, 38, 18);
	m_vitalityRect = sf::IntRect(p.x + 140, p.y + 225, 38, 18);
	m_lifeRect = sf::IntRect(p.x + 140, p.y + 289, 38, 18);
	m_manaRect = sf::IntRect(p.x + 140, p.y + 317, 38, 18);
}

bool CharacterPanel::handleClick(const sf::Vector2i& mousePos) {
	if (!m_isOpen)
		return false;

	// Своя проверка попадания — чтобы вызов из handleLeftClick
	// не требовал предварительных проверок
	const sf::FloatRect bounds = m_panelSprite.getGlobalBounds();
	if (!bounds.contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)))
		return false;

	Player* player = m_context.m_playerPtr;
	if (!player)
		return true;   // клик по открытой панели съеден в любом случае

	auto& stats = player->getStats();

	if (stats.m_pointsToDistribute <= 0)
		return true;   // распределять нечего — кнопок нет

	const sf::Vector2f mouse(static_cast<float>(mousePos.x),
		static_cast<float>(mousePos.y));

	const sf::Vector2i mouseI(mousePos.x, mousePos.y);

	bool spent = false;
	if (m_strengthRect.contains(mouseI)) { ++stats.m_defaultStrength; spent = true; }
	else if (m_magicRect.contains(mouseI)) { ++stats.m_defaultMagic; spent = true; }
	else if (m_dexterityRect.contains(mouseI)) { ++stats.m_defaultDexterity; spent = true; }
	else if (m_vitalityRect.contains(mouseI)) { ++stats.m_defaultVitality; ++stats.m_maxLife; spent = true; }
	else if (m_lifeRect.contains(mouseI)) { ++stats.m_maxLife; spent = true; }
	else if (m_manaRect.contains(mouseI)) { ++stats.m_maxMana; spent = true; }

	if (spent) {
		--stats.m_pointsToDistribute;
		// TODO: пересчёт производных характеристик после повышения
		// player->setValue();
	}
	return true;
}

void CharacterPanel::render(sf::RenderTarget* target) {
	if (!m_isOpen || !target)
		return;

	target->draw(m_panelSprite);

	m_information.setString("FONT TEST");
	m_information.setFillColor(sf::Color::Red);
	m_information.setPosition(0.f, 0.f);
	target->draw(m_information);

	const sf::RenderWindow* window = m_context.m_windowPtr->getRenderWindow();
	if (!window)
		return;

	// Живое состояние мыши: вдавленность кнопки — пока зажата ЛКМ над ней
	const sf::Vector2i mouse = sf::Mouse::getPosition(*window);
	const bool leftPressed = sf::Mouse::isButtonPressed(sf::Mouse::Left);

	Player* player = m_context.m_playerPtr;
	if (!player)
		return;

	const auto& stats = player->getStats();

	// ФИКСИРОВАННЫЕ НАДПИСИ
	drawText(target, "Stephanie", m_nameRect);
	drawText(target, "rogue", m_profRect);
	drawText(target, std::to_string(stats.m_level), m_levelRect);
	drawText(target, std::to_string(stats.m_experience), m_expRect);
	drawText(target, std::to_string(stats.m_nextLevelExp), m_nextExpRect);

	// БАЗОВЫЕ ЗНАЧЕНИЯ
	drawText(target, std::to_string(stats.m_defaultStrength), m_defaultStrengthRect);
	drawText(target, std::to_string(stats.m_defaultMagic), m_defaultMagicRect);
	drawText(target, std::to_string(stats.m_defaultDexterity), m_defaultDexterityRect);
	drawText(target, std::to_string(stats.m_defaultVitality), m_defaultVitalityRect);
	drawText(target, std::to_string(stats.m_pointsToDistribute), m_pointToDistributeRect);
	drawText(target, std::to_string(stats.m_maxLife), m_maxLifeRect);
	drawText(target, std::to_string(stats.m_maxMana), m_maxManaRect);

	// ТЕКУЩИЕ ЗНАЧЕНИЯ
	drawText(target, std::to_string(m_context.m_inventoryPtr->getGold()), m_goldRect);
	drawText(target, std::to_string(stats.m_armorClass), m_armorClassRect);
	drawText(target, std::to_string(stats.m_accuracy) + "%", m_accuracyRect);
	drawText(target, std::to_string(stats.m_damage), m_damageRect);
	drawText(target, std::to_string(stats.m_resistMagic) + "%", m_resistMagicRect);
	drawText(target, std::to_string(stats.m_resistFire) + "%", m_resistFireRect);
	drawText(target, std::to_string(stats.m_resistLighting) + "%", m_resistLightingRect);

	if (stats.m_pointsToDistribute == 0) {
		drawCurrentStats(target);
	}
	else {
		drawDistributionButtons(target, mouse, leftPressed);
	}
}

void CharacterPanel::drawCurrentStats(sf::RenderTarget* target) {
	Player* player = m_context.m_playerPtr;
	if (!player)
		return;

	const auto& stats = player->getStats();

	// Текущие против базовых: красный — значение отжато (дебаф,
	// потраченное здоровье), синий — усилено
	drawText(target, std::to_string(stats.m_strength), m_strengthRect,
		statColor(stats.m_strength, stats.m_defaultStrength));
	drawText(target, std::to_string(stats.m_magic), m_magicRect,
		statColor(stats.m_magic, stats.m_defaultMagic));
	drawText(target, std::to_string(stats.m_dexterity), m_dexterityRect,
		statColor(stats.m_dexterity, stats.m_defaultDexterity));
	drawText(target, std::to_string(stats.m_vitality), m_vitalityRect,
		statColor(stats.m_vitality, stats.m_defaultVitality));

	// Жизнь и мана сравниваются с максимумами, а не с базой
	drawText(target, std::to_string(stats.m_life), m_lifeRect,
		statColor(stats.m_life, stats.m_maxLife));
	drawText(target, std::to_string(stats.m_mana), m_manaRect,
		statColor(stats.m_mana, stats.m_maxMana));
}

void CharacterPanel::drawDistributionButtons(sf::RenderTarget* target,
	const sf::Vector2i& mouse, bool leftPressed)
{
	drawButton(target, m_strengthRect, mouse, leftPressed);
	drawButton(target, m_magicRect, mouse, leftPressed);
	drawButton(target, m_dexterityRect, mouse, leftPressed);
	drawButton(target, m_vitalityRect, mouse, leftPressed);
	drawButton(target, m_lifeRect, mouse, leftPressed);
	drawButton(target, m_manaRect, mouse, leftPressed);
}

void CharacterPanel::drawButton(sf::RenderTarget* target, const sf::IntRect& rect,
	const sf::Vector2i& mouse, bool leftPressed)
{
	const auto size = m_buttonUpSprite.getTexture()->getSize();
	const sf::Vector2f scale(
		static_cast<float>(rect.width) / size.x,
		static_cast<float>(rect.height) / size.y);

	m_buttonUpSprite.setScale(scale);
	m_buttonUpSprite.setPosition(static_cast<float>(rect.left), static_cast<float>(rect.top));
	target->draw(m_buttonUpSprite);

	// Вдавлена, пока ЛКМ зажата над кнопкой — как в оригинале
	if (leftPressed && rect.contains(mouse)) {
		m_buttonDownSprite.setScale(scale);
		m_buttonDownSprite.setPosition(static_cast<float>(rect.left), static_cast<float>(rect.top));
		target->draw(m_buttonDownSprite);
	}
}


void CharacterPanel::drawText(sf::RenderTarget* target, const std::string& text,
	const sf::IntRect& rect, const sf::Color& color)
{
	m_information.setString(text);
	m_information.setFillColor(color);

	const sf::Vector2i pos = coordText(text, rect);
	m_information.setPosition(static_cast<float>(pos.x), static_cast<float>(pos.y));

	target->draw(m_information);
}

sf::Vector2i CharacterPanel::coordText(const std::string& text, const sf::IntRect& rect) const {
	// Строка уже установлена в drawText — здесь только измеряем.
	// setString в const-методе вызывать нельзя (и не нужно)
	const float w = m_information.getGlobalBounds().width;
	const float h = m_information.getGlobalBounds().height;
	return sf::Vector2i(
		static_cast<int>(rect.left + (rect.width - w) / 2.f),
		static_cast<int>(rect.top + (rect.height - h) / 2.f));
}


sf::Color CharacterPanel::statColor(int param, int nominal) const {
	if (param < nominal) return sf::Color(225, 113, 113);
	if (param > nominal) return sf::Color(127, 157, 255);
	return sf::Color::White;
}

