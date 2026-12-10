#include "magic/missile.hpp"
#include "main/asset_manager.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <iostream>

namespace {
	constexpr float kFps = 20.f;          // скорость анимации снарядов, кадров/с
	constexpr float kPi = 3.14159265f;
	// ChargedBolt: полный конус 30° → полураствор 15°.
    // tan(полураствора) — наклон стенки конуса: сколько пикселей поперёк
    // «положено» болту на каждый пиксель пути
	constexpr float kConeHalfAngle = 15.f * kPi / 180.f;
	constexpr float kBoltWaveLength = 256.f;     // пикселей пути на один период синуса
	constexpr float kEffectHitInterval = 0.25f;  // сек между тиками урона стационарных эффектов
	constexpr float kFlameWaveSpeed = 40.f;       // скорость волны, пикс/сек — подбери на глаз
	constexpr float kFlameWaveLife = 6.f;         // жизнь волны, сек (включая разгорающуюся фазу)



	std::mt19937& rng() {
		static std::mt19937 gen{ std::random_device{}() };
		return gen;
	}

	sf::Vector2f normalized(const sf::Vector2f& v) {
		const float len = std::sqrt(v.x * v.x + v.y * v.y);
		return len > 0.0001f ? v / len : sf::Vector2f(0.f, 0.f);
	}

	// Номер файла-линейки по углу полёта: 0 — вправо, дальше по часовой.
	// lines = 16 (fireba, holy), 8 (firerun, sklball), 1 (остальные — всегда 0).
	// Номер файла-линейки по углу полёта.
	// Diablo-графика: линейка 0 смотрит вниз (юг), дальше ряды по часовой:
	// 16 линеечек — 0 юг, 4 запад, 8 север, 12 восток.
	// 8 линеечек — 0 юг, 2 запад, 4 север, 6 восток (firerun, sklball).
	// 1 линейка — без направления, всегда 0
	int directionRow(const sf::Vector2f& dir, int lines) {
		if (dir.x == 0.f && dir.y == 0.f) return 0;
		float deg = std::atan2(dir.y, dir.x) * 180.f / kPi;
		if (deg < 0.f) deg += 360.f;
		const float step = 360.f / lines;
		int row = static_cast<int>(std::round((deg - 90.f) / step));
		row %= lines;
		if (row < 0) row += lines;
		return row;
	}

}

Missile::Missile(const MissileInfo& info, int gfxPart, const sf::Vector2f& origin,
	const sf::Vector2f& direction, float speed,
	int dmgMin, int dmgMax, float maxDistance, float lifeTime,
	std::function<void(const std::string&)> playSound)
	: m_info(&info), m_part(gfxPart), m_pos(origin), m_dir(normalized(direction)),
	m_speed(speed), m_maxDistance(maxDistance), m_lifeTime(lifeTime),
	m_dmgMin(dmgMin), m_dmgMax(dmgMax), m_playSound(std::move(playSound))
{
	if (m_info->hasGfx() && m_part < static_cast<int>(m_info->gfx.size())) {
		const MissileGfxPart& part = m_info->gfx[m_part];
		m_row = m_info->directional ? 0 : directionRow(m_dir, part.lines);
		// FireWave: сперва разгорается на месте, движение включит
        // переключение на рабочий фрагмент; живёт константное время
		if (m_info->type == MissileType::FlameWave) {
			m_speed = 0.f;
			m_lifeTime = kFlameWaveLife;
			m_perp = sf::Vector2f(-m_dir.y, m_dir.x);   // пригодится для OBB-зоны позже
		}

		// Зацикливаем для всех движущихся заклинаний
		m_loop = !m_info->directional && (part.loop || (m_speed > 0.f && m_part == 0));

		// Guard: рабочий фрагмент (guard23) обязан циклиться, иначе
		// после guard01 дракон умрёт, не дойдя до залпа
		if (m_info->type == MissileType::Turret)
			m_loop = (m_part + 1 == static_cast<int>(m_info->gfx.size()));

	}
	if (m_info->type == MissileType::ChargedBolt) {
		m_baseDir = m_dir;
		m_perp = sf::Vector2f(-m_dir.y, m_dir.x);
		std::uniform_real_distribution<float> phase(0.f, 2.f * kPi);
		std::uniform_real_distribution<float> amp(0.8f, 1.2f);   // разброс ~20%
		m_phase = phase(rng());
		m_ampScale = amp(rng());
	}
	// Эффекты спавнятся менеджером со вторым gfx-фрагментом или типом Flash:
    // зона и спрайт центрируются на точке спавна
	m_effect = (gfxPart > 0) || m_info->type == MissileType::Flash
		|| m_info->type == MissileType::FlameWave;
	// В конструкторе Missile:
	m_chains = (m_info->id == MissileId::ChainLightning) ? 3 : 0;

	updateSolidArea();   // зона валидна с первого кадра, до первого update
}

sf::FloatRect Missile::bounds() const {
	const sf::IntRect& hb = m_info->hitbox;
	if (hb.width > 0 && hb.height > 0)
		return { m_pos.x - hb.width / 2.f, m_pos.y - hb.height / 2.f,
				 static_cast<float>(hb.width), static_cast<float>(hb.height) };
	// Хитбокс не задан — берём размер кадра
	if (!m_info->hasGfx() || m_part >= static_cast<int>(m_info->gfx.size()))
		return { m_pos.x, m_pos.y, 0.f, 0.f };
	const MissileGfxPart& part = m_info->gfx[m_part];
	const auto ts = AssetManager::getTexture(part.filePath(m_row)).getSize();
	const float fw = static_cast<float>(ts.x) / part.frames;
	const float fh = static_cast<float>(ts.y);   // файл = одна линейка целиком
	return { m_pos.x - fw / 2.f, m_pos.y - fh / 2.f, fw, fh };
}

int Missile::currentFrame() const {
	if (m_part >= static_cast<int>(m_info->gfx.size())) return 0;
	const MissileGfxPart& part = m_info->gfx[m_part];
	int frame = static_cast<int>(m_frameTime * kFps);
	if (m_loop) frame %= part.frames;
	else frame = std::min(frame, part.frames - 1);
	return frame;
}


void Missile::steer(float dt, const std::vector<ICombatTarget*>& targets) {
	ICombatTarget* best = nullptr;
	float bestDist = std::numeric_limits<float>::max();

	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive()) continue;
		const sf::FloatRect b = t->getBounds();
		const sf::Vector2f c(b.left + b.width / 2.f, b.top + b.height / 2.f);
		const sf::Vector2f d = c - m_pos;
		const float dist = d.x * d.x + d.y * d.y;
		if (dist < bestDist) { bestDist = dist; best = t; }
	}
	if (!best) return;

	const sf::FloatRect b = best->getBounds();
	const sf::Vector2f desired = normalized(sf::Vector2f(
		b.left + b.width / 2.f, b.top + b.height / 2.f) - m_pos);

	// Плавный доворот к цели, чтобы снаряд не дёргался.
	// m_row пересчитывается — draw каждый кадр собирает путь по нему,
	// так что самонаводящийся снаряд сам подхватит линейку нового направления
	const float k = std::min(1.f, dt * 5.f);
	m_dir = normalized(m_dir * (1.f - k) + desired * k);
	m_row = directionRow(m_dir, m_info->gfx[m_part].lines);
}

void Missile::updateSolidArea() {
	const sf::IntRect& hb = m_info->hitbox;
	if (m_info->id == MissileId::Inferno && hb.width > 0 && hb.height > 0) {
		// Столб: картинка приколота к точке каста нижней гранью зоны,
		// поэтому зона считается от того же якоря, что и спрайт
		const MissileGfxPart& part = m_info->gfx[m_part];
		const auto ts = AssetManager::getTexture(part.filePath(m_row)).getSize();
		const float anchorX = static_cast<float>(ts.x) / (2.f * part.frames);
		const float anchorY = static_cast<float>(hb.top + hb.height);
		m_solidAreaWorld.left = m_pos.x - anchorX + static_cast<float>(hb.left);
		m_solidAreaWorld.top = m_pos.y - anchorY + static_cast<float>(hb.top);
		m_solidAreaWorld.width = static_cast<float>(hb.width);
		m_solidAreaWorld.height = static_cast<float>(hb.height);
		return;
	}
	if (m_effect) {
		// Эффект: зона центрирована на точке спавна — центр зоны,
		// спрайта и радиуса поражения совпадают по построению
		m_solidAreaWorld.left = m_pos.x - m_info->hitbox.width / 2.f;
		m_solidAreaWorld.top = m_pos.y - m_info->hitbox.height / 2.f;
	}
	else {
		m_solidAreaWorld.left = m_pos.x + m_info->hitbox.left;
		m_solidAreaWorld.top = m_pos.y + m_info->hitbox.top;
	}
	m_solidAreaWorld.width = static_cast<float>(m_info->hitbox.width);
	m_solidAreaWorld.height = static_cast<float>(m_info->hitbox.height);
}


void Missile::update(float dt, const std::vector<ICombatTarget*>& targets) {
	if (m_dead) return;
	m_age += dt;
	m_frameTime += dt;

	if (m_speed > 0.f && advanceFlight(dt, targets)) return;  // израсходована дальность
	if (checkLifeTime()) return;
	if (checkDirectHits(targets)) return;                     // прямое попадание — кадр завершён
	checkPortalEntry(targets);
	applyTickDamage(dt, targets);
	updateGfx();
	updateGuardFireFrame();
}

// Полёт: самонаведение, перемещение, рыскание ChargedBolt, расход дальности.
// true — снаряд израсходовал дальность и погиб на этом кадре
bool Missile::advanceFlight(float dt, const std::vector<ICombatTarget*>& targets) {
	if (m_info->homing) steer(dt, targets);
	m_pos += m_dir * m_speed * dt;
	// ChargedBolt: поперечное рыскание синусом вдоль пути.
	// Амплитуда растёт от нуля линейно с пройденной дистанцией,
	// к границе дальности достигая стенок конуса ±15°
	if (m_info->type == MissileType::ChargedBolt) {
		const float s = m_travelled;
		const float amplitude = std::tan(kConeHalfAngle) * s * m_ampScale;
		const float lateral = amplitude *
			std::sin(m_phase + s * (2.f * kPi / kBoltWaveLength));
		m_pos += m_perp * (lateral - m_lateral);
		m_lateral = lateral;
	}
	m_travelled += m_speed * dt;
	updateSolidArea();
	// Guard дальности: у волны огня maxDistance = 0 — без проверки
	// она умирала бы на первом же кадре (m_travelled >= 0 всегда)
	if (m_maxDistance > 0.f && m_travelled >= m_maxDistance) {
		m_dead = true;
		m_explosionPending = m_info->gfx.size() > 1;   // fireba -> fireplar
		return true;
	}
	return false;
}

// Жизнь по времени: стены, портал, волна огня и стойкие эффекты
bool Missile::checkLifeTime() {
	if (m_lifeTime > 0.f && m_age >= m_lifeTime) { m_dead = true; return true; }
	return false;
}

// Прямые попадания — только у летящих снарядов с уроном.
// Волна огня движется, но сквозь всё проходит: гаснет только по времени.
// true — попали: урон нанесён, снаряд погиб
bool Missile::checkDirectHits(const std::vector<ICombatTarget*>& targets) {
	if (m_speed <= 0.f || m_info->type == MissileType::FlameWave) return false;
	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive()) continue;
		if (t == m_immune) continue;   // цепной болт не бьёт того, от кого прилетел
		// HolyBolt проходит сквозь всё, кроме нежити
		if (m_info->id == MissileId::HolyBolt && !t->isUndead()) continue;
		if (m_solidAreaWorld.intersects(t->getBounds())) {
			std::uniform_int_distribution<int> dist(m_dmgMin, m_dmgMax);
			m_hitTarget = t;
			t->takeDamage(dist(rng()), m_info->element);
			if (!m_info->hitSound.empty() && m_playSound) m_playSound(m_info->hitSound);
			m_dead = true;
			m_explosionPending = m_info->gfx.size() > 1;
			return true;
		}
	}
	return false;
}

// Портал: игрок вошёл в зону — портал закрывается
// (телепортацию в город добавим, когда город появится)
void Missile::checkPortalEntry(const std::vector<ICombatTarget*>& targets) {
	if (m_info->id != MissileId::TownPortal) return;
	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive() || !t->isPlayer()) continue;
		if (m_solidAreaWorld.intersects(t->getBounds())) {
			m_dead = true;
			break;   // TODO: телепортация в город
		}
	}
}

// Урон тиками: стационарные эффекты (Inferno, Firewall)
// и движущаяся волна огня (её зона едет вместе с волной)
void Missile::applyTickDamage(float dt, const std::vector<ICombatTarget*>& targets) {
	if (!((m_speed == 0.f || m_info->type == MissileType::FlameWave)
		&& m_dmgMax > 0 && m_info->type != MissileType::Turret)) return;
	m_tickTimer += dt;
	if (m_tickTimer < kEffectHitInterval) return;
	m_tickTimer = 0.f;
	bool hit = false;
	for (ICombatTarget* t : targets) {
		if (!t || !t->isAlive()) continue;
		if (m_solidAreaWorld.intersects(t->getBounds())) {
			std::uniform_int_distribution<int> dist(m_dmgMin, m_dmgMax);
			t->takeDamage(dist(rng()), m_info->element);
			hit = true;
		}
	}
	if (hit && !m_info->hitSound.empty() && m_playSound)
		m_playSound(m_info->hitSound);
}

// Анимация: у стен, портала и волны огня стартовый фрагмент сменяется
// рабочим (закольцованным), у остальных — кадры кончились, снаряд умирает
void Missile::updateGfx() {
	if (!m_info->hasGfx() || m_info->directional
		|| m_part >= static_cast<int>(m_info->gfx.size())) return;
	const MissileGfxPart& part = m_info->gfx[m_part];
	if (m_frameTime * kFps < part.frames) return;
	// Единственный переключатель: открытие -> рабочий фрагмент.
	// Волна: момент разгорания = момент старта движения
	if ((m_info->type == MissileType::Wall || m_info->id == MissileId::TownPortal
		|| m_info->type == MissileType::FlameWave
		|| m_info->type == MissileType::Turret)
		&& m_part + 1 < static_cast<int>(m_info->gfx.size())) {
		m_part += 1;                       // guard01 -> guard23
		m_frameTime = 0.f;
		m_loop = true;
		if (m_info->type == MissileType::FlameWave)
			m_speed = kFlameWaveSpeed;
	}
	else if (m_loop) {
		m_frameTime = std::fmod(m_frameTime, part.frames / kFps);
	}
	else {
		m_dead = true;                     // одноразовая анимация кончилась
	}
}

// Guard: залп на 16-м кадре guard23 (0-based индекс 15 из 17),
// ровно один раз за цикл — по переходу через этот кадр
void Missile::updateGuardFireFrame() {
	if (m_info->type != MissileType::Turret || !m_loop
		|| m_part + 1 != static_cast<int>(m_info->gfx.size())) return;
	constexpr int kGuardFireFrame = 15;
	const int frame = currentFrame();
	if (frame >= kGuardFireFrame && m_lastFrame < kGuardFireFrame)
		m_guardFirePending = true;
	m_lastFrame = frame;
}

void Missile::drawHitbox(sf::RenderTarget& target) const {
	// Прямоугольник зоны — как раньше
	sf::RectangleShape rect(sf::Vector2f(
		static_cast<float>(m_solidAreaWorld.width),
		static_cast<float>(m_solidAreaWorld.height)));
	rect.setPosition(
		static_cast<float>(m_solidAreaWorld.left),
		static_cast<float>(m_solidAreaWorld.top));
	rect.setFillColor(sf::Color::Transparent);
	rect.setOutlineThickness(1.f);
	rect.setOutlineColor(sf::Color::Cyan);
	target.draw(rect);

	// У взрывной части — окружность поражения AoE
	if (m_part > 0) {
		sf::CircleShape circle(kExplosionRadius);
		circle.setOrigin(kExplosionRadius, kExplosionRadius);   // позиция = центр
		circle.setPosition(
			m_solidAreaWorld.left + m_solidAreaWorld.width / 2.f,
			m_solidAreaWorld.top + m_solidAreaWorld.height / 2.f);
		circle.setFillColor(sf::Color::Transparent);
		circle.setOutlineThickness(1.f);
		circle.setOutlineColor(sf::Color::Yellow);
		target.draw(circle);
	}
}



void Missile::draw(sf::RenderTarget& target) const {
	if (m_dead || !m_info->hasGfx()) return;
	if (m_part >= static_cast<int>(m_info->gfx.size())) return;
	const MissileGfxPart& part = m_info->gfx[m_part];
	if (part.basePath.empty()) return;

	const sf::Texture& tex = AssetManager::getTexture(part.filePath(m_row));
	const auto ts = tex.getSize();
	if (ts.x == 0 || ts.y == 0) return;

	const int fw = static_cast<int>(ts.x) / part.frames;
	const int fh = static_cast<int>(ts.y);

	sf::Sprite s(tex);
	if (m_info->directional) {
		// Кадр = направление: тот же directionRow, что и у линеек,
		// но делит круг по числу кадров (16), а не файлов
		const int dirFrame = directionRow(m_dir, part.frames);
		s.setTextureRect(sf::IntRect(dirFrame * fw, 0, fw, fh));
		//s.setOrigin(fw / 2.f, fh / 2.f);
	}
	else {
		int frame = static_cast<int>(m_frameTime * kFps);
		if (m_loop) frame %= part.frames;
		else frame = std::min(frame, part.frames - 1);
		s.setTextureRect(sf::IntRect(frame * fw, 0, fw, fh));

		// Эффект центрируется на точке спавна: центр спрайта = центр зоны = центр AoE
		if (m_effect) {
			float oy = fh / 2.f;
			if (m_info->id == MissileId::Firebolt) oy += 30.f;
			s.setOrigin(fw / 2.f, oy);
		}
		// Inferno: к точке каста приколота нижняя грань сплошной зоны
		if (m_info->id == MissileId::Inferno) {
			const int anchorY = m_info->hitbox.height > 0
				? m_info->hitbox.top + m_info->hitbox.height   // низ зоны в кадре
				: fh;                                          // зона не задана — низ кадра
			s.setOrigin(fw / 2.f, static_cast<float>(anchorY));
		}

		// Guard: голова дракона центрируется на точке спавна
		if (m_info->type == MissileType::Turret)
			s.setOrigin(fw / 2.f, fh / 2.f);

		// FlameWave: полоса огня перпендикулярна направлению движения.
		// Базовый спрайт горизонтальный, поворот = угол полёта + 90°.
		// setOrigin в центр обязателен: вращение крутит полосу вокруг
		// середины, и волна остаётся на месте каста при любом угле
		if (m_info->type == MissileType::FlameWave) {
			s.setOrigin(fw / 2.f, fh / 2.f);
			s.setRotation(std::atan2(m_dir.y, m_dir.x) * 180.f / kPi + 90.f);
		}

		// Одиночный кадр — поворот по направлению (оставляем для прочих снарядов)
		if (part.frames == 1 && part.lines == 1 && m_speed > 0.f)
			s.setRotation(std::atan2(m_dir.y, m_dir.x) * 180.f / kPi);
	}


	s.setPosition(m_pos);
	target.draw(s);
}
