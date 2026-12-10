#include "magic/missile_manager.hpp"
#include "entities/player.hpp"
#include <cmath>
#include <random>

namespace {
	sf::Vector2f normalized(const sf::Vector2f& v) {
		const float len = std::sqrt(v.x * v.x + v.y * v.y);
		return len > 0.0001f ? v / len : sf::Vector2f(0.f, 0.f);
	}

	constexpr float kSpellSpeed = 150.f;     // px/s: полёт заклинаний
	constexpr float kArrowSpeed = 560.f;
	constexpr float kSpellRange = 640.f;
	constexpr float kArrowRange = 960.f;
	constexpr float kBeamWidth = 24.f;
	constexpr float kWallDuration = 8.f;     // сек: время жизни стены
	constexpr int   kWallCells = 3;          // клеток в стене, TODO: по уровню заклинания
	constexpr float kDefaultSpeed = 300.f;   // пикселей в секунду
	constexpr float kDefaultRange = 600.f;   // дальность полёта до самоубийства
	constexpr int   kTileSize = 32;
	constexpr float kBoltRange = 480.f;      // болты живут недолго — в этом их суть
	constexpr float kPortalDuration = 15.f;  // сек: портал живёт до входа или по таймеру
		
	// Радиус поиска следующей цели цепной молнии, ~5 клеток
	constexpr float kChainRadius = 160.f;

	// Стрельба дракона (guarding)
	constexpr float kPi = 3.14159265f;
	constexpr float kGuardAimRange = 640.f;               // дракон не видит дальше этого
	constexpr float kGuardFireDrift = 8.f * kPi / 180.f;  // разброс плевка в пустоту
	constexpr float kGuardDuration = 10.f;   // сек: время жизни дракона, как у Guardian в Diablo
	constexpr float kGuardSector = 120.f * kPi / 180.f;   // сектор обзора одной головы
	constexpr float kGuardMuzzleOffset = 40.f;   // вылет болта: 2 клетки от центра дракона
		
	std::mt19937& rng() {
		static std::mt19937 gen{ std::random_device{}() };
		return gen;
	}
}


int MissileManager::rollDamage(int min, int max) const {
	if (max <= min) return min;
	std::uniform_int_distribution<int> dist(min, max);
	return dist(rng());
}

void MissileManager::playSound(const std::string& name) {
	if (name.empty()) return;
	if (!m_playSound) 
	m_playSound(name);
}

void MissileManager::update(float dt) {
	const std::vector<ICombatTarget*> targets =
		m_targets ? *m_targets : std::vector<ICombatTarget*>{};

	std::vector<Missile> spawned;

	updateAll(dt, targets);          // сначала живём: движение, урон, пометки о смерти
	checkPortals();                  // портал: игрок вошёл в зону — закрыть
	fireGuards(targets, spawned);    // Guard: дракон дошёл до кадра залпа — выпускаем файрболы
	resolveDeaths(targets, spawned); // умершие: взрыв (AoE) или передача цепочки
	commitSpawned(spawned);
	reap();
}

// Полёт, попадания, тиковый урон, анимация — детали внутри Missile
void MissileManager::updateAll(float dt, const std::vector<ICombatTarget*>& targets) {
	for (Missile& m : m_missiles)
		m.update(dt, targets);
}

// Портал: игрок вошёл в зону — портал закрывается
// (телепортацию в город добавим, когда город появится)
void MissileManager::checkPortals() {
	if (!m_player || !m_player->isAlive()) return;
	for (Missile& m : m_missiles) {
		if (m.dead() || m.info().id != MissileId::TownPortal) continue;
		if (m.getSolidArea().intersects(m_player->getBounds())) {
			m.kill();
			break;
		}
	}
}

void MissileManager::fireGuards(const std::vector<ICombatTarget*>& targets,
	std::vector<Missile>& out) {
	for (Missile& m : m_missiles) {
		if (m.dead() || m.info().type != MissileType::Turret || !m.wantsGuardFire()) continue;
		m.guardFireDone();
		guardFire(m, targets, out);
	}
}

void MissileManager::resolveDeaths(const std::vector<ICombatTarget*>& targets,
	std::vector<Missile>& out) {
	for (const Missile& m : m_missiles) {
		if (!m.dead()) continue;

		// --- Цепная молния: болт попал и ещё может передать эстафету ---
		// (у ChainLightning один gfx-фрагмент, с веткой взрыва не пересекается)
		if (m.hitTarget() && m.chains() > 1) {
			resolveChain(m, targets, out);
			continue;   // цепочка разобрана — до ветки взрыва не доходим
		}
		if (!m.wantsExplosion()) continue;
		resolveExplosion(m, targets, out);
	}
}

void MissileManager::resolveChain(const Missile& bolt,
	const std::vector<ICombatTarget*>& targets, std::vector<Missile>& out) {
	ICombatTarget* prev = bolt.hitTarget();
	const sf::FloatRect pb = prev->getBounds();
	const sf::Vector2f from(pb.left + pb.width / 2.f,
		pb.top + pb.height / 2.f);

	// Ближайший живой, кроме той, в которую уже попали
	ICombatTarget* best = nullptr;
	float bestDist = kChainRadius * kChainRadius;
	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive() || t == prev) continue;
		const sf::FloatRect b = t->getBounds();
		const sf::Vector2f c(b.left + b.width / 2.f,
			b.top + b.height / 2.f);
		const float dx = c.x - from.x, dy = c.y - from.y;
		const float d = dx * dx + dy * dy;
		if (d < bestDist) { bestDist = d; best = t; }
	}
	if (!best) return;

	const sf::FloatRect b = best->getBounds();
	const sf::Vector2f dir = normalized(sf::Vector2f(
		b.left + b.width / 2.f, b.top + b.height / 2.f) - from);

	// Урон −30% за звено: у наследника свой, уже ослабленный диапазон
	std::pair<int, int> dmg(bolt.dmgMin(), bolt.dmgMax());
	dmg.first = dmg.first * 7 / 10;
	dmg.second = dmg.second * 7 / 10;

	// Спавним с компенсацией смещения зоны: центр зоны урона
	// должен встать в точку from, иначе зона едет мимо цели
	const auto& hb = bolt.info().hitbox;
	const sf::Vector2f zoneOffset(
		static_cast<float>(hb.left) + static_cast<float>(hb.width) * 0.5f,
		static_cast<float>(hb.top) + static_cast<float>(hb.height) * 0.5f);
	const sf::Vector2f pos = from - zoneOffset;

	// Наследник летит с теми же скоростью и дальностью
	Missile& next = out.emplace_back(bolt.info(), 0, pos, dir,
		bolt.speed(), dmg.first, dmg.second, bolt.maxDistance(),
		0.f, m_playSound);
	next.setChains(bolt.chains() - 1);
	next.setImmune(prev);
}

void MissileManager::resolveExplosion(const Missile& m,
	const std::vector<ICombatTarget*>& targets, std::vector<Missile>& out) {
	const auto& hb = m.info().hitbox;
	const sf::Vector2f boomCenter(
		m.position().x + static_cast<float>(hb.left) + static_cast<float>(hb.width) * 0.5f,
		m.position().y + static_cast<float>(hb.top) + static_cast<float>(hb.height) * 0.5f);

	const float r2 = kExplosionRadius * kExplosionRadius;
	bool aoeHit = false;
	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive() || t == m.hitTarget()) continue;

		const sf::FloatRect b = t->getBounds();
		const float cx = std::clamp(boomCenter.x, b.left, b.left + b.width);
		const float cy = std::clamp(boomCenter.y, b.top, b.top + b.height);
		const float dx = cx - boomCenter.x, dy = cy - boomCenter.y;
		if (dx * dx + dy * dy <= r2) {
			t->takeDamage(rollDamage(m.dmgMin(), m.dmgMax()), m.info().element);
			aoeHit = true;
		}
	}
	if (aoeHit) playSound(m.info().hitSound);

	out.emplace_back(m.info(), 1, boomCenter, m.direction(),
		0.f, 0, 0, 0.f, 0.f, m_playSound);
}

void MissileManager::commitSpawned(std::vector<Missile>& spawned) {
	for (Missile& m : spawned) m_missiles.push_back(std::move(m));
}

void MissileManager::reap() {
	m_missiles.erase(std::remove_if(m_missiles.begin(), m_missiles.end(),
		[](const Missile& m) { return m.dead(); }), m_missiles.end());
}

void MissileManager::draw(sf::RenderTarget& target, bool debug) const {
	for (const Missile& m : m_missiles)
		m.draw(target);
#ifdef DEBUG_DRAW_HITBOX
	if (debug)
		for (auto& m : m_missiles)
			m.drawHitbox(target);
#endif
}


void MissileManager::castSpell(const SpellInfo& spell, const sf::Vector2f& from,
	const sf::Vector2f& to, int slvl, int clvl)
{
	if (!spell.isValid()) return;

	// Урон: база из missiles.csv + бонусы уровней заклинания и мага
	auto damage = [&](const MissileInfo& m) {
		const int bonus = spell.dmgPerSlvl * slvl + spell.dmgPerClvl * clvl;
		return std::make_pair(m.dmgMin + bonus, m.dmgMax + bonus);
	};

	// Направление от кастующего к точке каста, нормализованное.
	// Клик в себя — летим вправо, не делим на ноль
	sf::Vector2f dir = to - from;
	const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
	if (len > 0.0001f) dir /= len;
	else dir = { 1.f, 0.f };

	for (const std::string& name : spell.missiles) {
		const MissileInfo& m = MissileRegistry::get(name);
		if (!m.isValid()) continue;
		const auto dmg = damage(m);

		// Звук снаряда, если у него свой; иначе общий звук заклинания
		playSound(!m.castSound.empty() ? m.castSound : spell.castSound);

		switch (m.type) {
		case MissileType::Projectile:
			spawnProjectile(m, from, dir, dmg.first, dmg.second, kSpellSpeed, kSpellRange);
			break;

		case MissileType::ChargedBolt:
			// Два болта из одной точки вдоль направления каста.
			// Фазы и амплитуды рыскания каждый болт берёт себе сам при рождении
			spawnProjectile(m, from, dir, dmg.first, dmg.second, kSpellSpeed, kBoltRange);
			spawnProjectile(m, from, dir, dmg.first, dmg.second, kSpellSpeed, kBoltRange);
			break;

		case MissileType::Wall:
			spawnWall(m, to);
			break;
		case MissileType::Turret:
			// Guard: дракон-стража спавнится в точке каста и живёт до конца боя
			spawnEffect(m, 0, to, dir, dmg.first, dmg.second, kGuardDuration);
			break;

		default:
			// aura, flash, ring, turret, summon, cone — пока визуал в точке,
			// поведение каждого типа дописываем по мере заполнения таблиц
			// Портал — стационарный эффект без урона, с особой жизнью
			if (m.id == MissileId::TownPortal) {
				spawnPortal(m, to);
				break;
			}
			spawnEffect(m, 0, to, dir, dmg.first, dmg.second);
			break;
		}
	}
}

void MissileManager::shootArrow(Player* player, const sf::Vector2f& to,
	int dmgMin, int dmgMax)
{
	if (!player) return;
	const MissileInfo& arrow = MissileRegistry::get("Arrows");
	if (!arrow.isValid()) return;

	const sf::FloatRect pb = player->getBounds();
	const sf::Vector2f from(pb.left + pb.width / 2.f, pb.top + pb.height / 2.f);

	sf::Vector2f dir = to - from;
	const float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
	if (len < 1.f) return;
	dir /= len;
	playSound(arrow.castSound);
	spawnProjectile(arrow, from, dir, dmgMin, dmgMax, kArrowSpeed, kArrowRange);
}


Missile MissileManager::makeProjectile(const MissileInfo& m, const sf::Vector2f& from,
	const sf::Vector2f& dir, int dmgMin, int dmgMax, float speed, float range)
{
	const float hx = static_cast<float>(m.hitbox.left) + static_cast<float>(m.hitbox.width) * 0.5f;
	const float hy = static_cast<float>(m.hitbox.top) + static_cast<float>(m.hitbox.height) * 0.5f;
	return Missile(m, 0, from - sf::Vector2f(hx, hy), dir, speed, dmgMin, dmgMax, range, 0.f, m_playSound);
}

void MissileManager::spawnProjectile(const MissileInfo& m, const sf::Vector2f& from,
	const sf::Vector2f& dir, int dmgMin, int dmgMax, float speed, float range)
{
	m_missiles.push_back(makeProjectile(m, from, dir, dmgMin, dmgMax, speed, range));
}

void MissileManager::spawnEffect(const MissileInfo& m, int gfxPart,
	const sf::Vector2f& pos, const sf::Vector2f& dir, int dmgMin, int dmgMax, float lifeTime)
{
	if (!m.hasGfx()) return;
	m_missiles.emplace_back(m, gfxPart, pos, dir, 0.f,
		dmgMin, dmgMax, 0.f, lifeTime, m_playSound);
}


void MissileManager::spawnWall(const MissileInfo& m, const sf::Vector2f& center) {
	// Стена из клеток поперёк направления каста. Пока горизонтальная —
	// поворот стены по направлению допишем, когда до неё дойдёт очередь
	const float cell = static_cast<float>(kTileSize);

	// Точка каста = низ сплошной зоны средней клетки:
	//   низ зоны  = pos.y + hitbox.top + hitbox.height  →  pos.y = center.y - (top + height)
	//   центр зоны по X = pos.x + hitbox.left + width/2 →  pos.x = center.x - (left + width/2)
	const float ox = static_cast<float>(m.hitbox.left) + static_cast<float>(m.hitbox.width) * 0.5f;
	const float oy = static_cast<float>(m.hitbox.top) + static_cast<float>(m.hitbox.height);
	const sf::Vector2f anchor = center - sf::Vector2f(ox, oy);

	for (int i = 0; i < kWallCells; ++i) {
		const float offset = (i - (kWallCells - 1) / 2.f) * cell;
		m_missiles.emplace_back(m, 0, anchor + sf::Vector2f(offset, 0.f),
			sf::Vector2f(), 0.f, m.dmgMin, m.dmgMax, 0.f, kWallDuration, m_playSound);
	}
}

void MissileManager::guardFire(const Missile& dragon,
	const std::vector<ICombatTarget*>& targets, std::vector<Missile>& out)
{
	const MissileInfo& bolt = MissileRegistry::get("Firebolt");
	if (!bolt.isValid()) return;

	const sf::Vector2f from = dragon.position();

	// Живые цели в радиусе зрения дракона
	std::vector<ICombatTarget*> inRange;
	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive()) continue;
		const sf::FloatRect b = t->getBounds();
		const sf::Vector2f d(b.left + b.width / 2.f - from.x,
			b.top + b.height / 2.f - from.y);
		if (d.x * d.x + d.y * d.y <= kGuardAimRange * kGuardAimRange)
			inRange.push_back(t);
	}

	// Три головы: каждая ищет ближайшего монстра в своём секторе ±60°,
	// не нашла — плюёт в базовое направление с дрейфом ±8°.
	// Секторы по 120° накрывают весь круг, мёртвых зон нет
	static const sf::Vector2f kDirs[3] = {
		sf::Vector2f(-1.f,  0.f),   // запад
		sf::Vector2f(1.f, -1.f),   // северо-восток
		sf::Vector2f(1.f,  1.f),   // юго-восток
	};

	for (const sf::Vector2f& base : kDirs) {
		const float baseAngle = std::atan2(base.y, base.x);

		// Ближайший монстр, чей угол до дракона попадает в сектор этой головы
		ICombatTarget* best = nullptr;
		float bestDist = kGuardAimRange * kGuardAimRange;
		for (ICombatTarget* t : inRange) {
			const sf::FloatRect b = t->getBounds();
			const sf::Vector2f d(b.left + b.width / 2.f - from.x,
				b.top + b.height / 2.f - from.y);
			const float dist2 = d.x * d.x + d.y * d.y;
			if (dist2 >= bestDist) continue;
			float diff = std::fabs(std::atan2(d.y, d.x) - baseAngle);
			if (diff > kPi) diff = 2.f * kPi - diff;
			if (diff > kGuardSector / 2.f) continue;   // не в секторе этой головы
			bestDist = dist2;
			best = t;
		}

		sf::Vector2f aim;
		if (best) {
			// Точно в центр монстра
			const sf::FloatRect b = best->getBounds();
			aim = normalized(sf::Vector2f(
				b.left + b.width / 2.f, b.top + b.height / 2.f) - from);
		}
		else {
			// В пустоту — базовое направление с дрейфом ±8°
			std::uniform_real_distribution<float> drift(-kGuardFireDrift, kGuardFireDrift);
			const float angle = baseAngle + drift(rng());
			aim = { std::cos(angle), std::sin(angle) };
		}

		// Вылет не из центра дракона, а на пару клеток вперёд по курсу болта —
		// иначе файрболт рождается у него в «лице»
		const sf::Vector2f muzzle = from + aim * kGuardMuzzleOffset;

		// Урон дракона (10–20 + бонусы slvl/clvl), скорость как у заклинаний,
		// дальность = радиус зрения: плевать дальше, чем дракон видит, незачем
		out.push_back(makeProjectile(bolt, muzzle, aim,
			dragon.dmgMin(), dragon.dmgMax(), kSpellSpeed, kGuardAimRange));
	}

	// Один звук на весь залп, а не три наложенных друг на друга
	playSound(bolt.castSound);
}



void MissileManager::spawnPortal(const MissileInfo& m, const sf::Vector2f& center) {
	// Точка каста — центр зоны портала, как у снарядов
	const float hx = static_cast<float>(m.hitbox.left) + static_cast<float>(m.hitbox.width) * 0.5f;
	const float hy = static_cast<float>(m.hitbox.top) + static_cast<float>(m.hitbox.height) * 0.5f;
	m_missiles.emplace_back(m, 0, center - sf::Vector2f(hx, hy), sf::Vector2f(),
		0.f, 0, 0, 0.f, kPortalDuration, m_playSound);
}



