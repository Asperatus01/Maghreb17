#pragma once

#include "main/shared_context.hpp"
#include <SFML/Graphics.hpp>

class Panel {
public:
    explicit Panel(SharedContext& context) : m_context(context) {}
    virtual ~Panel() = default;

    // Запрет копирования: панель владеет спрайтами и контекстом по ссылке
    Panel(const Panel&) = delete;
    Panel& operator=(const Panel&) = delete;

    // --- Жизненный цикл ---
    virtual void onCreate() = 0;      // загрузка ресурсов, раскладка
    virtual void onDestroy() {}       // необязательный хук

    // --- Кадр ---
    virtual void update(const sf::Vector2f& mousePos, const sf::Time dt) {}  // состояние, не рисование
    virtual void draw(sf::RenderTarget& target) const = 0;          // только отображение

    // --- Клики: true — клик поглощён, дальше в мир не идёт ---
    virtual bool handleClick(const sf::Vector2f& mousePos) { return false; }

    // --- Общий хелпер: прижать к низу окна, центрировать по X ---
    sf::Vector2f alignToBottomCenter(const sf::Vector2u& size) const;

protected:
    SharedContext& m_context;
};
