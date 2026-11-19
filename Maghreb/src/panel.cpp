#include "panels/panel.hpp"

sf::Vector2f Panel::alignToBottomCenter(const sf::Vector2u& size) const
{
    const sf::Vector2u win = m_context.m_renderWindowPtr->getSize();
    const float x = static_cast<float>(win.x) / 2.f - static_cast<float>(size.x) / 2.f;
    const float y = static_cast<float>(win.y) - static_cast<float>(size.y);
    return { x, y };
}
