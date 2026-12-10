#pragma once
#include "entities/entity.hpp"
#include "registry/item_registry.hpp"       // структура Item
#include "objects/sprite_effect.hpp"   // твои эффекты
#include "main/animator.hpp"           // Animator


class ItemEntity : public Entity {
public:
    // Конструктор теперь явно хранит указатель на данные предмета
    ItemEntity(SharedContext& context, const Item* templateData);
    ~ItemEntity() override;

    bool isSameKind(const ItemEntity* other) const;

    sf::Sprite getSprite() const { return m_sprite; }
    sf::Sprite getPrimarySprite() const { return m_primarySprite; }
    sf::Sprite getStrokeSprite() const { return m_strokeSprite; }
    sf::Sprite getRedSprite() const { return m_redSprite; }

    bool contains(const sf::Vector2f& pos) const;

    void setAmount(int amount) { m_amount = amount; }
    int getAmount() const { return m_amount; }

    // Блок функций для управления лутом
    void launch(const sf::Vector2f& velocity);

    bool hasLoot() const { return m_loot != nullptr; }
    
    // Использовать предмет. false — эффект не применился (предмет не тратится).
    // Эффект применяется только к игроку. Уничтожение и уменьшение стопки — снаружи, не здесь
    virtual bool use();
    bool usePotion(Player* player);
    bool useScroll(Player* player);

    // Поиск предмета мира под точкой в переданном списке.
    // worldPos — мировые координаты. Статический: перебирает
    // чужой список, сам предмет лишь один из кандидатов
    static ItemEntity* findUnderCursor(
        const std::vector<std::unique_ptr<ItemEntity>>& items,
        const sf::Vector2f& worldPos);

    // В заголовок ItemEntity (приватный хелпер):
    // Габариты предмета в мировых координатах: позиция сущности +
    // локальные размеры спрайта (спрайт не привязан к позиции сущности —
    // она передаётся ему только при отрисовке)
    sf::FloatRect getWorldBounds() const;



    void update(sf::Time const dt) override;
    void draw(sf::RenderTarget& target) const override;
    // Рисуем изображение в инвентаре
    void drawIcon(sf::RenderTarget& target, const sf::Vector2f& pos) const;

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

    int m_amount = 0;

    SharedContext m_context;

    bool m_hasPlayedSound = false;
};
