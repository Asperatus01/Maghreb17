#include "panels/control_panel.hpp"
#include "entities/entity.hpp"
#include "entities/player.hpp"
#include <iostream>

namespace {
	// Раскладка колб внутри панели (локальные смещения)
	constexpr float kBulbLifeOffsetX = 96.f;
	constexpr float kBulbManaOffsetX = 462.f;

	// Зона заклинаний внутри панели
	const sf::Vector2f kSpellIconLocalPos{ 564.f, 79.f };
	const sf::Vector2f kSpellIconSize{ 60.f, 57.f };

	// Доля шкалы, ниже которой "пустая" часть колбы не уменьшается
	// (осознанное решение UI: игрок всегда видит, что что-то потрачено)
	constexpr float kMinDrainRatio = 0.2f;

	// Размер шрифта информационного текста
	constexpr int kInfoFontSize = 14;
} // namespace

ControlPanel::ControlPanel(SharedContext& context)
	: Panel(context)
{
	std::cerr << "[Stub] ControlPanel created\n";
}

ControlPanel::~ControlPanel() {
	std::cerr << "[Stub] ControlPanel destroyed\n";
}

void ControlPanel::onCreate()
{
	loadResources();

	if (!m_panel.getTexture())
		return;

	// Центрируем панель по горизонтали, прижимаем к нижнему краю экрана
	const sf::Vector2u panelSize = m_panel.getTexture()->getSize();
	const sf::Vector2f panelPos = alignToBottomCenter(panelSize);

	m_panel.setPosition(panelPos);
	m_panelBoth.setPosition(panelPos);
	m_panelLeft.setPosition(panelPos);
	m_panelRight.setPosition(panelPos);

	createPanelButton();

	m_spellIcon.setPosition(panelPos + kSpellIconLocalPos);
	m_spellIconZone = sf::FloatRect(panelPos + kSpellIconLocalPos, kSpellIconSize);

	m_information.setFont(*m_context.m_fontPtr);
	m_information.setStyle(sf::Text::Italic);
	m_information.setCharacterSize(kInfoFontSize);
	m_information.setFillColor(sf::Color::White);
}

void ControlPanel::loadResources()
{
	m_panel.setTexture(AssetManager::getTexture("res/panel/panel.png"));
	m_panelBoth.setTexture(AssetManager::getTexture("res/panel/panel_both.png"));
	m_panelLeft.setTexture(AssetManager::getTexture("res/panel/panel_left.png"));
	m_panelRight.setTexture(AssetManager::getTexture("res/panel/panel_right.png"));

	m_bulbLeft.setTexture(AssetManager::getTexture("res/panel/bulbleft.png"));
	m_bulbRight.setTexture(AssetManager::getTexture("res/panel/bulbright.png"));

	m_char.setTexture(AssetManager::getTexture("res/panel/panelbutton/charDown.png"));
	m_quests.setTexture(AssetManager::getTexture("res/panel/panelbutton/questsDown.png"));
	m_map.setTexture(AssetManager::getTexture("res/panel/panelbutton/mapDown.png"));
	m_menu.setTexture(AssetManager::getTexture("res/panel/panelbutton/menuDown.png"));
	m_inv.setTexture(AssetManager::getTexture("res/panel/panelbutton/invDown.png"));
	m_spells.setTexture(AssetManager::getTexture("res/panel/panelbutton/spellsDown.png"));
}

void ControlPanel::createPanelButton()
{
	// Спрайты созданы в loadResources; здесь раскладка и заполнение m_buttons
	const sf::Vector2f panelPos = m_panel.getPosition();

	struct Layout {
		sf::Sprite* sprite;
		sf::Vector2f pos;
		Action       action;
	};

	const Layout layout[] = {
		{ &m_char,   {   8.f,  24.f }, Action::Char   },  // левая колонка
		{ &m_quests, {   8.f,  50.f }, Action::Quests },
		{ &m_map,    {   8.f,  90.f }, Action::Map    },
		{ &m_menu,   {   8.f, 116.f }, Action::Menu   },
		{ &m_inv,    { 559.f,  24.f }, Action::Inv    },  // правая колонка
		{ &m_spells, { 559.f,  50.f }, Action::Spells },
	};

	m_buttons.clear();
	m_buttons.reserve(std::size(layout));

	for (const auto& [sprite, pos, action] : layout)
	{
		sprite->setPosition(panelPos + pos); // установка позции спрайта кнопки
		m_buttons.push_back({ sprite, action, false, false }); // 
	}
}



void ControlPanel::performAction(Action action)
{
	switch (action)
	{
	case Action::Spells:
		m_spellMenuOpen = true;
		std::cout << "Открылась панель выбора заклинаний\n";
		break;

	case Action::Inv:
		// TODO: m_context.m_inventoryPtr->show();
		break;

	case Action::Char:
	case Action::Quests:
	case Action::Map:
	case Action::Menu:
		// TODO: окна персонажа, квестов, карты, меню
		break;

	case Action::None:
		break;
	}
}

// Заглушка выбора заклинания: вызвать, когда будет готова панель выбора
void ControlPanel::onSpellChosen(SpellId id)
{
	m_selectedSpell = id;
	// Позже выбор переедет в Player: m_context.m_playerPtr->setSelectedSpell(id);
}

void ControlPanel::drawDrainedBulb(sf::RenderTarget& target, const sf::Sprite& bulbProto,
	float offsetX, int value, int maxValue) const
{
	// Если максимума нет или шкала полная — оверлей не нужен
	if (maxValue <= 0 || value >= maxValue)
		return;

	float drain = static_cast<float>(maxValue - value) / static_cast<float>(maxValue);
	drain = std::max(drain, kMinDrainRatio);

	const sf::Vector2u texSize = bulbProto.getTexture()->getSize();
	if (texSize.x == 0 || texSize.y == 0)
		return;

	int drainedPx = static_cast<int>(texSize.y * drain);
	drainedPx = std::clamp(drainedPx, 1, static_cast<int>(texSize.y));

	// Локальная копия: у спрайта нет «тяжёлого» состояния, копирование дёшево.
	// Настройки применяем к копии — члены класса не трогаем, const-гарантия честная.
	sf::Sprite bulb = bulbProto;
	bulb.setTextureRect(sf::IntRect(0, 0,
		static_cast<int>(texSize.x), drainedPx));

	const sf::Vector2f panelPos = m_panel.getPosition();
	bulb.setPosition(panelPos.x + offsetX, panelPos.y);

	target.draw(bulb);
}

bool ControlPanel::handleClick(const sf::Vector2f& mousePos)
{
	// 1. Клик по телу панели? Гасим всегда — мир его не видит
	if (m_panel.getGlobalBounds().contains(mousePos))
	{
		// 2. Внутри панели ищем, по чему именно кликнули:
		//    зона заклинаний, кнопки, позже — ячейки инвентаря
		// ...
		return true;   // по панели — всегда поглощено
	}

	return false;      // мимо панели — клик идёт дальше в мир
}

void ControlPanel::update(const sf::Vector2f& mouseScreenPos, const sf::Time dt)
{
	const bool leftDown = sf::Mouse::isButtonPressed(sf::Mouse::Left);

	for (auto& btn : m_buttons)
	{
		// Глобальные границы спрайта уже учитывают позицию панели
		const sf::FloatRect bounds = btn.sprite->getGlobalBounds();

		btn.hovered = bounds.contains(mouseScreenPos);
		btn.pressed = btn.hovered && leftDown;
	}
}


void ControlPanel::draw(sf::RenderTarget& target) const
{
	Player* player = m_context.m_playerPtr;
	if (!player)
		return;

	const auto& stats = player->getStats();

	const bool lifeLost = stats.m_life < stats.m_maxLife;
	const bool manaLost = stats.m_mana < stats.m_maxMana;

	// Фон: вариант зависит от того, какие шкалы не полны
	if (lifeLost && manaLost)
		target.draw(m_panelBoth);
	else if (lifeLost)
		target.draw(m_panelLeft);
	else if (manaLost)
		target.draw(m_panelRight);
	else
		target.draw(m_panel);

	// Оверлеи пустых частей колб
	if (lifeLost)
		drawDrainedBulb(target, m_bulbLeft, kBulbLifeOffsetX, stats.m_life, stats.m_maxLife);
	if (manaLost)
		drawDrainedBulb(target, m_bulbRight, kBulbManaOffsetX,	stats.m_mana, stats.m_maxMana);

	// Оверлеи нажатых кнопок
	for (const auto& btn : m_buttons)
		if (btn.pressed)
			target.draw(*btn.sprite);

	// Иконка выбранного заклинания (пока спеллы не выбраны — пустая зона)
	/*if (m_selectedSpell != SpellId::None)
		target.draw(m_spellIcon);*/
}


void ControlPanel::displayItems() {
	// TODO: отрисовка предметов из инвентаря CP
}



void ControlPanel::getInfo(std::vector<Entity*>& /*entityVec*/) {
	// TODO: отображение описания сущности под курсором мыши
}

void ControlPanel::getInfoCP() {
	// TODO: отображение описания предмета из инвентаря CP
}

void ControlPanel::useItemsCP() {
	// TODO: использование предмета по правому клику
}

void ControlPanel::setupInventoryCP() {
	// TODO: перемещение предметов между ячейками инвентаря CP
}

void ControlPanel::soundTakingItem(Entity* /*entity*/) {
	// TODO: singlePlayback("Resources/Sound/items/invgrab.wav")
}

void ControlPanel::soundAddingItem(Entity* /*entity*/) {
	// TODO: звук в зависимости от типа предмета
}

void ControlPanel::addToCell(Entity* /*entity*/, int /*i*/) {
	// TODO: размещение предмета в ячейке инвентаря
}

Entity* ControlPanel::getGlobalEntity() const {
	return m_globalEntity;
}

void ControlPanel::setGlobalEntity(Entity* globalEntity) {
	m_globalEntity = globalEntity;
}


