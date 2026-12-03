#include "panels/inventory.hpp"
#include "entities/player.hpp"
#include "panels/control_panel.hpp"
#include "main/window.hpp"
#include "main/mouse_handler.hpp"
#include "main/asset_setter.hpp"
#include <iostream>
#include <cassert>
#include <random>



Inventory::Inventory(SharedContext& context): m_context(context){}

// =========================================================================
// Владение предметами
// =========================================================================

ItemEntity* Inventory::createItem(const std::string& name) {
	const auto* itemData = ItemRegistry::getInstance().getByName(name);
	if (!itemData) {
		std::cerr << "ERROR: Item not found in CSV! Check spelling: " << name << "\n";
		return nullptr;
	}

	m_ownedItems.push_back(std::make_unique<ItemEntity>(m_context, itemData));
	return m_ownedItems.back().get();
}

ItemEntity* Inventory::adoptItem(std::unique_ptr<ItemEntity> item) {
	if (!item)
		return nullptr;
	m_ownedItems.push_back(std::move(item));
	return m_ownedItems.back().get();
}


// =========================================================================
// onCreate
// =========================================================================

void Inventory::onCreate() {
	m_texture.loadFromFile("res/inventory/inventory.png");
	m_sprite.setTexture(m_texture);
	m_panelRect = m_sprite.getLocalBounds();
	
	sf::Vector2u winSize(800, 600);   // запас, если окна вдруг нет
	if (m_context.m_windowPtr)
		winSize = m_context.m_windowPtr->getWindowSize();

	m_screenCoord.x = static_cast<int>(winSize.x) / 2;
	m_screenCoord.y = static_cast<int>(winSize.y) - m_panelRect.height - 144;

	m_sprite.setPosition(static_cast<float>(m_screenCoord.x), static_cast<float>(m_screenCoord.y));

	m_information.setFont(*m_context.m_fontPtr);
	m_information.setStyle(sf::Text::Italic);
	m_information.setCharacterSize(14);
	m_information.setFillColor(sf::Color::White);

	m_counter.setFont(*m_context.m_fontPtr);
	m_counter.setCharacterSize(12);
	m_counter.setFillColor(sf::Color::Yellow);

	createCellsIP();
	setItems();
}

// inventory.cpp
void Inventory::eraseFromOwned(ItemEntity* item) {
	if (!item)
		return;

	std::erase_if(m_ownedItems,
		[item](const auto& uptr) { return uptr.get() == item; });
}


sf::IntRect Inventory::getPanelRect() const {
	return sf::IntRect(m_screenCoord.x, m_screenCoord.y,
		static_cast<int>(m_panelRect.width),
		static_cast<int>(m_panelRect.height));
}

// =========================================================================
// Создание ячеек
// =========================================================================

void Inventory::createCellsIP() {
	m_helmetCell = Cell(m_screenCoord.x + 135, m_screenCoord.y + 5, 52, 52);
	m_weaponsCell = Cell(m_screenCoord.x + 19, m_screenCoord.y + 76, 55, 83);
	m_armorCell = Cell(m_screenCoord.x + 135, m_screenCoord.y + 77, 55, 83);
	m_shieldCell = Cell(m_screenCoord.x + 250, m_screenCoord.y + 77, 55, 83);
	m_amuletCell = Cell(m_screenCoord.x + 206, m_screenCoord.y + 34, 26, 26);
	m_leftRingCell = Cell(m_screenCoord.x + 48, m_screenCoord.y + 178, 26, 26);
	m_rightRingCell = Cell(m_screenCoord.x + 248, m_screenCoord.y + 178, 26, 26);

	m_cellIP.reserve(m_maxRowIP);
	for (int row = 0; row < m_maxRowIP; ++row) {
		std::vector<Cell> tempVect;
		tempVect.reserve(m_maxColIP);
		for (int col = 0; col < m_maxColIP; ++col)
			tempVect.emplace_back(m_screenCoord.x + col * 29 + 18, m_screenCoord.y + row * 29 + 222);
		m_cellIP.push_back(std::move(tempVect));
	}
}

// =========================================================================
// Первоначальное заполнение
// =========================================================================

void Inventory::setItems() {
	m_inventoryPanelMap.clear();
	m_controlPanelMap.clear();

	// Деньги — всегда в первую ячейку нижнего ряда
	ItemEntity* cash = createItem("Small Gold");
	if (cash) {
		cash->setAmount(100);   // TODO: сумма придёт из CSV/лута
		placeCash(cash);
	}

	setInventory(createItem("Short Bow"));
	setInventory(createItem("Rags"));
	setInventory(createItem("Small Axe"));
	setInventory(createItem("HealthPotion"));
	setInventory(createItem("ManaPotion"));
}

// =========================================================================
// Поиск по типу
// =========================================================================

bool Inventory::findWeapon(EntityType type) const {
	return type == EntityType::type_bow
		|| type == EntityType::type_axe
		|| type == EntityType::type_sword
		|| type == EntityType::type_mace
		|| type == EntityType::type_staff;
}

bool Inventory::findCloseCombatWeapons(EntityType type) const {
	return type == EntityType::type_axe
		|| type == EntityType::type_sword
		|| type == EntityType::type_mace
		|| type == EntityType::type_staff
		|| type == EntityType::type_shield;
}

bool Inventory::findArmor(EntityType type) const {
	return type == EntityType::type_lightArmor
		|| type == EntityType::type_middleArmor
		|| type == EntityType::type_heavyArmor;
}

// Подбор предмета из мира: размещает по правилам setInventory,
// при успехе забирает владение. При неудаче предмет остаётся в мире
bool Inventory::pickUpFromWorld(ItemEntity* item) {
	if (!item || item->isInInventory())
		return false;   // уже в инвентаре или надет

	auto* setter = m_context.m_assetSetterPtr;
	if (!setter)
		return false;

	auto& items = setter->m_items;
	auto it = std::find_if(items.begin(), items.end(),
		[item](const auto& up) { return up.get() == item; });
	if (it == items.end())
		return false;   // предмет не лежит в мире

	// Сначала пробуем разместить: setInventory при неудаче ничего не меняет
	if (!setInventory(item))
		return false;   // нет места — предмет остаётся лежать

	// Размещение удалось — переводим владение из мира в инвентарь
	item->setShowItem(false);
	adoptItem(std::move(*it));
	items.erase(it);

	if (m_context.m_controlPanelPtr)
		m_context.m_controlPanelPtr->playItemSound(item);

	return true;
}


// =========================================================================
// Автоматическое размещение предметов
// =========================================================================

bool Inventory::setInventory(ItemEntity* item) {
	if (!item)
		return false;

	// Сначала специальные места: деньги и слоты снаряжения
	if (tryEquipItem(item))
		return true;

	const auto* stats = item->getItemStats();
	if (!stats)
		return false;

	// 1-клеточные → командная панель, пока там есть место
	if (stats->m_neededCells == 1) {
		if (m_context.m_controlPanelPtr && m_context.m_controlPanelPtr->addItemToFreeCell(item))
			return true;
		// Панель заполнена — нижняя строка инвентаря
		for (int i = 0; i < m_maxColIP; ++i) {
			if (m_cellIP[3][i].m_free) {
				m_inventoryPanelMap.emplace(item, m_cellIP[3][i].m_cellRect);   // след 1×1 = rect клетки
				m_cellIP[3][i].m_free = false;
				return true;
			}
		}
		return false;
	}

	// Многоклеточные → общая сетка. Размер следа — общий хелпер
	int rows = 0, cols = 0;
	if (!getFootprintSize(stats->m_neededCells, rows, cols))
		return false;   // неизвестный размер — размещать нельзя

	// Первый якорь, где след ложится целиком. В карту пишем rect ВСЕГО
	// следа: левый верхний угол — якорная клетка, размер — след целиком.
	// Очистка находит якорь по совпадению левого верхнего угла
	for (int row = 0; row + rows <= m_maxRowIP; ++row) {
		for (int col = 0; col + cols <= m_maxColIP; ++col) {
			if (!canPlaceFootprint(row, col, rows, cols))
				continue;

			occupyFootprint(row, col, rows, cols, false);
			m_inventoryPanelMap.emplace(item, sf::IntRect(
				m_cellIP[row][col].m_cellRect.left,
				m_cellIP[row][col].m_cellRect.top,
				static_cast<int>(m_cellIP[row][col].m_cellRect.width) * cols,
				static_cast<int>(m_cellIP[row][col].m_cellRect.height) * rows));
			return true;
		}
	}
	return false;
}

// =========================================================================
// Специальные места: деньги и слоты снаряжения
// =========================================================================

bool Inventory::tryEquipItem(ItemEntity* item) {
	if (!item) return false;

	// Деньги — всегда в первую ячейку нижнего ряда
	/*if (item->getType() == EntityType::type_cash)
		return placeCash(item);*/

	return setCurrentEquipment(item, &m_helmetCell)
		|| setCurrentEquipment(item, &m_weaponsCell)
		|| setCurrentEquipment(item, &m_armorCell)
		|| setCurrentEquipment(item, &m_shieldCell)
		|| setCurrentEquipment(item, &m_amuletCell)
		|| setCurrentEquipment(item, &m_leftRingCell)
		|| setCurrentEquipment(item, &m_rightRingCell);
}

bool Inventory::placeCash(ItemEntity* item) {
	if (!item) return false;
	if (item->getType() != EntityType::type_gold)   // подставь свои имена метода и константы
		return false;                   // не золото — путь предмету в addItemToFreeCell

	Cell& cell = m_cellIP[3][0];        // первая ячейка нижнего ряда

	// Слияние: в ячейке уже лежит золото — прибавляем сумму и убираем дубликат
	if (!cell.m_free) {
		for (auto& [existing, rect] : m_inventoryPanelMap) {
			if (rect == cell.m_cellRect) {
				if (existing->getType() == EntityType::type_gold) {
					existing->setAmount(existing->getAmount() + item->getAmount());
					return true;        // размещение состоялось — в одну стопку
				}
				return false;           // ячейку занял не-золото — денег туда не кладём
			}
		}
		return false;                   // ячейка занята, но владелец не найден в карте
	}

	// Свободно — занимаем ячейку и регистрируем предмет
	cell.m_free = false;
	m_inventoryPanelMap.emplace(item, cell.m_cellRect);
	return true;
}

bool Inventory::addGold(int amount) {
	if (!m_cash || amount <= 0) return false;
	m_cash->setAmount(m_cash->getAmount() + amount);
	return true;
}

bool Inventory::spendGold(int amount) {
	if (!m_cash || amount <= 0 || m_cash->getAmount() < amount)
		return false;                       // денег не хватает — покупка отменяется
	m_cash->setAmount(m_cash->getAmount() - amount);
	return true;
}


bool Inventory::setCurrentEquipment(ItemEntity* item, Cell* cell) {
	if (!item || !cell) return false;
	if (!checkCorrespondenceCells(item, cell) || !cell->m_free || !canPlaceItem(item))
		return false;

	item->setInInventory(true);
	m_inventoryPanelMap.emplace(item, cell->m_cellRect);
	cell->m_free = false;
	
	Player* player = m_context.m_playerPtr;
	if (!player)
		return true;   // предмет размещён, снаряжение обновится, когда игрок появится

	auto& eq = player->getEquipment();

	if (&m_helmetCell == cell) {
		eq.m_helmet = item;
		eq.m_helmet->setDressed(true);
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_helmet);
	}
	else if (&m_weaponsCell == cell) {
		setTwoHandedWeapons(item, true);
		eq.m_weapon = item;
		eq.m_weapon->setDressed(true);
		// TODO: m_context.m_animHolderPtr->changeAnimationType();
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_weapon);
	}
	else if (&m_armorCell == cell) {
		eq.m_armor = item;
		eq.m_armor->setDressed(true);
		// TODO: m_context.m_animHolderPtr->changeAnimationType();
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_armor);
	}
	else if (&m_shieldCell == cell) {
		eq.m_shield = item;
		eq.m_shield->setDressed(true);
		// TODO: m_context.m_animHolderPtr->changeAnimationType();
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_shield);
	}
	else if (&m_amuletCell == cell) {
		eq.m_amulet = item;
		eq.m_amulet->setDressed(true);
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_amulet);
	}
	else if (&m_leftRingCell == cell) {
		eq.m_leftRing = item;
		eq.m_leftRing->setDressed(true);
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_leftRing);
	}
	else if (&m_rightRingCell == cell) {
		eq.m_rightRing = item;
		eq.m_rightRing->setDressed(true);
		// TODO: m_context.m_animHolderPtr->recalculateData(eq.m_rightRing);
	}

	return true;
}
// Проверяет, подходит ли предмет для указанной ячейки экипировки
bool Inventory::checkCorrespondenceCells(const ItemEntity* item, const Cell* cell) const {
	if (!item || !cell) return false;

	auto type = item->getType();
	if (type == EntityType::type_helmet && &m_helmetCell == cell) return true;
	if (findWeapon(type) && &m_weaponsCell == cell) return true;
	if (findArmor(type) && &m_armorCell == cell) return true;
	if (type == EntityType::type_shield && &m_shieldCell == cell) return true;
	if (type == EntityType::type_amulet && &m_amuletCell == cell) return true;
	if (type == EntityType::type_ring && (&m_leftRingCell == cell || &m_rightRingCell == cell)) return true;
	return false;
}

// Проверяет, соответствие характеристик игрока предмету экипировки
bool Inventory::canPlaceItem(ItemEntity* item) const {
	if (!item) return false;

	Player* player = m_context.m_playerPtr;
	if (!player) return true;   // защита от nullptr: без игрока требования не проверяем

	const auto* stats = item->getItemStats();
	if (!stats) return false;   // если статистики нет — предмет нельзя экипировать

	const auto& playerStats = player->getStats();

	if (playerStats.m_strength < stats->m_needStrength) return false;
	if (playerStats.m_dexterity < stats->m_needDexterity) return false;
	if (playerStats.m_magic < stats->m_needMagic) return false;
	return true;
}

// =========================================================================
// Двуручное оружие
// =========================================================================

// Обновляет «тень» двуручного оружия в ячейке щита:
// add == true  — создать клон и занять ячейку;
// add == false — удалить клон и освободить ячейку.
void Inventory::setTwoHandedWeapons(ItemEntity* item, bool add) {
	if (!item) return;

	if (!item->isTwoHandedWeapon()) return;

	if (add) {
		if (!m_shieldCell.m_free) return;   // двойное надевание или там щит

		const auto* itemData = ItemRegistry::getInstance().getByName(item->getID());
		if (!itemData) return;

		auto clone = std::make_unique<ItemEntity>(m_context, itemData);
		clone->setInInventory(true);

		ItemEntity* raw = clone.get();
		m_ownedItems.push_back(std::move(clone));
		m_inventoryPanelMap.emplace(raw, m_shieldCell.m_cellRect);

		m_shieldCell.m_free = false;
	}
	else {
		// Ищем клон в ячейке щита
		ItemEntity* toRemove = nullptr;
		for (const auto& [key, val] : m_inventoryPanelMap) {
			if (val == m_shieldCell.m_cellRect) {
				toRemove = key;
				break;
			}
		}
		if (toRemove) {
			m_inventoryPanelMap.erase(toRemove);
			eraseFromOwned(toRemove);   // клон умирает вместе с оружием
		}
		m_shieldCell.m_free = true;
	}
}

// =========================================================================
// Ручное размещение
// =========================================================================

bool Inventory::manageCurrentItems(ItemEntity* item, Cell* cell) {
	return addToCell(item, &m_helmetCell)
		|| addToCell(item, &m_weaponsCell)
		|| addToCell(item, &m_armorCell)
		|| addToCell(item, &m_shieldCell)
		|| addToCell(item, &m_amuletCell)
		|| addToCell(item, &m_leftRingCell)
		|| addToCell(item, &m_rightRingCell)
		|| addToSharedCell(item, cell);
}

// Добавляем предмет в экипировку. Cell формируется в findCellUnderCursor
bool Inventory::addToCell(ItemEntity* item, Cell* cell) {
	if (!item || !cell)
		return false;

	// Позиция мыши и клик приходят от обработчика: сюда вызываем только
	// когда курсор стоит над этой ячейкой. Остаются проверки предмета
	// и состояния ячейки
	if (!checkCorrespondenceCells(item, cell) || !cell->m_free || !canPlaceItem(item))
		return false;

	// Предмет гарантированно разместится — он больше не в руке
	if (m_context.m_controlPanelPtr)
		m_context.m_controlPanelPtr->releaseEntity();

	item->setInInventory(true);
	m_inventoryPanelMap[item] = cell->m_cellRect;   // перезапись: работает и при переносе между ячейками
	cell->m_free = false;

	if (m_context.m_controlPanelPtr)
		m_context.m_controlPanelPtr->playItemSound(item);

	Player* player = m_context.m_playerPtr;
	if (!player)
		return true;   // предмет размещён, снаряжение обновится, когда игрок появится

	auto& eq = player->getEquipment();

	if (&m_helmetCell == cell) {
		eq.m_helmet = item;
		eq.m_helmet->setDressed(true);
		// TODO: recalculateData
	}
	else if (&m_weaponsCell == cell) {
		rearrangeItem(item);              // 1. был щит — снимаем и убираем его, ячейка щита освободится
		setTwoHandedWeapons(item, true);  // 2. теперь на пустую ячейку ставится клон

		eq.m_weapon = item;
		eq.m_weapon->setDressed(true);
		// TODO: changeAnimationType + recalculateData
	}
	else if (&m_armorCell == cell) {
		eq.m_armor = item;
		eq.m_armor->setDressed(true);
		// TODO: changeAnimationType + recalculateData
	}
	else if (&m_shieldCell == cell) {
		eq.m_shield = item;
		eq.m_shield->setDressed(true);
		// TODO: changeAnimationType + recalculateData
	}
	else if (&m_amuletCell == cell) {
		eq.m_amulet = item;
		eq.m_amulet->setDressed(true);
	}
	else if (&m_leftRingCell == cell) {
		eq.m_leftRing = item;
		eq.m_leftRing->setDressed(true);
	}
	else if (&m_rightRingCell == cell) {
		eq.m_rightRing = item;
		eq.m_rightRing->setDressed(true);
	}

	return true;
}

// Размещает предмет в ячейке без проверок: вызывающий гарантирует,
// что проверки уже пройдены (или они не нужны по логике вызова).
bool Inventory::releaseItem(ItemEntity* item, Cell* cell) {
	if (!item || !cell) return false;

	// Предмет больше не в руке курсора
	if (m_context.m_controlPanelPtr)
		m_context.m_controlPanelPtr->releaseEntity();

	item->setInInventory(true);

	// Rect в карте = ВЕСЬ след. Клетка здесь всегда из общей сетки,
	// но на всякий случай ищем её по адресу: нашли — строим полный
	// след, не нашли (слот экипировки) — оставляем rect клетки как есть
	sf::IntRect mapRect = cell->m_cellRect;
	for (int row = 0; row < m_maxRowIP; ++row) {
		for (int col = 0; col < m_maxColIP; ++col) {
			if (cell != &m_cellIP[row][col])
				continue;

			if (const auto* stats = item->getItemStats()) {
				int rows = 0, cols = 0;
				if (getFootprintSize(stats->m_neededCells, rows, cols)) {
					mapRect = sf::IntRect(
						cell->m_cellRect.left,
						cell->m_cellRect.top,
						static_cast<int>(cell->m_cellRect.width) * cols,
						static_cast<int>(cell->m_cellRect.height) * rows);
				}
			}
			break;
		}
	}

	m_inventoryPanelMap[item] = mapRect;   // [] перезаписывает запись при переносе
	cell->m_free = false;
	rearrangeItem(item);

	if (m_context.m_controlPanelPtr)
		m_context.m_controlPanelPtr->playItemSound(item);

	return true;
}

// Добавляем предметы в общие ячейки
// Добавляем предмет в общую сетку. cell — клетка под курсором,
// найденная findCellUnderCursor; служит якорем следа предмета
bool Inventory::addToSharedCell(ItemEntity* item, Cell* cell) {
	if (!item || !cell)
		return false;

	const auto* stats = item->getItemStats();
	if (!stats)
		return false;

	// cell должна быть из общей сетки — находим её индексы сравнением адресов
	int anchorRow = -1, anchorCol = -1;
	for (int row = 0; row < m_maxRowIP; ++row) {
		for (int col = 0; col < m_maxColIP; ++col) {
			if (cell == &m_cellIP[row][col]) {
				anchorRow = row;
				anchorCol = col;
			}
		}
	}
	if (anchorRow < 0)
		return false;   // клетка не из общей сетки — размещать некуда

	// Размер следа предмета
	int rows = 0, cols = 0;
	switch (stats->m_neededCells) {
	case 1: rows = 1; cols = 1; break;
	case 3: rows = 3; cols = 1; break;
	case 4: rows = 2; cols = 2; break;
	case 6: rows = 3; cols = 2; break;
	default: return false;   // неизвестный размер — размещать нельзя
	}

	// След должен целиком поместиться в сетку от этой якорной клетки
	if (anchorRow + rows > m_maxRowIP || anchorCol + cols > m_maxColIP)
		return false;
	if (!canPlaceFootprint(anchorRow, anchorCol, rows, cols))
		return false;

	occupyFootprint(anchorRow, anchorCol, rows, cols, false);
	return releaseItem(item, cell);
}
bool Inventory::getFootprintSize(int neededCells, int& rows, int& cols) const {
	switch (neededCells) {
	case 1: rows = 1; cols = 1; return true;
	case 3: rows = 3; cols = 1; return true;
	case 4: rows = 2; cols = 2; return true;
	case 6: rows = 3; cols = 2; return true;
	default: return false;
	}
}

// Освобождает след предмета по rect'у из карты: якорь — клетка,
// совпадающая по левому верхнему углу
void Inventory::clearFootprint(const sf::IntRect& footprintRect, const ItemEntity* item) {
	int rows = 0, cols = 0;
	const auto* stats = item ? item->getItemStats() : nullptr;
	if (!stats || !getFootprintSize(stats->m_neededCells, rows, cols))
		return;

	for (int row = 0; row < m_maxRowIP; ++row) {
		for (int col = 0; col < m_maxColIP; ++col) {
			if (m_cellIP[row][col].m_cellRect.left != footprintRect.left
				|| m_cellIP[row][col].m_cellRect.top != footprintRect.top)
				continue;   // не левый верхний угол следа

			occupyFootprint(row, col, rows, cols, true);
			break;
		}
	}
}



// Свободны ли все клетки следа (rows x cols) с якорем в (row, col)
bool Inventory::canPlaceFootprint(int row, int col, int rows, int cols) const {
	for (int r = 0; r < rows; ++r)
		for (int c = 0; c < cols; ++c)
			if (!m_cellIP[row + r][col + c].m_free)
				return false;
	return true;
}

// Занять или освободить все клетки следа. free=true — когда будем убирать предмет из инвентаря
void Inventory::occupyFootprint(int row, int col, int rows, int cols, bool free) {
	for (int r = 0; r < rows; ++r)
		for (int c = 0; c < cols; ++c)
			m_cellIP[row + r][col + c].m_free = free;
}

// Автоматическое размещение предмета в общей сетке: ищет первое свободное
// место нужного размера сверху-слева. Мышь не проверяется — вызывается,
// когда предмет подбирается из мира, а не раскладывается игроком вручную.
bool Inventory::autoAdditionToSharedCells(ItemEntity* item) {
	if (!item) return false;

	const auto* stats = item->getItemStats();
	if (!stats) return false;

	int rows = 0, cols = 0;
	if (!getFootprintSize(stats->m_neededCells, rows, cols))
		return false;

	for (int row = 0; row + rows <= m_maxRowIP; ++row) {
		for (int col = 0; col + cols <= m_maxColIP; ++col) {
			if (!canPlaceFootprint(row, col, rows, cols))
				continue;

			occupyFootprint(row, col, rows, cols, false);
			return releaseItem(item, &m_cellIP[row][col]);
		}
	}
	return false;
}

// Автоматичеки убирает щит, если берётся двуручное оружие
void Inventory::rearrangeItem(ItemEntity* item) {
	if (!item || !item->isTwoHandedWeapon()) return;
	if (m_shieldCell.m_free) return;

	Player* player = m_context.m_playerPtr;
	if (!player) return;

	auto& eq = player->getEquipment();
	if (!eq.m_shield) return;

	ItemEntity* oldShield = eq.m_shield;

	// 1. Снимаем щит с персонажа
	oldShield->setInInventory(false);
	oldShield->setDressed(false);
	eq.m_shield = nullptr;

	// 2. Освобождаем слот и убираем запись из карты
	m_shieldCell.m_free = true;
	m_inventoryPanelMap.erase(oldShield);

	// 3. Пробуем убрать щит в общую сетку
	if (autoAdditionToSharedCells(oldShield))
		return;

	// 4. Не влез — выбрасываем в мир. Перенос владения: инвентарь → AssetSetter
	auto& carried = m_ownedItems;
	auto it = std::find_if(carried.begin(), carried.end(),
		[oldShield](const auto& up) { return up.get() == oldShield; });
	if (it == carried.end())
		return;   // щит не принадлежит инвентарю — страховка, ничего не переносим

	// Позиция и запуск — та же арифметика, что в dropCarriedItem
	const sf::Vector2f playerPos = player->getPosition();
	oldShield->setPosition(playerPos.x, playerPos.y - 100.f);

	static std::mt19937 rng(std::random_device{}());
	static std::uniform_real_distribution<float> distSpeed(20.f, 50.f);
	static std::uniform_int_distribution<int> distSign(0, 1);
	const float dirX = (distSign(rng) == 0 ? -1.f : 1.f) * distSpeed(rng);
	oldShield->launch({ dirX, 0.f });

	oldShield->setShowItem(true);

	if (m_context.m_assetSetterPtr) {
		m_context.m_assetSetterPtr->m_items.push_back(std::move(*it));
		carried.erase(it);
	}
}

// =========================================================================
// Информация и использование
// =========================================================================
ItemEntity* Inventory::getInfoIP() const {
	if (!m_isOpen)
		return nullptr;

	sf::Vector2i mousePos(0, 0);
	if (m_context.m_mouseHandlerPtr)
		mousePos = sf::Vector2i(m_context.m_mouseHandlerPtr->getMouseScreenPos());

	for (const auto& [item, rect] : m_inventoryPanelMap)
		if (item && rect.contains(mousePos.x, mousePos.y))
			return item;

	return nullptr;
}

void Inventory::useItemIP(const sf::Vector2i& mousePos) {
	// mousePos приходит из handleRightClick — экранные пиксели.
	// Кромку нажатия ПКМ гарантирует обработчик: сюда вызываем
	// один раз на нажатие

	ItemEntity* usedItem = nullptr;
	sf::IntRect usedRect;

	for (auto& [item, rect] : m_inventoryPanelMap) {
		if (!rect.contains(mousePos.x, mousePos.y))
			continue;
		if (!canPlaceItem(item))
			continue;

		const auto type = item->getType();
		if (type != EntityType::type_potion
			&& type != EntityType::type_scroll
			&& type != EntityType::type_book)
			continue;

		// use() возвращает false, если предмет не потратился:
		// зелье не нужно (здоровье и мана полные) или свиток
		// не сработал. Стопку в этом случае не трогаем
		if (!item->use())
			continue;

		usedItem = item;
		usedRect = rect;
		break;
	}

	if (!usedItem)
		return;

	// Стопка: одна порция потрачена. Запись в карте и клетки
	// не трогаем — ячейки всё ещё заняты предметом
	if (usedItem->m_count > 1) {
		--usedItem->m_count;
		return;
	}

	// Последняя единица — предмет израсходован полностью.
	// Освобождаем весь след: по якорному rect находим клетку и снимаем
	// занятость со всех клеток следа. rect.intersects не годится —
	// соседние клетки примыкают вплотную, но не пересекаются
	clearFootprint(usedRect, usedItem);

	// Предмет израсходован — убираем из карты и из владеющего вектора
	m_inventoryPanelMap.erase(usedItem);
	eraseFromOwned(usedItem);
}

// Определяет что ячейка относится к экипировке
bool Inventory::isEquipmentCell(const Cell* cell) const {
	return cell && (cell == &m_weaponsCell || cell == &m_shieldCell ||
		cell == &m_helmetCell || cell == &m_armorCell ||
		cell == &m_amuletCell || cell == &m_leftRingCell || cell == &m_rightRingCell);
}


// =========================================================================
// Настройка инвентаря (взять / положить / выброс реализован в ControlPanel::dropCarriedItem)
// =========================================================================

void Inventory::setupInventoryIP(const sf::Vector2i& mousePos) {
	
	ControlPanel* panel = m_context.m_controlPanelPtr;
	if (!panel)
		return;

	// ── В руке что-то есть: пробуем положить ─────────────────────────
	if (ItemEntity* carried = panel->getGlobalEntity()) {
		Cell* cell = findCellUnderCursor(mousePos);
		if (cell) {
			if (isEquipmentCell(cell))
				addToCell(carried, cell);          // слот снаряжения
			else
				addToSharedCell(carried, cell);    // общая сетка: клетка — якорь
		}
		// cell == nullptr — курсор над панелью между клетками:
		// предмет остаётся в руке, клик всё равно съеден
		return;
	}

	// ── Рука пуста: берём предмет под курсором ────────────────────────
	for (auto it = m_inventoryPanelMap.begin(); it != m_inventoryPanelMap.end(); ++it) {
		ItemEntity* item = it->first;
		const sf::IntRect& rect = it->second;

		if (!rect.contains(mousePos.x, mousePos.y)) continue;
		if (item->getType() == EntityType::type_cash) continue;          // деньги не поднимают из ячейки
		if (rect == m_shieldCell.m_cellRect && item->isTwoHandedWeapon()) continue;

		panel->playItemSound(item);
		panel->setGlobalEntity(item);
		item->setInInventory(false);

		Player* player = m_context.m_playerPtr;
		if (!player) return;
		auto& eq = player->getEquipment();

		if (rect == m_weaponsCell.m_cellRect) {
			setTwoHandedWeapons(item, false);
			m_weaponsCell.m_free = true;
			eq.m_weapon = nullptr;
			// TODO: m_context.m_animHolderPtr->recalculateData(item);
			// TODO: changeAnimationType — вернуть анимацию без оружия
		}
		else if (rect == m_shieldCell.m_cellRect) {
			m_shieldCell.m_free = true;
			eq.m_shield = nullptr;
			// TODO: changeAnimationType
		}
		else if (rect == m_helmetCell.m_cellRect) {
			m_helmetCell.m_free = true;
			eq.m_helmet = nullptr;
			// TODO: recalculateData / changeAnimationType
		}
		else if (rect == m_armorCell.m_cellRect) {
			m_armorCell.m_free = true;
			eq.m_armor = nullptr;
			// TODO: recalculateData / changeAnimationType
		}
		else if (rect == m_amuletCell.m_cellRect) {
			m_amuletCell.m_free = true;
			eq.m_amulet = nullptr;
			// TODO: recalculateData
		}
		else if (rect == m_leftRingCell.m_cellRect) {
			m_leftRingCell.m_free = true;
			eq.m_leftRing = nullptr;
			// TODO: recalculateData
		}
		else if (rect == m_rightRingCell.m_cellRect) {
			m_rightRingCell.m_free = true;
			eq.m_rightRing = nullptr;
			// TODO: recalculateData
		}
		else {
			// Общая сетка — освобождаем весь след предмета
			clearFootprint(rect, item);
		}
		// Из владения не удаляем — предмет теперь «в руке», запись из карты стираем
		m_inventoryPanelMap.erase(it);
		break;
	}
}

// Ищет ячейку (слот или общую сетку) под курсором. nullptr — курсор мимо интерфейса
Inventory::Cell* Inventory::findCellUnderCursor(const sf::Vector2i& mousePos) {
	if (m_weaponsCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_weaponsCell;
	if (m_shieldCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_shieldCell;
	if (m_helmetCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_helmetCell;
	if (m_armorCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_armorCell;
	if (m_amuletCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_amuletCell;
	if (m_leftRingCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_leftRingCell;
	if (m_rightRingCell.m_cellRect.contains(mousePos.x, mousePos.y)) return &m_rightRingCell;

	for (int row = 0; row < m_maxRowIP; ++row)
		for (int col = 0; col < m_maxColIP; ++col)
			if (m_cellIP[row][col].m_cellRect.contains(mousePos.x, mousePos.y))
				return &m_cellIP[row][col];

	return nullptr;
}



// =========================================================================
// Удаление изношенных предметов
// =========================================================================

void Inventory::deleteUsedItems() {
	Player* player = m_context.m_playerPtr;
	if (!player) return;

	auto& eq = player->getEquipment();

	// Предмет изношен — убираем из карты и владеющего вектора, освобождаем ячейку
	auto checkAndRemove = [&](ItemEntity*& equipped, Cell* cell) -> bool {
		if (!equipped) return false;

		const auto* stats = equipped->getItemStats();
		if (!stats || stats->m_durability > 0) return false;

		// Всё, что понадобится после уничтожения, — запоминаем заранее
		const auto name = equipped->getName();

		m_inventoryPanelMap.erase(equipped);   // сначала карта: там сырой указатель
		eraseFromOwned(equipped);              // затем владение — объект уничтожен

		equipped = nullptr;
		if (cell) cell->m_free = true;

		// TODO: m_context.m_controlPanelPtr->singlePlayback(
		// 	"Resources/Sound/player/item_unusable.wav");
		// player->addMessage(L"У предмета " + name + L" закончилась прочность");
		return true;
	};

	// Двуручное оружие ломается — вместе с ним умирает клон из ячейки щита
	if (eq.m_weapon && eq.m_weapon->isTwoHandedWeapon()
		&& eq.m_weapon->getItemStats() && eq.m_weapon->getItemStats()->m_durability == 0) {

		const auto weaponName = eq.m_weapon->getName();

		// Клон удаляет та же функция, которая его создала
		setTwoHandedWeapons(eq.m_weapon, false);

		m_inventoryPanelMap.erase(eq.m_weapon);
		eraseFromOwned(eq.m_weapon);
		eq.m_weapon = nullptr;

		// TODO: m_context.m_controlPanelPtr->singlePlayback(
		// 	"Resources/Sound/player/item_unusable.wav");
		// player->addMessage(L"У предмета " + weaponName + L" закончилась прочность");
		// TODO: changeAnimationType — вернуть анимацию без оружия
	}
	else if (checkAndRemove(eq.m_weapon, &m_weaponsCell)) {
		// TODO: changeAnimationType — вернуть анимацию без оружия
	}

	checkAndRemove(eq.m_shield, &m_shieldCell);
	checkAndRemove(eq.m_helmet, &m_helmetCell);
	if (checkAndRemove(eq.m_armor, &m_armorCell)) {
		// TODO: changeAnimationType
	}
	checkAndRemove(eq.m_amulet, nullptr);
	checkAndRemove(eq.m_leftRing, nullptr);
	checkAndRemove(eq.m_rightRing, nullptr);
}

void Inventory::toggle() {
	if (m_isOpen) {
		// Панель закрывается — предмет из руки нельзя оставлять «висеть»
		ControlPanel* panel = m_context.m_controlPanelPtr;
		if (panel && panel->getGlobalEntity()) {
			if (!autoAdditionToSharedCells(panel->getGlobalEntity()))
				panel->dropCarriedItem();   // нет места в сетке — выбрасываем в мир
		}
	}
	m_isOpen = !m_isOpen;
}

// =========================================================================
// Update
// =========================================================================
void Inventory::update() {}

void Inventory::render() {
	if (!m_isOpen)
		return;

	if (!m_context.m_windowPtr)
		return;
	sf::RenderWindow* window = m_context.m_windowPtr->getRenderWindow();
	if (!window)
		return;

	// Панель: экранные пиксели → координаты вида по умолчанию
	window->setView(window->getDefaultView());
	window->draw(m_sprite);

	// Подсветка занятых клеток общей сетки (полупрозрачный красный).
	// Рисуем до иконок предметов: они должны оставаться видимыми
	const sf::Color busyColor(255, 0, 0, 96);   // прозрачность ~38%
	for (int row = 0; row < m_maxRowIP; ++row) {
		for (int col = 0; col < m_maxColIP; ++col) {
			if (m_cellIP[row][col].m_free)
				continue;

			const sf::IntRect& r = m_cellIP[row][col].m_cellRect;
			sf::RectangleShape highlight(
				sf::Vector2f(static_cast<float>(r.width), static_cast<float>(r.height)));
			highlight.setPosition(static_cast<float>(r.left), static_cast<float>(r.top));
			highlight.setFillColor(busyColor);
			window->draw(highlight);
		}
	}


	// Предметы поверх панели
	for (auto& [item, rect] : m_inventoryPanelMap) {
		if (!item)
			continue;

		const sf::Vector2f pos = window->mapPixelToCoords(sf::Vector2i(rect.left, rect.top));
		item->drawIcon(*window, pos);

		const bool isGold = (item->getType() == EntityType::type_gold);
		if (!isGold && item->m_count <= 1)
			continue;   // не золото и не стопка — счётчик не нужен

		// Локальная копия: настройки поля класса не перетекают из кадра в кадр
		sf::Text counter = m_counter;

		// Золото — сумма, стопки — количество
		counter.setString(isGold
			? sf::String(std::to_wstring(item->getAmount()))
			: sf::String(std::to_string(item->m_count)));

		// Анкер — правый нижний угол текста
		const sf::FloatRect bounds = counter.getLocalBounds();
		counter.setOrigin(bounds.left + bounds.width,
			bounds.top + bounds.height);

		// Отступ 2px от правого нижнего угла ячейки
		counter.setPosition(pos.x + static_cast<float>(rect.width) - 2.f,
			pos.y + static_cast<float>(rect.height) - 2.f);
		window->draw(counter);
	}
}

