#pragma once

#include <string>
#include <vector>
#include <map>

#include "entities/entity.hpp"        // EntityType
#include "objects/equipment.hpp"     // Equipment

class Animator;

// ќдна запись анимации: ключ, путь, сетка кадров, скорость, зацикленность
struct AnimDef {
	std::string key;
	std::string path;
	int  cols = 0;
	int  rows = 0;
	float fps = 0.f;
	bool loop = true;
};

class AnimationHolder {
public:
	// „итает JSON и строит карты: брон€ -> вооружение -> список анимаций
	bool load(const std::string& jsonPath);

	// «агружает выбранный пакет целиком в аниматор
	void applyToAnimator(Animator& animator,
		const std::string& armorKey,
		const std::string& weaponKey) const;

	//  люч пакета по экипировке Ч замена старому if-else каскаду
	static std::string weaponKeyFor(const Equipment& eq);

	//  люч брони: nullptr или лЄгка€ -> "light"; точные имена enum уточн€ютс€
	static std::string armorKeyFor(const Entity* armor);

private:
	// armorKey -> weaponKey -> defs
	std::map<std::string, std::map<std::string, std::vector<AnimDef>>> m_sets;
};
