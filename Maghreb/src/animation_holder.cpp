#include "main/animation_holder.hpp"
#include "main/animator.hpp"
#include "objects/item_entity.hpp"        // EntityType
#include "objects/equipment.hpp"     // Equipment
#include <nlohmann/json.hpp>  // СМ. ВОПРОС 1 ниже
#include <fstream>
#include <iostream>

/**
* Расшифровка обобщённых названий анимаций:
* sap - stands in an attacking pose (стоит в атакующей позе)
* att - attack атака
* wap - he walks in an attacking pose (идёт в атакующей позе)
* fma - fire magic attack - атака магией огня
* harm - получение урона
* lma - light magic attack - атака магией света (молнии)
* qma - атака магией холода
* stand - просто стоит
* walk - прогуливается
* guard - shield protection - защита щитом
* death - умирание
*/

bool AnimationHolder::load(const std::string& jsonPath) {
	nlohmann::json root;
	try {
		std::ifstream file(jsonPath);
		if (!file.is_open()) {
			std::cerr << "[AnimationHolder] cannot open " << jsonPath << "\n";
			return false;
		}
		file >> root;
	}
	catch (const std::exception& e) {
		std::cerr << "[AnimationHolder] parse error: " << e.what() << "\n";
		return false;
	}

	m_sets.clear();

	for (auto& [armorKey, weapons] : root.items()) {
		for (auto& [weaponKey, arr] : weapons.items()) {
			std::vector<AnimDef> defs;
			for (const auto& e : arr) {
				AnimDef d;
				d.key = e.value("key", "");
				d.path = e.value("path", "");
				d.cols = e.value("cols", 0);
				d.rows = e.value("rows", 0);
				d.fps = e.value("fps", 0.f);
				d.loop = e.value("loop", true);
				if (d.key.empty() || d.path.empty() || d.cols == 0 || d.rows == 0)
					continue; // мусорная запись — пропускаем
				defs.push_back(std::move(d));
			}
			if (!defs.empty())
				m_sets[armorKey][weaponKey] = std::move(defs);
		}
	}
	return true;
}

void AnimationHolder::applyToAnimator(Animator& animator,
	const std::string& armorKey, const std::string& weaponKey) const
{
	auto itArmor = m_sets.find(armorKey);
	if (itArmor == m_sets.end()) {
		std::cerr << "[AnimationHolder] no set for armor '" << armorKey << "'\n";
		return;
	}
	auto itWeapon = itArmor->second.find(weaponKey);
	if (itWeapon == itArmor->second.end()) {
		std::cerr << "[AnimationHolder] no set for weapon '" << weaponKey
			<< "' with armor '" << armorKey << "'\n";
		return;
	}

	for (const AnimDef& d : itWeapon->second)
		animator.loadAnimation(d.key, d.path, d.cols, d.rows, d.fps, d.loop);
}

std::string AnimationHolder::weaponKeyFor(const Equipment& eq) {
	const bool hasShield = (eq.m_shield != nullptr);
	// Пустое оружие считаем "руками" 
	EntityType wt = EntityType::type_hands;
	if (eq.m_weapon)
		wt = eq.m_weapon->getType();

	switch (wt) {
	case EntityType::type_hands:
		return hasShield ? "shield_only" : "hands";
	case EntityType::type_bow:   return "bow";   // щит не важен — как в старом коде
	case EntityType::type_axe:   return "axe";   // щит не важен
	case EntityType::type_staff: return "staff"; // щит не важен
	case EntityType::type_mace:  return hasShield ? "mace_shield" : "mace";
	case EntityType::type_sword: return hasShield ? "sword_shield" : "sword";
	default:
		return "hands"; // неизвестное оружие — самый безобидный запасной вариант
	}
}

std::string AnimationHolder::armorKeyFor(const ItemEntity* armor) {
	if (armor == nullptr)
		return "light";
	switch (armor->getType()) {
		// СМ. ВОПРОС 2: точные имена enum уточни под себя
		case EntityType::type_lightArmor:  return "light";
		case EntityType::type_middleArmor: return "medium";
		case EntityType::type_heavyArmor:  return "heavy";
	default: return "light";
	}
}


