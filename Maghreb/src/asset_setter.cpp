#include "main/asset_setter.hpp"
#include "entities/entity.hpp"
#include "entities/character.hpp"
#include <iostream>
#include <algorithm>
#include <random>
#include <chrono>
#include "objects/landscape.hpp"
#include "objects/column.hpp"
#include "objects/broken_column.hpp"
#include "objects/chest_left.hpp"
#include "objects/chest_right.hpp"
#include "objects/item_registry.hpp" // <-- Новое, регистрация предмета
#include "objects/item_entity.hpp"// <-- Новое, создание предмета из CSV-файла
#include "monsters/skelbow.hpp"
#include "entities/player.hpp"



AssetSetter::AssetSetter(SharedContext& context)
	: m_context(context)
{
	std::cerr << "[Stub] AssetSetter created\n";
}

void AssetSetter::deleteEntity(Entity* entity) {
	if (!entity) return;
	m_context.m_playerPtr;

	// TODO: реальная логика удаления с проверкой типа
	// Сейчас просто убираем nullptr из m_monsters
	/*m_monsters.erase(
		std::remove(m_monsters.begin(), m_monsters.end(), nullptr),
		m_monsters.end()
	);*/
}

void AssetSetter::setLandscape() {
	std::cerr << "[INFO] Setting landscape for map: " << m_context.m_currentMap << "\n";

	if (m_context.m_currentMap == 0) {
		// --- tree01 (Obj_Tree01) ---
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree01_1", "res/objects/trees/tree01.png"));
		setEntity(m_landscape.back(), 20, 45);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree01_2", "res/objects/trees/tree01.png"));
		setEntity(m_landscape.back(), 21, 44);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree01_3", "res/objects/trees/tree01.png"));
		setEntity(m_landscape.back(), 22, 43);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree01_4", "res/objects/trees/tree01.png"));
		setEntity(m_landscape.back(), 24, 41);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree01_5", "res/objects/trees/tree01.png"));
		setEntity(m_landscape.back(), 20, 40);
		// --- tree03 (Obj_Tree03) ---
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree03_1", "res/objects/trees/tree03.png"));
		setEntity(m_landscape.back(), 19, 41);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree03_2", "res/objects/trees/tree03.png"));
		setEntity(m_landscape.back(), 17, 43);
		// --- tree02 (Obj_Tree02) ---
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_1", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 27, 36);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_2", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 29, 35);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_3", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 30, 34);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_4", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 35, 33);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_5", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 39, 34);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_6", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 28, 35);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree02_7", "res/objects/trees/tree02.png"));
		setEntity(m_landscape.back(), 32, 35);
		// --- tree09 (Obj_Tree09) ---
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree09_1", "res/objects/trees/tree09.png"));
		setEntity(m_landscape.back(), 32, 35);
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree09_2", "res/objects/trees/tree09.png"));
		setEntity(m_landscape.back(), 33, 34);
		// --- tree05 (Obj_Tree05) ---
		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree05_1", "res/objects/trees/tree05.png"));
		setEntity(m_landscape.back(), 40, 27);

		m_landscape.push_back(std::make_unique<Tree>(m_context, L"tree05_2", "res/objects/trees/tree05.png"));
		setEntity(m_landscape.back(), 38, 29);

		m_landscape.push_back(std::make_unique<Column>(m_context, L"column01", "res/objects/column/column.png"));
		setEntity(m_landscape.back(), 46, 31);

		m_landscape.push_back(std::make_unique<BrokenColumn>(m_context, L"broken_column01", "res/objects/column/broken_column.png"));
		setEntity(m_landscape.back(), 47, 27);
	}
}


void AssetSetter::setObject() {
	// Эти две строки выполняются ТОЛЬКО при первом вызове функции.
	 //Дальше они просто используют уже готовый генератор.
	static std::mt19937 rng(std::random_device{}());
	static std::uniform_real_distribution<float> distX(-50.f, -20.f); // всегда влево

	if (m_context.m_currentMap == 0) {

		auto chest = std::make_unique<ChestLeft>(m_context, L"Ларец_левый");
		sf::Vector2i spawnPos(45, 42);
		
		const auto* itemData = ItemRegistry::getInstance().getByName("Breast Plate");
		if (!itemData) {
			std::cerr << "ERROR: Item not found in CSV! Check spelling.\n";
			return; // Или кидаем исключение, или ставим дефолтный предмет
		}

		// Передаём данные в универсальный класс. 
		// Нам даже не нужно передавать ID, ItemEntity сам знает, как работать с данными.
		// Но нам нужно как-то передать эти данные внутрь. 
		// Самый простой способ — добавить конструктор, принимающий const Item*.

		auto loot = std::make_unique<ItemEntity>(m_context, itemData);

		// --- КРИТИЧЕСКИ ВАЖНЫЙ ОТЛАДОЧНЫЙ БЛОК ---
		if (loot) {
			auto stats = loot->getItemStats();
			std::cerr << "\n[DEBUG] ItemEntity created successfully!\n";
			std::cerr << "  - Name (wstring): " << StringUtils::wstring_to_utf8(loot->getName()) << "\n";

			if (stats) {
				std::cerr << "  - MinDamage: " << stats->m_minDamage << "\n";
				std::cerr << "  - MaxDamage: " << stats->m_maxDamage << "\n";
				std::cerr << "  - Durability: " << stats->m_durability << "\n";
			}
			else {
				std::cerr << "  - ERROR: getItemStats() returned nullptr!\n";
			}

			const sf::Texture* tex = loot->getSprite().getTexture();
			if (tex) {
				std::cerr << "  - Sprite has texture: " << tex->getSize().x << "x" << tex->getSize().y << "\n";
			}
			else {
				std::cerr << "  - WARNING: Sprite has NO texture! (Предмет будет невидимым)\n";
			}
			std::cerr << "------------------------------------------\n";
		}
		else {
			std::cerr << "[DEBUG] make_unique returned nullptr (this should never happen without an exception)\n";
		}
		// ------------------------------------------------

		loot->setPositionTile(spawnPos);
		loot->setVelocity({ distX(rng), 0.f });

		chest->setLoot(std::move(loot));
		m_obj.push_back(std::move(chest));
		setEntity(m_obj.back(), spawnPos.x, spawnPos.y);

		// --- ПРАВЫЙ ЛАРЕЦ (без лута) ---
		{
			auto chestRight = std::make_unique<ChestRight>(m_context, L"Ларец_правый");
			sf::Vector2i spawnPosRight(30, 30); // чуть правее левого

			// Лут НЕ создаём и НЕ передаём
			// chestRight->setLoot(...) — не вызываем

			m_obj.push_back(std::move(chestRight));
			setEntity(m_obj.back(), spawnPosRight.x, spawnPosRight.y);

			std::cerr << "[DEBUG] Right chest created without loot.\n";
		}

	}

}

void AssetSetter::setLight() {
	std::cerr << "[Stub] AssetSetter::setLight\n";
	// TODO: когда классы освещения (SkullFire, Candle и т.д.) будут готовы
}

void AssetSetter::setNPC() {
	std::cerr << "[Stub] AssetSetter::setNPC\n";
	// TODO: когда классы NPC (Healer и т.д.) будут готовы
}

void AssetSetter::setMonster() {
	// Пока один скелет на фиксированной точке — для теста анимации
	auto monster = std::make_unique<Skelbow>(m_context);
	m_monsters.push_back(std::move(monster));
	setEntity(m_monsters.back(), 26, 30);
}

void AssetSetter::setInteractiveObjects() {
	std::cerr << "[Stub] AssetSetter::setInteractiveObjects\n";
	// TODO: когда классы интерактивных объектов (DrayTree и т.д.) будут готовы
}
