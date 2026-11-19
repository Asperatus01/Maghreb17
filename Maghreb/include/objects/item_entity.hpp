#pragma once
#include "entities/entity.hpp"
#include "objects/item_registry.hpp"       // структура Item
#include "objects/sprite_effect.hpp"   // твои эффекты
#include "main/animator.hpp"           // Animator

class ItemEntity : public Entity {
public:
    // Конструктор теперь явно хранит указатель на данные предмета
    ItemEntity(SharedContext& context, const Item* templateData);
    ~ItemEntity() override;

    sf::Sprite getSprite() { return m_sprite; }

    void update(sf::Time const dt) override;
    void draw(sf::RenderTarget& target) const override;

private:
    // --- ГЛАВНОЕ ИСПРАВЛЕНИЕ ---
    const Item* m_templateData = nullptr;

    // Текстуры и спрайты
    //sf::Texture m_texture;
    sf::Texture m_strokeTexture;
    sf::Texture m_redTexture;
    sf::Texture m_invTexture;

    sf::Sprite m_primarySprite; // Для инвентаря / статики
    sf::Sprite m_strokeSprite;
    sf::Sprite m_redSprite;
    sf::Sprite m_lastFrame;

    // Анимация
    sf::Sprite m_sprite;        // Сюда Animator будет писать текущий кадр
    Animator m_animator;

    bool m_hasPlayedSound = false;
};
