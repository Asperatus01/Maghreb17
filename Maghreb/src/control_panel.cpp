
#include "panels/control_panel.hpp"
#include "panels/inventory.hpp"
#include "panels/character_panel.hpp"
#include "panels/spells_panel.hpp"
#include "entities/player.hpp"
#include "objects/item_entity.hpp"
#include "main/asset_setter.hpp"
#include "main/mouse_handler.hpp"

#include <iostream>
#include <sstream>   // std::wstringstream, std::getline
#include <string>    // std::wstring
#include <utility>   // std::move
#include <iterator>  // std::size
#include <algorithm> // std::find_if, std::clamp
#include <random>

#include <utils/string_utils.hpp>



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

	// Отладочная подсветка ячеек инвентаря на контрольной панели
	const sf::Color kInventoryCellDebugColor(220, 160, 160, 150);

	// Смещение описания предмета от верха панели, пикселей
	constexpr float kInfoOffsetY = 80.0f;

	// Шаг между строками описания
	constexpr float kInfoLineSpacing = 14.0f;
} // namespace

ControlPanel::ControlPanel(SharedContext& context): Panel(context){}

ControlPanel::~ControlPanel() {}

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
	createCellsCP();

	m_spellIconSprite.setPosition(panelPos + kSpellIconLocalPos);

	m_information.setFont(*m_context.m_fontPtr);
	m_information.setStyle(sf::Text::Italic);
	m_information.setCharacterSize(kInfoFontSize);
	m_information.setFillColor(sf::Color::White);

	m_counter.setFont(*m_context.m_fontPtr);
	m_counter.setCharacterSize(12);
	m_counter.setFillColor(sf::Color::Yellow);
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

void ControlPanel::createCellsCP() {
	static constexpr int kCellsCount = 8;
	static constexpr int kCellWidth = 28;
	static constexpr int kCellHeight = 29;
	static constexpr int kFirstCellX = 205;   // отступ первой ячейки от левого края панели
	static constexpr int kFirstCellY = 22;    // отступ от верхнего края
	static constexpr int kCellStride = 29;    // 28 ширина + 1 пиксель зазор

	Inventory* inventory = m_context.m_inventoryPtr;
	if (!inventory)
		return;

	const sf::Vector2f panelPos = m_panel.getPosition();
	const sf::Vector2i positionCP{ static_cast<int>(panelPos.x),
								   static_cast<int>(panelPos.y) };

	inventory->m_cellCP.clear();   // === FIX === защита от повторного вызова: без него ячейки задвоятся

	for (int col = 0; col < kCellsCount; ++col) {
		// === FIX === было Inventory::Cell::Cell(...) — двойное Cell не компилируется
		inventory->m_cellCP.emplace_back(Inventory::Cell(sf::Vector2i{
			positionCP.x + kFirstCellX + col * kCellStride,
			positionCP.y + kFirstCellY }));
	}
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

ControlPanel::Action ControlPanel::getActionUnderMouse(const sf::Vector2f& mouseScreenPos) const {
	for (const auto& btn : m_buttons) {
		if (btn.action != Action::None &&
			btn.sprite &&
			btn.sprite->getGlobalBounds().contains(mouseScreenPos))
			return btn.action;
	}
	return Action::None;
}

void ControlPanel::performAction(Action action)
{
	switch (action)
	{
	case Action::Spells:
		if (m_context.m_spellsPanelPtr)
			m_context.m_spellsPanelPtr->toggle();
		break;

	case Action::Inv:
		if (m_context.m_inventoryPtr)
			m_context.m_inventoryPtr->toggle();
		break;

	case Action::Char:
		if (m_context.m_characterPanelPtr)
			m_context.m_characterPanelPtr->toggle();
		break;
	case Action::Quests:
	case Action::Map:
	case Action::Menu:
		// TODO: окна персонажа, квестов, карты, меню
		break;

	case Action::None:
		break;
	}
}

void ControlPanel::setSelectedSpellIcon(const std::string& path) {
	if (path.empty()) return;         // kUnknown: пустые пути — ничего не меняем
	if (path == m_spellIconPath) return;   // та же иконка — ничего не перезагружаем

	// Загрузка текстуры — через кэш/менеджер ресурсов, не sf::Texture с диска
	sf::Texture* tex = &AssetManager::getTexture(path);   // <-- подставь свой способ
	if (!tex) {
		std::cerr << "[UI] missing spell icon: " << path << "\n";
		return;
	}

	m_spellIconSprite.setTexture(*tex, true);
	m_spellIconPath = path;
}

void ControlPanel::onSpellChosen(SpellId id) {
	if (id == m_selectedSpell)
		return;   // тот же спелл — не перезагружаем иконку

	m_selectedSpell = id;
	setSelectedSpellIcon(SpellRegistry::get(id).largeIconPath);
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

void ControlPanel::update(const sf::Vector2f& mouseWorldPos, const sf::Time dt)
{
	// Экранная позиция курсора — для всего, что рисуется на панели:
	// кнопки и ячейки живут в экранных координатах, им мировые не подходят
	sf::Vector2f mouseScreenPos(0.f, 0.f);
	if (m_context.m_mouseHandlerPtr)
		mouseScreenPos = m_context.m_mouseHandlerPtr->getMouseScreenPos();

	//----Блок для кнопок панели-----
	const bool leftDown = sf::Mouse::isButtonPressed(sf::Mouse::Left);

	for (auto& btn : m_buttons)
	{
		// Глобальные границы спрайта уже учитывают позицию панели
		const sf::FloatRect bounds = btn.sprite->getGlobalBounds();

		btn.hovered = bounds.contains(mouseScreenPos);
		btn.pressed = btn.hovered && leftDown;
	}
	//----Блок для информации о предметах-----
	m_hoveredItem = nullptr;
	m_hoveredCPItem = nullptr;
	const Inventory* inventory = m_context.m_inventoryPtr;

	// 1. Открытый инвентарь: приоритетнее ячеек КП и мира
	if (inventory && inventory->isOpen()) {
		m_hoveredItem = inventory->getInfoIP();
	}

	// 2. Ячейки КП — только если инвентарь не дал предмета
	if (!m_hoveredItem && inventory)
	{
		for (const auto& [item, cell] : inventory->m_controlPanelMap)
		{
			// Ячейки хранятся в экранных координатах — сравниваем с экранной позицией
			if (item && cell.contains(static_cast<int>(mouseScreenPos.x),
				static_cast<int>(mouseScreenPos.y)))
			{
				m_hoveredItem = item;
				m_hoveredCPItem = item;   // тот же предмет, но с правом на запись
				break; // ячейки не пересекаются — первый попавший и есть ответ
			}
		}
	}

	// 3. Мир — только если панели ничего не дали.
	// Мир опрашиваем по мировым координатам: предметы в мире живут в мире.
	if (!m_hoveredItem)
		updateItemHover(mouseWorldPos);
	// ---------------------------------------------------


	// Мир опрашиваем по мировым координатам: предметы в мире живут в мире.
	// Панель имеет приоритет: мир заполняет указатель, только если он ещё пуст
	updateItemHover(mouseWorldPos);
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
		drawDrainedBulb(target, m_bulbRight, kBulbManaOffsetX, stats.m_mana, stats.m_maxMana);

	// Оверлеи нажатых кнопок
	for (const auto& btn : m_buttons)
		if (btn.pressed)
			target.draw(*btn.sprite);

	// Предметы инвентаря в ячейках панели
	displayItems(target);

	// Описание предмета под курсором
	if (m_hoveredItem)
		drawItemInfo(target);

	// Иконка выбранного заклинания (пока спеллы не выбраны — пустая зона)
	if (m_selectedSpell != SpellId::None)
		target.draw(m_spellIconSprite);

	//Предмет в руке — поверх всего интерфейса
	drawCarriedItem(target);
}

// Отрисовка предметов из ячеек контрольной панели
void ControlPanel::displayItems(sf::RenderTarget& target) const {
	const Inventory* inventory = m_context.m_inventoryPtr;
	if (!inventory)
		return;

	for (const auto& [item, cell] : inventory->m_controlPanelMap)
	{
		if (!item)
			continue;

		// Отладочная подсветка ячейки — убрать, когда появятся настоящие слоты
		const sf::Vector2f cellOrigin(static_cast<float>(cell.left), static_cast<float>(cell.top));
		const sf::Vector2f cellSize(static_cast<float>(cell.width), static_cast<float>(cell.height));

		// Иконка предмета — тем же методом, что и в инвентаре
		item->drawIcon(target, cellOrigin);

		// Подпись: сумма золота или размер стопки (золото никогда не будет в командной панели)
		if (item->getType() == EntityType::type_gold) {
			sf::Text counter = m_counter;   // копия, как в инвентаре
			counter.setString(std::to_wstring(item->getAmount()));
			const sf::FloatRect bounds = counter.getLocalBounds();
			counter.setOrigin(bounds.left + bounds.width, bounds.top + bounds.height);
			counter.setPosition(cellOrigin + cellSize - sf::Vector2f(2.f, 2.f));
			target.draw(counter);
		}
		else if (item->m_count > 1) {
			sf::Text counter = m_counter;
			counter.setString(std::to_wstring(item->m_count));
			const sf::FloatRect bounds = counter.getLocalBounds();
			counter.setOrigin(bounds.left + bounds.width, bounds.top + bounds.height);
			counter.setPosition(cellOrigin + cellSize - sf::Vector2f(2.f, 2.f));
			target.draw(counter);
		}
	}
}


// Описание предмета под курсором мыши
void ControlPanel::drawItemInfo(sf::RenderTarget& target) const {
	if (!m_hoveredItem)
		return;

	// Локальная копия: настройки (шрифт, размер) не трогаем, const-гарантия честная
	sf::Text text = m_information;

	// Горизонтальный центр — центр текущего вида, вертикаль — смещение от верха панели
	sf::Vector2f textPos(target.getView().getCenter().x,
		m_panel.getPosition().y + kInfoOffsetY);

	// Деньги — имя с суммой, остальное — обычное описание
	std::wstring description;
	if (m_hoveredItem->getType() == EntityType::type_gold) {
		description = L"Золото: " + std::to_wstring(m_hoveredItem->getAmount());
	}
	else {
		description = m_hoveredItem->getDescription();
		StringUtils::normalizeDescription(description);
	}

	std::wstringstream descStream(description);
	std::wstring line;

	while (std::getline(descStream, line))
	{
		if (line.empty())
			continue;

		text.setString(line);

		const sf::FloatRect bounds = text.getLocalBounds();
		text.setOrigin(bounds.left + bounds.width / 2.0f,
			bounds.top + bounds.height / 2.0f);

		text.setPosition(textPos);
		target.draw(text);
		textPos.y += kInfoLineSpacing;
	}
}

// Определение предмета в мире под курсором — вызывается из update
void ControlPanel::updateItemHover(const sf::Vector2f& mouseWorldPos)
{
	// Мир ещё не собран — предметов нет, тихо выходим
	if (!m_context.m_assetSetterPtr)
		return;

	const auto& objects = m_context.m_assetSetterPtr->m_items;

	for (const auto& object : objects)
	{
		// Единственная точка приведения типа: отбираем предметы из всех сущностей мира
		const ItemEntity* item = dynamic_cast<const ItemEntity*>(object.get());

		if (!item)
			continue;   // не предмет — стена, NPC и прочее

		if (item->getWorldCoordSolid().contains(mouseWorldPos.x, mouseWorldPos.y) &&
			!m_hoveredItem)   // панель приоритетнее — не перетираем
		{
			m_hoveredItem = item;
		}
	}
}

// Использование предмета контрольной панели по щелчку правой кнопкой.
// Возвращает true, только если предмет реально использован
bool ControlPanel::useItemsCP(const sf::Vector2i& screenPos, ItemEntity* item) {
	(void)screenPos;   // пока не нужен; пригодится drag-and-drop

	if (!item || !m_context.m_inventoryPtr)
		return false;

	if (item->getType() != EntityType::type_potion && item->getType() != EntityType::type_scroll)
		return false;

	// use() возвращает false, если предмет не потратился:
	// зелье не нужно (здоровье и мана полные). Стопку не трогаем
	if (!item->use())
		return false;

	// Стопка: одна порция потрачена. Запись в m_controlPanelMap
	// и ячейку не трогаем — стопка всё ещё занимает ячейку
	if (item->m_count > 1) {
		--item->m_count;
		return true;
	}

	// Последняя единица — предмет израсходован полностью:
	// разрушаем, ячейка освобождается
	destroyCarriedItem(item);
	return true;
}


// Подбор предмета из мира в командную панель.
// 1. Только одноместные предметы (m_neededCells == 1) — остальные остаются в мире,
//    их место в панели инвентаря (позже).
// 2. Свободная ячейка определяется по m_controlPanelMap: ячейка занята, если
//    её rect совпадает с rect какой-либо записи карты. Карта — единственный
//    источник истины о занятости.
// 3. Если такой же предмет уже стоит в ячейке — складываем стопкой: счётчик
//    растёт, сам подобранный экземпляр уничтожается.
// Возвращает true, если предмет забран из мира (владение переехало или стопка выросла).
bool ControlPanel::pickUpItemFromWorld(ItemEntity* item) {
	std::cerr << "pickUp called: item=" << item << "\n";
	if (!item || !m_context.m_assetSetterPtr || !m_context.m_inventoryPtr)
		return false;

	// 1. Проверка типа размещения
	const auto* stats = item->getItemStats();
	if (!stats || stats->m_neededCells != 1)
		return false;   // многоместные предметы пока остаются в мире

	Inventory* inventory = m_context.m_inventoryPtr;
	auto& items = m_context.m_assetSetterPtr->m_items;

	// Предмет действительно лежит в мире?
	auto it = std::find_if(items.begin(), items.end(),
		[item](const auto& up) { return up.get() == item; });
	std::cerr << "pickUp found=" << (it != items.end()) << " items=" << items.size() << "\n";
	if (it == items.end())
		return false;

	// Золото — особый путь: слияние с кучкой в ячейке 3,0.
// Ветки стопок и свободных ячеек его не касаются
	if (item->getType() == EntityType::type_gold) {          // подставь свои имена
		if (inventory->placeCash(item)) {
			items.erase(it);
			return true;
		}
		return false;   // не слилось — кучка остаётся на полу
	}

	// 3. Стопка: ищем такой же предмет среди размещённых в ячейках
	//    (предмет в руке не в карте — на него не складываем)
	for (const auto& [placed, cell] : inventory->m_controlPanelMap)
	{
		if (placed && placed->isSameKind(item))
		{
			placed->m_count += 1;

			// Дубликат уничтожаем, пока он ещё во владении m_items.
			// Объект удалён в момент возврата — см. контракт вызова ниже
			items.erase(it);
			return true;
		}
	}
	// 2. Свободная ячейка: та, чей rect не встречается ни в одной записи карты
	sf::IntRect freeCellRect;   // === FIX === копия вместо указателя на элемент вектора
	bool found = false;
	for (const auto& cell : inventory->m_cellCP)
	{
		bool occupied = false;
		for (const auto& [placed, rect] : inventory->m_controlPanelMap)
		{
			if (rect == cell.m_cellRect)
			{
				occupied = true;
				break;
			}
		}
		if (!occupied)
		{
			freeCellRect = cell.m_cellRect;
			found = true;
			break;
		}
	}
	if (!found)
		return false;   // все 8 ячеек заняты — предмет остаётся в мире

	// Перемещение владения: мир → инвентарь. Адрес объекта не меняется
	auto owned = std::move(*it);
	items.erase(it);

	owned->setInInventory(true);

	playItemSound(item);

	// Регистрация: ячейка занята этим предметом
	inventory->m_ownedItems.push_back(std::move(owned));
	inventory->m_controlPanelMap[item] = freeCellRect;
	return true;
}

// Взять предмет из ячейки: стереть из карты, освободить ячейку, поднять в руку.
// Владение не меняется — предмет остаётся в m_carriedItems инвентаря
void ControlPanel::takeItemFromCP(ItemEntity* item) {
	if (!item || !m_context.m_inventoryPtr)
		return;

	Inventory* inventory = m_context.m_inventoryPtr;

	// Золото неприкосновенно: оно есть в ячейках КП, но не берётся в руку
	if (item->getType() == EntityType::type_gold)
		return;

	//----Стопка: в руку уходит один экземпляр, стопка остаётся в ячейке----
	// В стопки собираются только одноклеточные (гарантия isSameKind),
	// так что здесь доп. проверка размера не нужна
	if (item->m_count > 1) {
		// Клон через единственный «завод» предметов:
		// сразу попадает в m_ownedItems, владение остаётся у инвентаря
		ItemEntity* taken = inventory->createItem(item->getID());
		if (!taken)
			return;   // реестр сломан — стопку не трогаем

		taken->m_count = 1;
		item->m_count -= 1;

		playItemSound(taken);

		m_globalEntity = taken;                  // сырой указатель — состояние, не владение
		inventory->m_largeCursorInstalled = true;

		if (m_hoveredItem == item)
			m_hoveredItem = nullptr;
		return;
	}

	//----Последний экземпляр: выносим сам объект из карты----
	// Предмет во владении m_carriedItems — просто убираем запись из карты
	// и освобождаем ячейку. Владение при переносе в руке НЕ перемещается.
	auto it = inventory->m_controlPanelMap.find(item);
	if (it == inventory->m_controlPanelMap.end())
		return;   // предмет не стоит в ячейке

	const sf::IntRect cellRect = it->second;
	inventory->m_controlPanelMap.erase(it);

	for (auto& cell : inventory->m_cellCP)
	{
		if (cell.m_cellRect == cellRect)
		{
			cell.m_free = true;
			break;
		}
	}
	playItemSound(item);
	item->setInInventory(false);

	m_globalEntity = item;                    // сырой указатель — состояние, не владение
	inventory->m_largeCursorInstalled = true;

	if (m_hoveredItem == item)
		m_hoveredItem = nullptr;
}

// Положить несомый предмет в свободную ячейку под курсором.
// В ячейке такого же одноклеточного предмета — слить со стопкой.
// true — положили/слили (можно звать SoundAddingItem внутри)
bool ControlPanel::placeItemCP(const sf::Vector2i& screenPos) {
	if (!m_globalEntity || !m_context.m_inventoryPtr)
		return false;

	Inventory* inventory = m_context.m_inventoryPtr;

	ItemEntity* item = m_globalEntity;

	//----Слияние: под курсором ячейка с предметом того же рода----
	for (const auto& [placed, rect] : inventory->m_controlPanelMap)
	{
		if (placed && rect.contains(screenPos.x, screenPos.y))
		{
			// isSameKind сам отсекает золото и многоместные
			if (placed->isSameKind(item))
			{
				placed->m_count += item->m_count;

				// Несомый поглощён: выходим из владения
				inventory->eraseFromOwned(item);   // подставь своё имя метода удаления из m_ownedItems

				playItemSound(placed);

				inventory->m_largeCursorInstalled = false;
				m_globalEntity = nullptr;
				return true;
			}
			return false;   // занято чем-то другим — предмет остаётся несомым
		}
	}

	//----Свободная ячейка под курсором: обычное размещение----
	for (auto& cell : inventory->m_cellCP)
	{
		if (cell.m_cellRect.contains(screenPos.x, screenPos.y) && cell.m_free)
		{
			cell.m_free = false;
			// === FIX === висячая строка "cell.m_cellRect /* ... */;" удалена:
			// ячейка уже знает свои границы — регистрируем её в карте как есть
			inventory->m_controlPanelMap[item] = cell.m_cellRect;
			item->setInInventory(true);

			playItemSound(item);
			inventory->m_largeCursorInstalled = false;
			m_globalEntity = nullptr;
			return true;
		}
	}
	return false;   // свободной ячейки под курсором нет — предмет остаётся несомым
}

bool ControlPanel::addItemToFreeCell(ItemEntity* item) {
	if (!item || !m_context.m_inventoryPtr)
		return false;

	auto& map = m_context.m_inventoryPtr->m_controlPanelMap;

	for (const auto& cell : m_context.m_inventoryPtr->m_cellCP) {
		bool busy = false;
		for (const auto& [key, rect] : map)
			if (rect == cell.m_cellRect) { busy = true; break; }
		if (busy)
			continue;

		map.emplace(item, cell.m_cellRect);
		return true;
	}
	return false;   // мест нет — дальше решает инвентарь
}

void ControlPanel::dropCarriedItem() {
	if (!m_globalEntity || !m_context.m_inventoryPtr || !m_context.m_assetSetterPtr)
		return;

	Inventory* inventory = m_context.m_inventoryPtr;
	auto& carried = inventory->m_ownedItems;

	auto it = std::find_if(carried.begin(), carried.end(),
		[this](const auto& up) { return up.get() == m_globalEntity; });
	if (it == carried.end())
		return;

	// Всё настраиваем по сырому указателю — владение ещё у инвентаря
	ItemEntity* dropped = it->get();

	// Позиция: ноги предмета на точке игрока (та же арифметика зон, что в сундуке)
	sf::Vector2f playerPos(0.f, 0.f);
	if (m_context.m_playerPtr)
		playerPos = m_context.m_playerPtr->getPosition();
	dropped->setPosition(playerPos.x, playerPos.y - 100.f);

	// === FIX === запуск «как из сундука»: скорость + сброс анимации
	static std::mt19937 rng(std::random_device{}());
	static std::uniform_real_distribution<float> distSpeed(20.f, 50.f);
	static std::uniform_int_distribution<int> distSign(0, 1);
	const float dirX = (distSign(rng) == 0 ? -1.f : 1.f) * distSpeed(rng);
	dropped->launch({ dirX, 0.f });

	dropped->setShowItem(true);
	dropped->setInInventory(false);

	// Единственное перемещение владения: инвентарь → мир
	m_context.m_assetSetterPtr->m_items.push_back(std::move(*it));
	carried.erase(it);

	m_globalEntity = nullptr;
}

// Уничтожение предмета: ссылки гасим ДО стирания владения — инвариант класса
void ControlPanel::destroyCarriedItem(ItemEntity* item) {
	if (!item || !m_context.m_inventoryPtr)
		return;

	Inventory* inventory = m_context.m_inventoryPtr;

	// 1. Гасим ссылки
	if (m_globalEntity == item)
	{
		m_globalEntity = nullptr;
		inventory->m_largeCursorInstalled = false;
	}
	if (m_hoveredItem == item)
		m_hoveredItem = nullptr;
	if (m_hoveredCPItem == item)     // === FIX === иначе поле проживёт кадр,
		m_hoveredCPItem = nullptr;   // указывая на уничтоженный объект

	auto it = inventory->m_controlPanelMap.find(item);
	if (it != inventory->m_controlPanelMap.end())
	{
		const sf::IntRect cellRect = it->second;
		inventory->m_controlPanelMap.erase(it);

		for (auto& cell : inventory->m_cellCP)
		{
			// === FIX === было cellPtr-> — вектор больше не хранит указатели
			if (cell.m_cellRect == cellRect)
			{
				cell.m_free = true;
				break;
			}
		}
	}
	// 2. Стираем владение — объект разрушается здесь и только здесь
	auto cit = std::find_if(inventory->m_ownedItems.begin(),
		inventory->m_ownedItems.end(),
		[item](const auto& up) { return up.get() == item; });
	if (cit != inventory->m_ownedItems.end())
		inventory->m_ownedItems.erase(cit);
}

// Отрисовка предмета, взятого из инвентаря, рядом с указателем
void ControlPanel::drawCarriedItem(sf::RenderTarget& target) const {
	if (!m_globalEntity)
		return;

	sf::Vector2f mouseScreenPos(0.f, 0.f);
	if (m_context.m_mouseHandlerPtr)
		mouseScreenPos = m_context.m_mouseHandlerPtr->getMouseScreenPos();

	sf::Sprite sprite = m_globalEntity->getPrimarySprite();

	// Центрируем по фактическим границам спрайта — работает для любых размеров
	const sf::FloatRect bounds = sprite.getLocalBounds();
	sprite.setOrigin(bounds.left + bounds.width / 2.0f,
		bounds.top + bounds.height / 2.0f);
	sprite.setPosition(mouseScreenPos);

	target.draw(sprite);
}

void ControlPanel::playItemSound(const ItemEntity* item) const {
	std::cerr << "[SND] playItemSound: id="
		<< (item ? item->getID() : "<null>") << "\n";

	if (!item || !m_context.m_soundPlayerPtr)
		return;
	const std::string& path = item->getInvSoundPath();
	if (!path.empty())
		m_context.m_soundPlayerPtr->play(path);
}

ItemEntity* ControlPanel::getGlobalEntity() const {
	return m_globalEntity;
}

void ControlPanel::setGlobalEntity(ItemEntity* globalEntity) {
	m_globalEntity = globalEntity;
}
