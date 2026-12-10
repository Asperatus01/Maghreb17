#include "main/mouse_handler.hpp"
#include "main/asset_setter.hpp"
#include "entities/entity.hpp"
#include "objects/item_entity.hpp"
#include "panels/control_panel.hpp"
#include "panels/inventory.hpp"
#include "panels/spells_panel.hpp"
#include "panels/character_panel.hpp"
#include "entities/player.hpp"
#include "magic/missile_manager.hpp"
#include "magic/spell_manager.hpp"
#include <iostream>

namespace {
	// Отладочный урон стрел до подключения экипировки
	constexpr int kDebugArrowDmgMin = 1;
	constexpr int kDebugArrowDmgMax = 3;
}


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
		isOverPanel(mouseScreenPos, m_context.m_controlPanelPtr->getSprite()))
		return true;
	if (m_context.m_inventoryPtr && m_context.m_inventoryPtr->isOpen() &&                    // <-- guard
		isOverPanel(mouseScreenPos, m_context.m_inventoryPtr->getSprite()))
		return true;
	if (m_context.m_characterPanelPtr && m_context.m_characterPanelPtr->isOpen() &&
		isOverPanel(mouseScreenPos, m_context.m_characterPanelPtr->getSprite()))
		return true;
	if (m_context.m_spellsPanelPtr && m_context.m_spellsPanelPtr->isOpen() &&
		isOverPanel(mouseScreenPos, m_context.m_spellsPanelPtr->getSprite()))
		return true;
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
	const sf::Vector2f mouseWorldPos = getMouseWorldPos();

	// 1. Контрольная панель — как раньше
	if (m_context.m_controlPanelPtr && isOverPanel(mouseScreenFloat, m_context.m_controlPanelPtr->getSprite()))
	{
		// ...существующий код без изменений...
		return true;
	}

	// 1.5 Открытые панели съедают правый клик целиком — каст сквозь них не проваливается
	if (isOverAnyPanel(mouseScreenFloat))
		return true;

	// 2. Мир: каст выбранного заклинания.
	//    Несомый предмет уже снят веткой контрольной панели — дроп важнее каста
	if (m_context.m_playerPtr && m_context.m_missileMgrPtr) {
		m_context.m_spellMgrPtr->castAt(m_context.m_playerPtr, mouseWorldPos);

		return true;
	}

	return false;
}

Entity* MouseHandler::findObjectInWorld(const sf::Vector2f& worldPos) const {
	if (!m_context.m_assetSetterPtr)
		return nullptr;

	const auto& assetSetter = *m_context.m_assetSetterPtr;

	// Предметы: опрашиваем первыми — лут обычно мельче и лежит поверх хранилищ
	for (const auto& item : assetSetter.m_items) {
		if (item && item->contains(worldPos))
			return item.get();
	}

	for (const auto& obj : assetSetter.m_obj) {
		if (obj && obj->contains(worldPos))
			return obj.get();
	}
	return nullptr;
}


// Главная функция обработки левого клика. Приоритет:
// 1) панель инвентаря — взятие и размещение предметов;
// 2) контрольная панель — кнопки действий, взятие/размещение предметов;
// 3) остальные панели — клик съедается;
// 4) мир: несу предмет — выбрасываю у ног игрока;
// 5) мир: предмет под курсором — подбор в инвентарь;
// 6) мир: прочие объекты — реакция на клик.
bool MouseHandler::handleLeftClick() {
	const sf::Vector2i mouseScreenPos = getPixelPos();
	const sf::Vector2f mouseScreenFloat(static_cast<float>(mouseScreenPos.x),
		static_cast<float>(mouseScreenPos.y));
	const sf::Vector2f mouseWorldPos = getMouseWorldPos();

	// 0. Панель инвентаря: сперва проверяем клик по спрайту
	if (m_context.m_inventoryPtr && m_context.m_inventoryPtr->isOpen()
		&& isOverPanel(mouseScreenFloat, m_context.m_inventoryPtr->getSprite()))
	{
		m_context.m_inventoryPtr->setupInventoryIP(mouseScreenPos);
		return true;   // клик по панели инвентаря съеден в любом случае
	}

	// 1. Контрольная панель — взятие и размещение предметов
	if (m_context.m_controlPanelPtr
		&& isOverPanel(mouseScreenFloat, m_context.m_controlPanelPtr->getSprite()))
	{
		ControlPanel* panel = m_context.m_controlPanelPtr;

		// Сначала кнопки действий: Inv, Spells и прочие.
		// Несомый предмет кнопки не «нажимает» — иначе случайный клик
		// при переносе открывал бы окна
		if (!panel->isCarrying()) {
			if (ControlPanel::Action action = panel->getActionUnderMouse(mouseScreenFloat);
				action != ControlPanel::Action::None)
			{
				panel->performAction(action);
				return true;
			}
		}

		if (panel->isCarrying())
			panel->placeItemCP(mouseScreenPos);   // не смог положить — так и несу дальше
		else if (ItemEntity* item = panel->getHoveredCPItem())
			panel->takeItemFromCP(item);

		return true;   // клик по панели съеден в любом случае
	}

	// 1.5 Панель характеристик: кнопки распределения очков.
    // Клик по открытой панели съедается целиком — и по кнопкам,
    // и по остальному её полю, чтобы не проваливался в мир
	if (m_context.m_characterPanelPtr && m_context.m_characterPanelPtr->isOpen()
		&& isOverPanel(mouseScreenFloat, m_context.m_characterPanelPtr->getSprite()))
	{
		m_context.m_characterPanelPtr->handleClick(mouseScreenPos);
		return true;
	}

	// 1.6 Панель заклинаний: переключение групп и выбор заклинания
	if (m_context.m_spellsPanelPtr && m_context.m_spellsPanelPtr->isOpen()
		&& isOverPanel(mouseScreenFloat, m_context.m_spellsPanelPtr->getSprite()))
	{
		m_context.m_spellsPanelPtr->handleClick(mouseScreenPos);
		return true;
	}


	// 2. Остальные панели: съесть без действий
	if (isOverAnyPanel(mouseScreenFloat))
		return true;

	// 3. Мир: несу предмет — выбрасываем
	if (m_context.m_controlPanelPtr && m_context.m_controlPanelPtr->isCarrying()) {
		m_context.m_controlPanelPtr->dropCarriedItem();
		return true;
	}

	// 4. Мир: предмет под курсором — подбор.
    //    1-клеточные сначала идут в контрольную панель: там собираются
    //    в стопки и сливаются золотом. Панель полна — забирает инвентарь:
    //    setInventory внутри placeInventory положит в нижний ряд.
    //    Многоклеточные панель не интересуют — сразу в общую сетку.
    //    Клик принадлежит предмету при любом исходе
	if (m_context.m_assetSetterPtr) {
		if (ItemEntity* item = ItemEntity::findUnderCursor(
			m_context.m_assetSetterPtr->m_items, mouseWorldPos))
		{
			const auto* stats = item->getItemStats();
			const bool single = stats && stats->m_neededCells == 1;

			bool picked = false;
			if (single && m_context.m_controlPanelPtr)
				picked = m_context.m_controlPanelPtr->pickUpItemFromWorld(item);

			// Золото на второй путь не отправляем: место ему только
			// в кучке, а не как обычному предмету в панели или сетке
			if (!picked && item->getType() != EntityType::type_gold
				&& m_context.m_inventoryPtr)
			{
				picked = m_context.m_inventoryPtr->pickUpFromWorld(item);
			}

			return true;
		}
	}


	// 5. Мир: прочие объекты — их реакция на клик
	if (Entity* hitObject = findObjectInWorld(mouseWorldPos)) {
		hitObject->onMouseClick(mouseWorldPos);
		return true;
	}

	// 6. Мир: стрельба из лука.
	// TODO: финальное правило — стрелять, только если под курсором есть
	//       цель (монстр). Пока для отладки стреляем в пустой мир: сюда
	//       попадаем, если не нашли ни предмета, ни объекта. Проверку лука
	//      (hasBow) и боезапас добавим вместе с правилом цели
	if (m_context.m_playerPtr && m_context.m_missileMgrPtr) {
		m_context.m_missileMgrPtr->shootArrow(m_context.m_playerPtr, mouseWorldPos, kDebugArrowDmgMin, kDebugArrowDmgMax);
		return true;
	}

	return false;


	return false;
}

