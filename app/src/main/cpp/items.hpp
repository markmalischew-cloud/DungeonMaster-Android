#pragma once
#include "gold.hpp"

#include <memory>
#include <string>
#include <vector>

namespace game
{

enum class HeroClass { eWarrior, eMage, eThief, eAny };
enum class WeaponSpeed { eFast, eMedium, eSlow };
enum class PotionKind { eHealth, eMana, eAntidote, eBomb, eSmoke };

class Item
{
public:
    Item(std::string name, int price, int tier) : m_name{ std::move(name) }, m_price{ price }, m_tier{ tier } {}
    virtual ~Item() = default;
    [[nodiscard]] const std::string& GetName() const { return m_name; }
    [[nodiscard]] Gold GetPrice() const { return m_price; }
    [[nodiscard]] int GetTier() const { return m_tier; }
    [[nodiscard]] virtual std::string Describe() const = 0;

private:
    std::string m_name;
    Gold        m_price;
    int         m_tier;
};

class Weapon : public Item
{
public:
    Weapon(std::string name, int price, int tier, int damage, WeaponSpeed speed, int crit, HeroClass forClass)
        : Item{ std::move(name), price, tier }, m_damage{ damage }, m_speed{ speed }, m_crit{ crit }, m_forClass{ forClass } {}

    [[nodiscard]] int GetDamage() const { return m_damage; }
    [[nodiscard]] WeaponSpeed GetSpeed() const { return m_speed; }
    [[nodiscard]] int GetCrit() const { return m_crit; }
    [[nodiscard]] HeroClass GetClass() const { return m_forClass; }
    [[nodiscard]] virtual int ManaDiscount() const { return 0; }
    [[nodiscard]] virtual int EffectBonus() const { return 0; }
    void Sharpen(int bonus) { m_damage += bonus; }
    [[nodiscard]] std::string Describe() const override;

private:
    int         m_damage;
    WeaponSpeed m_speed;
    int         m_crit;
    HeroClass   m_forClass;
};

class MagicStaff final : public Weapon
{
public:
    MagicStaff(std::string name, int price, int tier, int damage, int discount, int effectBonus)
        : Weapon{ std::move(name), price, tier, damage, WeaponSpeed::eMedium, 5, HeroClass::eMage }
        , m_discount{ discount }, m_effectBonus{ effectBonus } {}
    [[nodiscard]] int ManaDiscount() const override { return m_discount; }
    [[nodiscard]] int EffectBonus() const override { return m_effectBonus; }
    [[nodiscard]] std::string Describe() const override;

private:
    int m_discount;
    int m_effectBonus;
};

class Armor final : public Item
{
public:
    Armor(std::string name, int price, int tier, int defense, int dodge)
        : Item{ std::move(name), price, tier }, m_defense{ defense }, m_dodge{ dodge } {}
    [[nodiscard]] int GetDefense() const { return m_defense; }
    [[nodiscard]] int GetDodge() const { return m_dodge; }
    [[nodiscard]] std::string Describe() const override;

private:
    int m_defense;
    int m_dodge;
};

class Potion final : public Item
{
public:
    explicit Potion(PotionKind kind);
    [[nodiscard]] PotionKind GetKind() const { return m_kind; }
    [[nodiscard]] std::string Describe() const override;

private:
    PotionKind m_kind;
};

using ItemPtr = std::shared_ptr<Item>;

class Inventory
{
public:
    static constexpr std::size_t CAPACITY = 20;
    bool Add(ItemPtr item);                 // false, если нет места
    ItemPtr Remove(std::size_t slot);
    [[nodiscard]] const std::vector<ItemPtr>& Items() const { return m_items; }
    [[nodiscard]] int Count(PotionKind kind) const;
    bool Consume(PotionKind kind);
    [[nodiscard]] bool IsFull() const { return m_items.size() >= CAPACITY; }

private:
    std::vector<ItemPtr> m_items;
};

// Случайная вещь уровня tier (1..3); hero нужен, чтобы чаще выпадало полезное
ItemPtr RandomWeapon(int tier, HeroClass heroClass);
ItemPtr RandomArmor(int tier);
ItemPtr RandomLoot(int tier, HeroClass heroClass);
ItemPtr MakePotion(PotionKind kind);
} // namespace game
