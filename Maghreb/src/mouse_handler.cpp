#include "main/mouse_handler.hpp"
#include "main/asset_setter.hpp"
#include "entities/entity.hpp"
#include "objects/item_entity.hpp"
#include "panels/control_panel.hpp"
#include "panels/inventory.hpp"
#include "entities/player.hpp"
#include <iostream>

MouseHandler::MouseHandler(SharedContext& context)
	: m_context(context)
{
	std::cerr << "[INFO] MouseHandler created\n";
}

MouseHandler::~MouseHandler() {
	std::cerr << "[INFO] MouseHandler destroyed\n";
}

// Просто берём позицию мыши относительно экрана (работает всегда)
sf::Vector2i MouseHandler::getPixelPos() const {
	if (!m_context.m_renderWindowPtr)
		return { 0, 0 };
	return sf::Mouse::getPosition(*m_context.m_renderWindowPtr);
}

sf::Vector2f MouseHandler::getMouseScreenPos() const {
	const sf::Vector2i pixel = getPixelPos();
	return sf::Vector2f(static_cast<float>(pixel.x), static_cast<float>(pixel.y));
}

// Переводим экранные пиксели в координаты игрового мира через камеру
sf::Vector2f MouseHandler::pixelToWorld(const sf::Vector2i& mousePos) const {
	// Проверяем то, что реально используем ниже: окно отрисовки и вид
	if (!m_context.m_renderWindowPtr || !m_context.m_view) {
		std::cerr << "[WARNING] MouseHandler::pixelToWorld called without valid window/view. Using raw pixel coords.\n";
		return { static_cast<float>(mousePos.x), static_cast<float>(mousePos.y) };
	}
	const sf::View& view = *m_context.m_view;
	// mapPixelToCoords уже учитывает вид, который установлен на окне
	return m_context.m_renderWindowPtr->mapPixelToCoords(mousePos, view);
}


// Удобная обертка: сразу получить мировые координаты курсора
sf::Vector2f MouseHandler::getMouseWorldPos() const {
	return pixelToWorld(getPixelPos());
}

// Универсальная проверка «курсор над панелью» — по спрайту подложки
bool MouseHandler::isOverPanel(const sf::Vector2f& mouseScreenPos, 	const sf::Sprite& panelSprite) const
{
	return panelSprite.getGlobalBounds().contains(mouseScreenPos);
}

// Курсор над какой-либо из известных панелей?
bool MouseHandler::isOverAnyPanel(const sf::Vector2f& mouseScreenPos) const {
	if (m_context.m_controlPanelPtr &&
		isOverPanel(mouseScreenPos, m_context.m_controlPanelPtr->getPanelSprite()))
		return true;
	/*if (m_context.m_inventoryPtr &&
		isOverPanel(mouseScreenPos, m_context.m_inventoryPtr->getPanelSprite()))
		return true;
	if (m_context.m_statsPanelPtr &&
		isOverPanel(mouseScreenPos, m_context.m_statsPanelPtr->getPanelSprite()))
		return true;
	if (m_context.m_spellPanelPtr &&
		isOverPanel(mouseScreenPos, m_context.m_spellPanelPtr->getPanelSprite()))
		return true;*/
	return false;
}


// Обработка правой кнопки. Логика:
// 1) клик по ЛЮБОЙ панели съедается целиком — заклинание не кастуется;
// 2) предмет используется только если клик пришёлся точно по применимому
//    предмету в ячейке контрольной панели, а не по пустой ячейке или фону;
// 3) клик мимо всех панелей уходит в заклинание.
bool MouseHandler::handleRightClick() {
	const sf::Vector2i mouseScreenPos = getPixelPos();
	const sf::Vector2f mouseScreenFloat(static_cast<float>(mouseScreenPos.x), static_cast<float>(mouseScreenPos.y));

	// 1. Контрольная панель: единственная, кто умеет использовать предметы.
	//    «Что под курсором» уже вычислил ControlPanel::update в этом кадре.
	if (m_context.m_controlPanelPtr && isOverPanel(mouseScreenFloat, m_context.m_controlPanelPtr->getPanelSprite()))
	{
		ControlPanel* panel = m_context.m_controlPanelPtr;

		// === FIX === была ветка несомого предмета — без неё ПКМ в руке
		// молча съедался, а на несомый зелье на кнопку выпить не поднимешь
		if (panel->isCarrying())
			panel->dropCarriedItem();
		else {
			const bool itemUsed = panel->useItemsCP(mouseScreenPos, panel->getHoveredCPItem());
			std::cerr << (itemUsed
				? "[MOUSE] Right click: item used\n"
				: "[MOUSE] Right click consumed by control panel (no item)\n");
		}
		return true;
	}
	//
	//// 2. Остальные панели: клик по ним просто съедается, без действий
	//if (m_context.m_inventoryPtr &&
	//	isOverPanel(mouseScreenFloat, m_context.m_inventoryPtr->getPanelSprite()))
	//{
	//	std::cerr << "[MOUSE] Right click consumed by inventory panel\n";
	//	return true;
	//}

	//if (m_context.m_statsPanelPtr &&
	//	isOverPanel(mouseScreenFloat, m_context.m_statsPanelPtr->getPanelSprite()))
	//{
	//	std::cerr << "[MOUSE] Right click consumed by stats panel\n";
	//	return true;
	//}

	//if (m_context.m_spellPanelPtr &&
	//	isOverPanel(mouseScreenFloat, m_context.m_spellPanelPtr->getPanelSprite()))
	//{
	//	std::cerr << "[MOUSE] Right click consumed by spell panel\n";
	//	return true;
	//}

	//// 3. Клик мимо всех панелей — заклинание в точку мира
	//sf::Vector2f mouseWorldPos = getMouseWorldPos();
	//std::cerr << "[MOUSE] Right click, world pos: " << mouseWorldPos.x
	//	<< ", " << mouseWorldPos.y << "\n";

	//if (m_context.m_playerPtr) {
	//	m_context.m_playerPtr->castSpell(mouseWorldPos);
	//	return true;
	//}

	return false;
}

Entity* MouseHandler::findObjectInWorld(const sf::Vector2f& worldPos) const {
	if (!m_context.m_assetSetterPtr)
		return nullptr;

	const auto& objects = m_context.m_assetSetterPtr->m_obj;

	for (const auto& obj : objects) {
		if (obj && obj->contains(worldPos))
			return obj.get();
	}
	return nullptr;
}

// Главная функция обработки левого клика. Приоритет:
// 1) контрольная панель: несу предмет — кладу в свободную ячейку;
//    не несу — беру предмет из ячейки;
// 2) остальные панели — клик съедается (пока без действий);
// 3) мир: несу предмет — выбрасываю у ног игрока;
//    не несу — реакция объекта под курсором.
bool MouseHandler::handleLeftClick() {
	const sf::Vector2i mouseScreenPos = getPixelPos();
	const sf::Vector2f mouseScreenFloat(static_cast<float>(mouseScreenPos.x), static_cast<float>(mouseScreenPos.y));
	const sf::Vector2f mouseWorldPos = getMouseWorldPos();

	std::cerr << "[MOUSE] Left click, screen: " << mouseScreenPos.x << ", "
		<< mouseScreenPos.y << " | world: " << mouseWorldPos.x
		<< ", " << mouseWorldPos.y << "\n";

	// 1. Контрольная панель — взятие и размещение предметов
	if (m_context.m_controlPanelPtr && isOverPanel(mouseScreenFloat, m_context.m_controlPanelPtr->getPanelSprite()))
	{
		ControlPanel* panel = m_context.m_controlPanelPtr;

		if (panel->isCarrying()) {
			panel->placeItemCP(mouseScreenPos);   // не смог положить — так и несу дальше
		}
		else if (ItemEntity* item = panel->getHoveredCPItem()) {
			panel->takeItemFromCP(item);
		}
		return true;   // клик по панели съеден в любом случае
	}

	// 2. Остальные панели: съесть без действий
	if (isOverAnyPanel(mouseScreenFloat)) {
		std::cerr << "[MOUSE] Left click consumed by panel\n";
		return true;
	}

	// 3. Мир: несу предмет — выбрасываем, иначе реакция объекта
	if (m_context.m_controlPanelPtr && m_context.m_controlPanelPtr->isCarrying()) {
		m_context.m_controlPanelPtr->dropCarriedItem();
		return true;
	}

	Entity* hitObject = findObjectInWorld(mouseWorldPos);
	if (hitObject) {
		// Предметы обрабатывает контрольная панель: подбор со стопками.
		// Остальные сущности (ларцы и прочее) — через их реакцию
		if (ItemEntity* item = dynamic_cast<ItemEntity*>(hitObject))
		{
			if (m_context.m_controlPanelPtr) {
				if (m_context.m_controlPanelPtr->pickUpItemFromWorld(item))
					return true;
				std::cerr << "[MOUSE] Pickup failed (no free cell or multi-cell item)\n";
			}
			return true;   // клик принадлежит предмету, в мир его не пропускаем
		}

		hitObject->onMouseClick(mouseWorldPos);
		return true;
	}

	std::cerr << "[MOUSE] No object hit in m_obj.\n";
	return false;
}

