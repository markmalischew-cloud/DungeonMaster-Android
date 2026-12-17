#pragma once
#include "combatant.hpp"
#include "items.hpp"

#include <memory>

namespace game
{

inline constexpr int MAX_LEVEL = 10;
inline constexpr int MAX_CHARGE = 3;
inline constexpr std::array<int, MAX_LEVEL> XP_FOR_LEVEL{ 0, 100, 250, 450, 700, 1000, 1400, 1900, 2500, 3200 };

class Hero : public Combatant
{
public:
    Hero(std::string name, int health, int mana, int luck);

    [[nodiscard]] virtual HeroClass GetClass() const = 0;
    [[nodiscard]] virtual const char* ClassName() const = 0;
    [[nodiscard]] virtual const char* AbilityName() const = 0;
    [[nodiscard]] virtual const char* AbilityText() const = 0;
    [[nodiscard]] virtual int WeaponBonus(const Weapon&) const { return 0; }  // %
    [[nodiscard]] virtual int SpellBonus() const { return 0; }                // %
    [[nodiscard]] virtual int BaseDodge() const { return 5; }
    [[nodiscard]] virtual int HealthPerLevel() const = 0;
    [[nodiscard]] virtual int ManaPerLevel() const = 0;

    [[nodiscard]] int Mana() const { return m_mana; }
    [[nodiscard]] int MaxMana() const { return m_maxMana; }
    [[nodiscard]] int Luck() const { return m_luck; }
    [[nodiscard]] int Charge() const { return m_charge; }
    [[nodiscard]] int Experience() const { return m_experience; }
    [[nodiscard]] Gold GetGold() const { return m_gold; }
    [[nodiscard]] int Defense() const { return m_armor ? m_armor->GetDefense() : 0; }
    [[nodiscard]] int Dodge() const { return BaseDodge() + m_luck / 2 + (m_armor ? m_armor->GetDodge() : 0); }
    [[nodiscard]] int SpellCost(SpellElement element) const;
    [[nodiscard]] const Weapon& GetWeapon() const { return *m_weapon; }
    [[nodiscard]] const Armor* GetArmor() const { return m_armor.get(); }
    [[nodiscard]] Inventory& Bag() { return m_bag; }
    [[nodiscard]] const Inventory& Bag() const { return m_bag; }

    void SpendMana(int amount) { m_mana = std::max(0, m_mana - amount); }
    void RestoreMana(int amount) { m_mana = std::min(m_maxMana, m_mana + amount); }
    void AddCharge(int amount) { m_charge = std::clamp(m_charge + amount, 0, MAX_CHARGE); }
    void SpendCharge() { m_charge = 0; }
    void Earn(Gold gold) { m_gold += gold; }
    bool Spend(Gold gold);
    void AddLuck(int amount) { m_luck += amount; }
    void AddMaxHealth(int amount) { m_maxHealth += amount; m_health += amount; }
    void AddMaxMana(int amount) { m_maxMana += amount; m_mana += amount; }
    int  GainExperience(int experience);    // сколько уровней получено
    void Equip(const ItemPtr& item);        // предмет остаётся в инвентаре
    void SharpenWeapon(int bonus) { m_weapon->Sharpen(bonus); }
    [[nodiscard]] bool IsEquipped(const Item* item) const { return item == m_weapon.get() || item == m_armor.get(); }
    void Give(const ItemPtr& item);         // положить в сумку с сообщением

private:
    int       m_mana;
    int       m_maxMana;
    int       m_luck;
    int       m_charge{ 1 };
    int       m_experience{ 0 };
    Gold      m_gold{ 60 };
    Inventory m_bag;
    std::shared_ptr<Weapon> m_weapon;
    std::shared_ptr<Armor>  m_armor;
};

class Warrior final : public Hero
{
public:
    explicit Warrior(std::string name);
    HeroClass GetClass() const override { return HeroClass::eWarrior; }
    const char* ClassName() const override { return "Воин"; }
    const char* AbilityName() const override { return "Сокрушение"; }
    const char* AbilityText() const override { return "верный удар x2.2 сквозь броню, оглушает"; }
    int WeaponBonus(const Weapon& w) const override { return w.GetClass() == HeroClass::eWarrior ? 15 : 0; }
    int HealthPerLevel() const override { return 14; }
    int ManaPerLevel() const override { return 5; }
};

class Mage final : public Hero
{
public:
    explicit Mage(std::string name);
    HeroClass GetClass() const override { return HeroClass::eMage; }
    const char* ClassName() const override { return "Маг"; }
    const char* AbilityName() const override { return "Резонанс"; }
    const char* AbilityText() const override { return "чистая сила сквозь любую защиту, +35% маны"; }
    int SpellBonus() const override { return 25; }
    int HealthPerLevel() const override { return 11; }
    int ManaPerLevel() const override { return 14; }
};

class Thief final : public Hero
{
public:
    explicit Thief(std::string name);
    HeroClass GetClass() const override { return HeroClass::eThief; }
    const char* ClassName() const override { return "Вор"; }
    const char* AbilityName() const override { return "Удар из тени"; }
    const char* AbilityText() const override { return "верный крит, крадёт золото, следующую атаку не получит"; }
    int BaseDodge() const override { return 14; }
    int HealthPerLevel() const override { return 12; }
    int ManaPerLevel() const override { return 7; }
};
} // namespace game
