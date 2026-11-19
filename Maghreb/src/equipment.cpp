#include "objects/equipment.hpp"
#include "objects/item_entity.hpp"

bool Equipment::isTwoHanded() const {
	if (!m_weapon) return false;
	return m_weapon->isTwoHandedWeapon(); // у тебя в Item уже должен быть этот флаг
}

void Equipment::clear() {
	m_weapon = nullptr;
	m_shield = nullptr;
	m_helmet = nullptr;
	m_armor = nullptr;
	m_amulet = nullptr;
	m_leftRing = nullptr;
	m_rightRing = nullptr;
}
