#include "hero.hpp"

namespace game
{
Hero::Hero(std::string name, int health, int mana, int luck)
    : Combatant{ std::move(name), 1, health }, m_mana{ mana }, m_maxMana{ mana }, m_luck{ luck }
{
    m_bag.Add(MakePotion(PotionKind::eHealth));
    m_bag.Add(MakePotion(PotionKind::eHealth));
    m_bag.Add(MakePotion(PotionKind::eMana));
}

int Hero::SpellCost(SpellElement element) const
{
    const int cost = SPELLS[static_cast<std::size_t>(element)].manaCost;
    return cost * (100 - m_weapon->ManaDiscount()) / 100;
}

bool Hero::Spend(Gold gold)
{
    if (m_gold < gold)
    {
        return false;
    }
    m_gold -= gold;
    return true;
}

int Hero::GainExperience(int experience)
{
    m_experience += experience;
    int gained = 0;
    while (m_level < MAX_LEVEL && m_experience >= XP_FOR_LEVEL[static_cast<std::size_t>(m_level)])
    {
        ++m_level;
        ++gained;
        AddMaxHealth(HealthPerLevel());
        AddMaxMana(ManaPerLevel());
        Heal(m_maxHealth / 4);
        RestoreMana(m_maxMana / 4);
    }
    return gained;
}

void Hero::Equip(const ItemPtr& item)
{
    if (auto weapon = std::dynamic_pointer_cast<Weapon>(item))
    {
        if (std::dynamic_pointer_cast<MagicStaff>(item) && GetClass() != HeroClass::eMage)
        {
            ui::Say("Посох не отзывается: он подчиняется только магу.", ui::RED);
            return;
        }
        m_weapon = std::move(weapon);
    }
    else if (auto armor = std::dynamic_pointer_cast<Armor>(item))
    {
        m_armor = std::move(armor);
    }
    else
    {
        return;
    }
    ui::Say("Экипировано: " + item->GetName(), ui::GREEN);
}

void Hero::Give(const ItemPtr& item)
{
    if (m_bag.Add(item))
    {
        ui::Say("  + " + item->GetName() + " (" + item->Describe() + ")", ui::GREEN);
    }
    else
    {
        ui::Say("Сумка полна: «" + item->GetName() + "» остаётся в темноте.", ui::RED);
    }
}

namespace
{
void Start(Hero& hero, const ItemPtr& weapon, const ItemPtr& armor)
{
    hero.Bag().Add(weapon);
    hero.Bag().Add(armor);
    const bool quiet = ui::quiet;
    ui::quiet = true;
    hero.Equip(weapon);
    hero.Equip(armor);
    ui::quiet = quiet;
}
} // namespace

Warrior::Warrior(std::string name) : Hero{ std::move(name), 155, 60, 4 }
{
    Start(*this, std::make_shared<Weapon>("Старый меч", 20, 1, 18, WeaponSpeed::eMedium, 8, HeroClass::eWarrior),
          std::make_shared<Armor>("Ржавая кольчуга", 20, 1, 3, -2));
}

Mage::Mage(std::string name) : Hero{ std::move(name), 105, 140, 5 }
{
    Start(*this, std::make_shared<MagicStaff>("Посох ученика", 20, 1, 11, 10, 0),
          std::make_shared<Armor>("Мантия ученика", 15, 1, 2, 2));
}

Thief::Thief(std::string name) : Hero{ std::move(name), 115, 70, 10 }
{
    Start(*this, std::make_shared<Weapon>("Кривые кинжалы", 20, 1, 11, WeaponSpeed::eFast, 15, HeroClass::eThief),
          std::make_shared<Armor>("Кожаная куртка", 20, 1, 3, 3));
}
} // namespace game
