#include "panels/spells_panel.hpp"
#include "main/asset_manager.hpp"
#include "main/window.hpp"
#include "entities/player.hpp"
#include "panels/control_panel.hpp"
#include <algorithm>
#include <cassert>

SpellsPanel::SpellsPanel(SharedContext& context) : m_context(context) {
	// resize обязателен: вектор по умолчанию пуст, а ниже идёт запись
	// по индексам. Спрайты хранят внешний указатель на текстуру,
	// так что перемещение элементов вектора для них безопасно
	m_buttonSprites.resize(4);
	m_buttonRects.resize(4);
	m_groups.resize(4);
	m_iconRects.resize(7);
	m_textRects.resize(7);

	onCreate();
}

// =========================================================================
// onCreate
// =========================================================================

void SpellsPanel::onCreate() {
	loadResources();

	// Группы 1..4 собираются из реестра: всё, что есть в spells.csv,
	// попадает на панель само — новые строки таблицы добавлять в код не нужно
	for (SpellId id : SpellRegistry::all()) {
		const SpellInfo& s = SpellRegistry::get(id);
		if (s.group >= 1 && s.group <= 4)
			m_groups[static_cast<size_t>(s.group) - 1].push_back(id);
	}

	const sf::RenderWindow* window = m_context.m_windowPtr->getRenderWindow();
	const sf::Vector2f winSize(static_cast<float>(window->getSize().x),
		static_cast<float>(window->getSize().y));

	const float width = m_panelSprite.getGlobalBounds().width;
	const float height = m_panelSprite.getGlobalBounds().height;

	// Сначала позиция, потом ячейки — иначе прямоугольники считаются от (0,0)
	m_panelSprite.setPosition(static_cast<int>(winSize.x) / 2,
		static_cast<int>(winSize.y) - height - 144.f);
	createPanelButtons();

	m_information.setFont(*m_context.m_fontPtr);
	m_information.setStyle(sf::Text::Italic);
	m_information.setCharacterSize(12);
	m_information.setFillColor(sf::Color::White);
}

void SpellsPanel::loadResources() {
	m_panelSprite.setTexture(AssetManager::getTexture("res/spell/spellsPanel.png"));

	for (size_t i = 0; i < m_buttonSprites.size(); ++i)
		m_buttonSprites[i].setTexture(AssetManager::getTexture(
			"res/spell/spellbut/spellbut" + std::to_string(i + 1) + ".png"));
}

void SpellsPanel::createPanelButtons() {
	const sf::Vector2i p(static_cast<int>(m_panelSprite.getPosition().x),
		static_cast<int>(m_panelSprite.getPosition().y));

	// Строки заклинаний: иконка 40x40 + область справки 
	for (size_t i = 0; i < m_iconRects.size(); ++i) {
		const int offset = 18 + static_cast<int>(i) * 43;
		m_iconRects[i] = sf::IntRect(p.x + 9, p.y + offset, 40, 40);
		m_textRects[i] = sf::IntRect(p.x + 60, p.y + offset, 245, 40);
	}

	// Кнопки управления группами — размером с саму картинку кнопки
	const auto size = m_buttonSprites[0].getTexture()->getSize();
	const int bw = static_cast<int>(size.x);
	const int bh = static_cast<int>(size.y);
	m_buttonRects[0] = sf::IntRect(p.x + 8, p.y + 321, bw, bh);
	m_buttonRects[1] = sf::IntRect(p.x + 84, p.y + 321, bw, bh);
	m_buttonRects[2] = sf::IntRect(p.x + 162, p.y + 321, bw, bh);
	m_buttonRects[3] = sf::IntRect(p.x + 238, p.y + 321, bw, bh);
}

// =========================================================================
// Ввод
// =========================================================================

bool SpellsPanel::handleClick(const sf::Vector2i& mousePos) {
	if (!m_isOpen)
		return false;

	const sf::FloatRect bounds = m_panelSprite.getGlobalBounds();
	if (!bounds.contains(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y)))
		return false;

	const sf::Vector2i m(mousePos.x, mousePos.y);

	// Кнопки групп — переключение активной группы
	for (size_t i = 0; i < m_buttonRects.size(); ++i) {
		if (m_buttonRects[i].contains(m)) {
			m_activeGroup = i;
			return true;
		}
	}

	// Иконки заклинаний активной группы — выбор заклинания.
	// Видимых ячеек всего 7, лишнее в группе не рисуется и не кликается
	const std::vector<SpellId>& group = m_groups[m_activeGroup];
	const size_t visible = std::min(group.size(), m_iconRects.size());
	for (size_t i = 0; i < visible; ++i) {
		if (m_iconRects[i].contains(m)) {
			selectSpell(group[i]);
			return true;
		}
	}

	return true;   // клик по открытой панели съеден в любом случае
}

void SpellsPanel::selectSpell(SpellId id) {
	m_selectedSpell = id;
	const SpellInfo& info = SpellRegistry::get(id);

	if (auto* player = m_context.m_playerPtr)
		player->setCurrentSpell(id);

	if (auto* cp = m_context.m_controlPanelPtr)
		cp->onSpellChosen(id);   // единственный вызов: флаг + иконка вместе
}

// =========================================================================
// Отрисовка
// =========================================================================

void SpellsPanel::render(sf::RenderTarget* target) {
	if (!m_isOpen || !target)
		return;

	target->draw(m_panelSprite);
	drawGroupButtons(target);
	drawSpellList(target);
}

void SpellsPanel::drawGroupButtons(sf::RenderTarget* target) {
	// Вдавленная кнопка активной группы поверх фона панели.
	// Остальные кнопки отрисованы на самой текстуре панели — как в
	// оригинале, где drawImage рисовал только выбранную
	const sf::IntRect& rect = m_buttonRects[m_activeGroup];
	m_buttonSprites[m_activeGroup].setPosition(
		static_cast<float>(rect.left), static_cast<float>(rect.top));
	target->draw(m_buttonSprites[m_activeGroup]);
}

void SpellsPanel::drawSpellList(sf::RenderTarget* target) {
	const std::vector<SpellId>& group = m_groups[m_activeGroup];
	const size_t visible = std::min(group.size(), m_iconRects.size());

	for (size_t i = 0; i < visible; ++i) {
		const SpellInfo& info = SpellRegistry::get(group[i]);

		sf::Sprite icon(AssetManager::getTexture(info.smallIconPath));
		const auto ts = icon.getTexture()->getSize();
		icon.setScale(40.f / ts.x, 40.f / ts.y);
		icon.setPosition(static_cast<float>(m_iconRects[i].left),
			static_cast<float>(m_iconRects[i].top));
		target->draw(icon);

		if (group[i] == m_selectedSpell) {
			sf::RectangleShape frame(sf::Vector2f(40.f, 40.f));
			frame.setFillColor(sf::Color::Transparent);
			frame.setOutlineColor(sf::Color::Yellow);
			frame.setOutlineThickness(2.f);
			frame.setPosition(static_cast<float>(m_iconRects[i].left),
				static_cast<float>(m_iconRects[i].top));
			target->draw(frame);
		}

		drawDescription(target, info.desc, m_textRects[i]);
	}

}

void SpellsPanel::drawDescription(sf::RenderTarget* target, const std::string& text,
	const sf::IntRect& rect)
{
	// Справка: строки через \n, шаг 16 пикселей — как split("\n") + textY += 16
	size_t start = 0;
	int lineY = 0;
	while (true) {
		const size_t nl = text.find('\n', start);
		std::string line = (nl == std::string::npos)
			? text.substr(start)
			: text.substr(start, nl - start);

		// Срезать \r, оставшийся от Windows-концов строк в CSV
		if (!line.empty() && line.back() == '\r')
			line.pop_back();

		// CSV в UTF-8, sf::Text ждёт utf32 — конвертируем явно
		m_information.setString(
			sf::String::fromUtf8(line.begin(), line.end()));
		const float w = m_information.getGlobalBounds().width;

		m_information.setPosition(
			rect.left + (rect.width - w) / 2.f,
			static_cast<float>(rect.top + lineY + 2));

		target->draw(m_information);
		lineY += 16;

		if (nl == std::string::npos)
			break;
		start = nl + 1;
	}
}
