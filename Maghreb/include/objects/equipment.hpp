#pragma once

class ItemEntity;

struct Equipment {
    Equipment()
        : m_weapon(nullptr)
        , m_shield(nullptr)
        , m_helmet(nullptr)
        , m_armor(nullptr)
        , m_amulet(nullptr)
        , m_leftRing(nullptr)
        , m_rightRing(nullptr) {}

    ItemEntity* m_weapon;
    ItemEntity* m_shield;
    ItemEntity* m_helmet;
    ItemEntity* m_armor;
    ItemEntity* m_amulet;
    ItemEntity* m_leftRing;
    ItemEntity* m_rightRing;

    bool isTwoHanded() const;
    void clear(); 
};
