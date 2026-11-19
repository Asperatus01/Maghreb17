#include <unordered_map>
#include <string>
#include <iostream>

#pragma once

#include <string>

// 1. Объявляем enum. Он должен быть виден всем, кто подключает этот хедером.
enum class EntityType {
	type_unknown,
	type_hands,
	type_sword,
	type_axe,
	type_shield,
	type_helmet,
	type_bow,
	type_arrow,
	type_firebolt,
	type_gold,
	type_potion,
	type_scroll,
	type_lightArmor,
	type_middleArmor,
	type_heavyArmor,
	type_staff,
	type_mace,
	type_amulet,
	type_barrel,
	type_obstacle,// тип препятствие
	type_landscape,
	type_ring,
	type_book,
	type_cash,
	type_chargedbolt,
	type_healing,
	type_lighting,
	type_architecture,
	type_magic,
	type_monster,
	type_player,
	type_npc,
	type_item,
	type_interactive
};

enum class PotionEffect {
	EffectUnknown,
	Health,
	Mana,
	Rebirth,
	FullHealth,
	FullMana,
	FullRebirth
};


// 2. Прототип функции-конвертера.
// Она принимает строку из CSV и возвращает enum.
EntityType stringToEntityType(const std::string& str);
PotionEffect stringToPotionEffect(const std::string& str);

