#include <stdexcept>
#include <iostream>
#include "main/game.hpp"

// Полные заголовки — здесь, в .cpp, это безопасно
#include "main/window.hpp"
#include "main/event_manager.hpp"
#include "main/collision_checker.hpp"
#include "main/mouse_handler.hpp"
#include "main/asset_setter.hpp"
#include "main/animation_holder.hpp"
#include "loader/tile_manager.hpp"
#include "ai/path_finder.hpp"
#include "entities/player.hpp"
#include "entities/enemy.hpp"
#include "registry/item_registry.hpp"
#include "objects/item_entity.hpp"
#include "panels/control_panel.hpp"
#include "panels/character_panel.hpp"
#include "panels/inventory.hpp"
#include "panels/spells_panel.hpp"
#include "sound/music_player.hpp"
#include "sound/sound_player.hpp"
#include "magic/missile_manager.hpp"
#include "magic/spell_manager.hpp"

namespace {
	constexpr int kTalkRadius = 32;      // запас вокруг игрока для диалога с NPC
	constexpr int kMaxCatchUpSteps = 5;  // предел «догона» после подвисания
}

// Фиксированный шаг времени: ровно 60 FPS
const sf::Time Game::timePerFrame = sf::seconds(1.f / 60.f);

Game::Game(SharedContext& context)
	: m_context(context)
{
	// --- ИНИЦИАЛИЗАЦИЯ через new: сначала независимые, потом зависимые ---

	m_context.m_windowPtr = new Window(m_context);
	m_context.m_renderWindowPtr = m_context.m_windowPtr->getRenderWindow();
	m_renderWindow = m_context.m_renderWindowPtr;

	if (!m_renderWindow)
		throw std::runtime_error("Не удалось получить RenderWindow из Window");

	m_renderWindow->setVerticalSyncEnabled(true);

	// Вид: размер окна, центр уточнится в setupGame под карту.
	// Владелец вида — Game, в контекст отдаём невладеющий указатель
	const auto size = m_renderWindow->getSize();
	m_view.reset(sf::FloatRect(0.f, 0.f, static_cast<float>(size.x), static_cast<float>(size.y)));
	m_renderWindow->setView(m_view);
	m_context.m_view = &m_view;

	m_context.m_fontPtr = &AssetManager::getFont("res/fonts/arial.ttf");
	m_context.m_tileManagerPtr = new TileManager();
	m_tileManager = m_context.m_tileManagerPtr;   // невладеющий указатель для Game
	m_context.m_assetSetterPtr = new AssetSetter(context);
	m_context.m_checkerPtr = new CollisionChecker(context);
	m_context.m_pathFinderPtr = new PathFinder(context);
	m_context.m_eventManagerPtr = new EventManager(context);
	m_context.m_mouseHandlerPtr = new MouseHandler(context);
	m_context.m_musicPlayerPtr = new MusicPlayer();
	m_context.m_soundPlayerPtr = new SoundPlayer();
	m_context.m_inventoryPtr = new Inventory(context);
	m_context.m_controlPanelPtr = new ControlPanel(context);
	m_context.m_characterPanelPtr = new CharacterPanel(context);

	// Данные заклинаний и снарядов — до панелей и менеджера,
	// которые при создании могут рассчитывать на уже загруженные реестры
	SpellRegistry::loadFromCSV("res/data/spells.csv");
	MissileRegistry::loadFromCSV("res/data/missiles.csv");

	m_context.m_spellsPanelPtr = new SpellsPanel(context);
	m_context.m_missileMgrPtr = new MissileManager();
	m_context.m_spellMgrPtr = new SpellManager();          // ← новый
	m_context.m_playerPtr = new Player(context);

	

	// Звук кастов: путь собирается менеджером, воспроизведение — наш SoundPlayer.
    // Голые имена из таблиц → путь → наш SoundPlayer
	if (m_context.m_soundPlayerPtr) {
		m_context.m_missileMgrPtr->setSoundPlayer(
			[sp = m_context.m_soundPlayerPtr](const std::string& name) {
			if (!sp || name.empty()) return;
			sp->play("res/sound/misc/" + name + ".wav");
		});
		// Тот же колбэк у SpellManager: звуки кастов заклинаний без снарядов
		m_context.m_spellMgrPtr->setSoundPlayer(
			[sp = m_context.m_soundPlayerPtr](const std::string& name) {
			if (!sp || name.empty()) return;
			sp->play("res/sound/misc/" + name + ".wav");
		});
	}

	// SpellManager делегирует спавн в MissileManager
	m_context.m_spellMgrPtr->setMissileManager(m_context.m_missileMgrPtr);



	m_context.m_dialogueRepoPtr = &m_dialogueRepo;
	if (!m_dialogueRepo.load("res/data/dialogues.json"))
		std::cerr << "[GAME] dialogues failed to load\n";

	m_fpsText.setFont(*m_context.m_fontPtr);
	m_fpsText.setString("FPS: 0");
	m_fpsText.setFillColor(sf::Color::White);
	m_fpsText.setCharacterSize(24);
	m_fpsText.setPosition(10.f, 10.f);

	m_context.m_controlPanelPtr->onCreate();
}

// --- Деструктор: ручное удаление в порядке, обратном созданию ---
Game::~Game() {
	delete m_context.m_playerPtr;         m_context.m_playerPtr = nullptr;
	delete m_context.m_missileMgrPtr;     m_context.m_missileMgrPtr = nullptr;
	delete m_context.m_spellsPanelPtr;    m_context.m_spellsPanelPtr = nullptr;
	delete m_context.m_characterPanelPtr; m_context.m_characterPanelPtr = nullptr;
	delete m_context.m_controlPanelPtr;   m_context.m_controlPanelPtr = nullptr;
	delete m_context.m_inventoryPtr;      m_context.m_inventoryPtr = nullptr;
	delete m_context.m_soundPlayerPtr;    m_context.m_soundPlayerPtr = nullptr;
	delete m_context.m_musicPlayerPtr;    m_context.m_musicPlayerPtr = nullptr;
	delete m_context.m_mouseHandlerPtr;   m_context.m_mouseHandlerPtr = nullptr;
	delete m_context.m_eventManagerPtr;   m_context.m_eventManagerPtr = nullptr;
	delete m_context.m_pathFinderPtr;     m_context.m_pathFinderPtr = nullptr;
	delete m_context.m_checkerPtr;        m_context.m_checkerPtr = nullptr;
	delete m_context.m_assetSetterPtr;    m_context.m_assetSetterPtr = nullptr;
	delete m_context.m_tileManagerPtr;    m_context.m_tileManagerPtr = nullptr;
	delete m_context.m_windowPtr;         m_context.m_windowPtr = nullptr;
}

void Game::setupGame() {
	static const char* levels[] = {
		"res/levels/Maghreb_level_01.tmx",
	};

	for (std::size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i) {
		if (!m_tileManager->loadLevel(i, levels[i]))
			throw std::runtime_error(std::string("Не удалось загрузить уровень: ") + levels[i]);
	}

	m_tileManager->activate(0);

	const auto& level = m_tileManager->getCurrentLevel();
	const auto tileSize = level.getTileSize();
	const auto mapSize = level.getTileCount();

	std::cout << "[DEBUG] Map size (tiles): " << mapSize.x << " x " << mapSize.y << "\n";
	std::cout << "[DEBUG] Tile size (px): " << tileSize.x << " x " << tileSize.y << "\n";

	// Границы карты — один раз, из данных уровня, а не константами
	m_mapWidth = static_cast<float>(mapSize.x) * tileSize.x;
	m_mapHeight = static_cast<float>(mapSize.y) * tileSize.y;

	m_view.setCenter(m_mapWidth * 0.5f, m_mapHeight * 0.5f);
	m_renderWindow->setView(m_view);

	createCursor("res/cursor/cursorfinger.png");

	// Данные предметов инвентаря
	ItemRegistry::getInstance().loadFromCSV("res/data/inventory.csv");
	m_context.m_inventoryPtr->onCreate();

	// Расстановка содержимого уровня
	m_context.m_assetSetterPtr->setLandscape();
	m_context.m_assetSetterPtr->setMonster();
	m_context.m_assetSetterPtr->setNPC();
	m_context.m_assetSetterPtr->setObject();
	m_context.m_assetSetterPtr->setLight();
	m_context.m_assetSetterPtr->setInteractiveObjects();

	// Список целей для снарядов — строго ПОСЛЕ setMonster,
	// иначе в момент связывания список ещё пуст
	m_monsterTargets = m_context.m_assetSetterPtr->getTargets();
	m_context.m_missileMgrPtr->setTargets(&m_monsterTargets);
	// Игрок — отдельно: снаряды по нему не бьют, портал его видит
	m_context.m_missileMgrPtr->setPlayer(m_context.m_playerPtr);

	// Разметка статических препятствий: ландшафт + объекты
	std::vector<Entity*> statics;
	for (const auto& e : m_context.m_assetSetterPtr->m_landscape)
		statics.push_back(e.get());
	for (const auto& e : m_context.m_assetSetterPtr->m_obj)
		statics.push_back(e.get());
	m_context.m_checkerPtr->markTilesBlock(statics);

	m_context.m_playerPtr->getMovement().setCollisionChecker(*m_context.m_checkerPtr);
	for (auto& monster : m_context.m_assetSetterPtr->m_monsters)
		monster->getMovement().setCollisionChecker(*m_context.m_checkerPtr);

	// Фокус камеры на игроке в начале игры
	const sf::Vector2f pc = m_context.m_playerPtr->getPosition();
	const float halfW = m_view.getSize().x / 2.f;
	const float halfH = m_view.getSize().y / 2.f;
	m_view.setCenter(
		std::clamp(pc.x, halfW, m_mapWidth - halfW),
		std::clamp(pc.y, halfH, m_mapHeight - halfH));
	m_renderWindow->setView(m_view);
}

bool Game::createCursor(const std::string& path) {
	if (!m_cursorImage.loadFromFile(path)) {
		std::cerr << "Error: Could not load cursor image!\n";
		// Без картинки остаётся системный курсор
		m_isCursorSet = false;
		return false;
	}

	const std::uint8_t* pixels = m_cursorImage.getPixelsPtr();
	if (!pixels) {
		m_isCursorSet = false;
		return false;
	}

	// Hotspot (0,0): клик в левом верхнем углу картинки.
	// Для пальца обычно (12, 24) или (16, 32) — подберётся по глазам
	m_cursor.loadFromPixels(pixels, m_cursorImage.getSize(), sf::Vector2u(0, 0));
	if (m_renderWindow)
		m_renderWindow->setMouseCursor(m_cursor);   // один раз, не в каждом кадре

	m_isCursorSet = true;
	return true;
}

// Подсветка предмета под курсором. Хранилища и монстры — позже,
// когда появятся спрайты
void Game::updateHighlighting() {
	const sf::Vector2f mouseWorldPos = m_context.m_mouseHandlerPtr->getMouseWorldPos();
	auto& items = m_context.m_assetSetterPtr->m_items;

	for (auto& item : items)
		if (item)
			item->setOutline(false);

	// Первый предмет под курсором — он и подсвечен
	for (auto& item : items) {
		if (item && item->getWorldCoordSolid().contains(mouseWorldPos)) {
			item->setOutline(true);
			return;
		}
	}
}

void Game::run() {
	setupGame();

	sf::Clock clock;
	sf::Time timeSinceLastUpdate = sf::Time::Zero;

	while (m_renderWindow && m_renderWindow->isOpen()) {
		sf::Event event;

		// Читаем ВСЕ события, накопившиеся за кадр
		while (m_renderWindow->pollEvent(event)) {
			if (event.type == sf::Event::Closed)
				m_renderWindow->close();
			else
				processInput(event);
		}

		timeSinceLastUpdate += clock.restart();

		// Ограничитель: после подвисания не догоняем всё накопленное время,
		// иначе игра «телепортируется» одним рывком
		int steps = 0;
		while (timeSinceLastUpdate > timePerFrame && steps < kMaxCatchUpSteps) {
			timeSinceLastUpdate -= timePerFrame;
			update(timePerFrame);
			++steps;
		}
		if (steps == kMaxCatchUpSteps)
			timeSinceLastUpdate = sf::Time::Zero;

		draw();
	}
}

void Game::closePanels() {
	if (m_context.m_inventoryPtr && m_context.m_inventoryPtr->isOpen())
		m_context.m_inventoryPtr->toggle();
	if (m_context.m_characterPanelPtr && m_context.m_characterPanelPtr->isOpen())
		m_context.m_characterPanelPtr->toggle();
	if (m_context.m_spellsPanelPtr && m_context.m_spellsPanelPtr->isOpen())
		m_context.m_spellsPanelPtr->toggle();
	// ControlPanel не закрываем: командная панель постоянна
}


void Game::processInput(const sf::Event& event) {
	// Мгновенные действия (нажатия клавиш)
	if (event.type == sf::Event::KeyPressed) {
		if (event.key.code == sf::Keyboard::F1) {
			m_context.toggleDebugMode();
			return;
		}
		// TODO: Space — блок щитом, остальные мгновенные действия
	}

	if (event.key.code == sf::Keyboard::Escape) {
		closePanels();
		return;
	}


	if (event.type != sf::Event::MouseButtonReleased)
		return;

	if (event.mouseButton.button == sf::Mouse::Left) {
		// Клик по игровому объекту (ларец и т.п.) — движение не запускаем
		const bool handled = m_context.m_mouseHandlerPtr->handleLeftClick();

		if (!handled) {
			const sf::Vector2f targetPos = m_context.m_mouseHandlerPtr->getMouseWorldPos();
			// TODO: m_context.m_playerPtr->setTargetPosition(targetPos);
		}
	}
	else if (event.mouseButton.button == sf::Mouse::Right) {
		// Панели съедают клик целиком, мимо панелей — заклинание
		// (заклинание выпускается внутри handleRightClick)
		if (m_context.m_mouseHandlerPtr->handleRightClick())
			std::cerr << "[DEBUG] Right click consumed by panel/item\n";
	}
}

void Game::update(sf::Time const& dt) {
	const float s = dt.asSeconds();

	// --- Камера: следует за игроком, не выходя за границы карты.
// Центр округляется до целых пикселей, иначе на дробных позициях
// между тайлами проступают тонкие швы
	if (m_context.m_playerPtr) {
		const sf::Vector2f pc = m_context.m_playerPtr->getPosition();
		const float halfW = m_view.getSize().x / 2.f;
		const float halfH = m_view.getSize().y / 2.f;
		m_view.setCenter(
			std::round(std::clamp(pc.x, halfW, m_mapWidth - halfW)),
			std::round(std::clamp(pc.y, halfH, m_mapHeight - halfH)));
	}


	if (m_context.m_checkerPtr)
		m_context.m_checkerPtr->markTiles();

	if (m_context.m_playerPtr)
		m_context.m_playerPtr->update(dt);

	for (auto& monster : m_context.m_assetSetterPtr->m_monsters)
		monster->update(dt);

	m_context.m_missileMgrPtr->update(s);
	m_context.m_spellMgrPtr->update(s);

	auto& objects = m_context.m_assetSetterPtr->m_obj;
	auto& items = m_context.m_assetSetterPtr->m_items;

	// --- Обновление объектов-хранилищ и предметов в мире ---
	for (auto& ptr : objects)
		if (ptr)
			ptr->update(dt);

	for (auto& item : items)
		if (item)
			item->update(dt);

	updateHighlighting();

	// --- Спавн лута из открывшихся хранилищ ---
	for (auto& ptr : objects) {
		if (ptr && ptr->m_needsLootSpawn) {
			if (auto loot = ptr->releaseLoot(*ptr))
				items.push_back(std::move(loot));
			ptr->m_needsLootSpawn = false;
		}
	}

	m_dialogue.update();
	m_context.m_controlPanelPtr->update(m_context.m_mouseHandlerPtr->getMouseWorldPos(), dt);
	m_context.m_inventoryPtr->update();

	// E рядом с NPC — диалог (один шаг за нажатие: ловим фронт клавиши)
	const bool eNow = sf::Keyboard::isKeyPressed(sf::Keyboard::E);
	if (eNow && !m_prevE && !m_context.m_inDialogue && m_context.m_playerPtr) {
		if (Entity* obs = m_context.m_playerPtr->getMovement().getObstacle(); obs && obs->isNpc()) {
			auto* npc = static_cast<Character*>(obs);

			// Упор мог остаться с прошлых шагов — подтверждаем близость
			sf::FloatRect zone = m_context.m_playerPtr->getWorldCoordSolid();
			zone.left -= kTalkRadius;
			zone.top -= kTalkRadius;
			zone.width += 2 * kTalkRadius;
			zone.height += 2 * kTalkRadius;

			if (zone.intersects(npc->getWorldCoordSolid()))
				npc->interact();
		}
	}
	m_prevE = eNow;
}

void Game::draw() {
	if (!m_renderWindow) return;

	m_renderWindow->clear(sf::Color(30, 30, 30));

	// --- 1. Мир: сначала setView, потом рисование ---
	m_renderWindow->setView(m_view);

	if (m_tileManager) {
		m_tileManager->draw(*m_renderWindow);
		m_tileManager->drawSolidDebug(*m_renderWindow);   // красные клетки стен — отладка
	}

	if (m_context.m_assetSetterPtr) {
		for (const auto& treePtr : m_context.m_assetSetterPtr->m_landscape)
			treePtr->draw(*m_renderWindow);

		for (const auto& objPtr : m_context.m_assetSetterPtr->m_obj)
			objPtr->draw(*m_renderWindow);

		for (const auto& itemPtr : m_context.m_assetSetterPtr->m_items)
			itemPtr->draw(*m_renderWindow);

		for (auto& monster : m_context.m_assetSetterPtr->m_monsters)
			monster->draw(*m_renderWindow);
	}

	// Снаряды — вне проверки asset setter: менеджер самостоятелен
	if (m_context.m_missileMgrPtr)
		m_context.m_missileMgrPtr->draw(*m_renderWindow, m_context.m_debugMode);

	if (m_context.m_playerPtr)
		m_context.m_playerPtr->draw(*m_renderWindow);

	m_dialogue.draw(*m_renderWindow);

	// --- 2. UI: стандартный view (панели, FPS) ---
	m_renderWindow->setView(m_renderWindow->getDefaultView());

	m_context.m_inventoryPtr->render();
	m_context.m_controlPanelPtr->draw(*m_renderWindow);
	m_context.m_characterPanelPtr->render(m_renderWindow);
	m_context.m_spellsPanelPtr->render(m_renderWindow);

	// --- FPS: пересчёт раз в секунду, позиция задана в конструкторе ---
	m_frameCount++;
	const float elapsed = m_fpsClock.getElapsedTime().asSeconds();
	if (elapsed >= 1.0f) {
		m_currentFps = static_cast<float>(m_frameCount) / elapsed;
		m_frameCount = 0;
		m_fpsClock.restart();
	}
	m_fpsText.setString("FPS: " + std::to_string(static_cast<int>(m_currentFps)));
	m_renderWindow->draw(m_fpsText);

	m_renderWindow->display();
}
