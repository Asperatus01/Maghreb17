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
#include "registry/item_registry.hpp" // <-- Новое, регистрация предмета
#include "objects/item_entity.hpp"// <-- Новое, создание предмета из CSV-файла
#include "monsters/skelbow.hpp"
#include "entities/player.hpp"
#include "entities/enemy.hpp"
#include "magic/missile.hpp"



AssetSetter::AssetSetter(SharedContext& context): m_context(context)
{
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

// AssetSetter.cpp
std::vector<ICombatTarget*> AssetSetter::getTargets() const {
	std::vector<ICombatTarget*> targets;
	targets.reserve(m_monsters.size());
	for (const auto& m : m_monsters)
		targets.push_back(m.get());   // unique_ptr<Enemy> -> Enemy* -> ICombatTarget*
	return targets;
}


template <typename StorageT>
bool AssetSetter::setStorage(const sf::Vector2i& tilePos, const std::string& lootName)
{
	auto storage = std::make_unique<StorageT>(m_context);

	const auto* itemData = ItemRegistry::getInstance().getByName(lootName);
	if (!itemData) {
		return false;
	}
	auto loot = std::make_unique<ItemEntity>(m_context, itemData);

	// Золото — генерируем случайную сумму
	if (loot->getType() == EntityType::type_gold) {          // подставь свои имена
		static std::mt19937 rng{ std::random_device{}() };
		std::uniform_int_distribution<int> dist(15, 50);
		loot->setAmount(dist(rng));
		std::cout << "[setStorage] Gold created: " << loot->getAmount() << " coins\n";
	}

	loot->setPositionTile(tilePos);

	storage->setLoot(std::move(loot));
	m_obj.push_back(std::move(storage));
	setEntity(m_obj.back(), tilePos.x, tilePos.y);
	return true;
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

		m_landscape.push_back(std::make_unique<Column>(m_context));
		setEntity(m_landscape.back(), 46, 31);

		m_landscape.push_back(std::make_unique<BrokenColumn>(m_context));
		setEntity(m_landscape.back(), 47, 27);

		m_landscape.push_back(std::make_unique<BrokenColumn>(m_context));
		setEntity(m_landscape.back(), 40, 20);
	}
}


void AssetSetter::setObject() {


	if (m_context.m_currentMap == 0) {
		setStorage<ChestLeft>(sf::Vector2i(45, 42), "HealthPotion");
		setStorage<ChestRight>(sf::Vector2i(30, 30), "Rags");
	}

}

void AssetSetter::setLight() {
	// TODO: когда классы освещения (SkullFire, Candle и т.д.) будут готовы
}

void AssetSetter::setNPC() {
	// TODO: когда классы NPC (Healer и т.д.) будут готовы
}

void AssetSetter::setMonster() {
	// Пока один скелет на фиксированной точке — для теста анимации
	//auto monster = std::make_unique<Skelbow>(m_context);
	m_monsters.push_back(std::move(std::make_unique<Skelbow>(m_context)));
	setEntity(m_monsters.back(), 30, 39);

	m_monsters.push_back(std::move(std::make_unique<Skelbow>(m_context)));
	setEntity(m_monsters.back(), 32, 38);

	m_monsters.push_back(std::move(std::make_unique<Skelbow>(m_context)));
	setEntity(m_monsters.back(), 29, 38);
}

void AssetSetter::setInteractiveObjects() {
	// TODO: когда классы интерактивных объектов (DrayTree и т.д.) будут готовы
}
