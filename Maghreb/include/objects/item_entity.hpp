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

    sf::Sprite getSprite() const { return m_sprite; }
    sf::Sprite getPrimarySprite() const { return m_primarySprite; }
    sf::Sprite getStrokeSprite() const { return m_strokeSprite; }
    sf::Sprite getRedSprite() const { return m_redSprite; }

    bool contains(const sf::Vector2f& pos) const;

    // Блок функций для управления лутом
    
    //std::unique_ptr<Entity> releaseLoot() {	return std::move(m_loot); }
    // Вызов в момент открытия ларца (там, где лут выпускается в мир):
    void releaseLoot(Entity& storage);

    void launch(const sf::Vector2f& velocity);

    bool hasLoot() const { return m_loot != nullptr; }

    void update(sf::Time const dt) override;
    void draw(sf::RenderTarget& target) const override;

    int m_count = 1;   // число предметов в стопке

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

    SharedContext m_context;

    bool m_hasPlayedSound = false;
};
