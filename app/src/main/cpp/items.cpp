#include "items.hpp"
#include "rng.hpp"

namespace game
{
namespace
{
std::string ClassName(HeroClass c)
{
    switch (c)
    {
        case HeroClass::eWarrior: return "воина";
        case HeroClass::eMage:    return "мага";
        case HeroClass::eThief:   return "вора";
        default:                  return "любого";
    }
}

struct PotionInfo { const char* name; int price; const char* text; };

PotionInfo Info(PotionKind kind)
{
    switch (kind)
    {
        case PotionKind::eHealth:   return { "Зелье исцеления", 30, "+45% здоровья" };
        case PotionKind::eMana:     return { "Зелье маны", 25, "+50% маны" };
        case PotionKind::eAntidote: return { "Противоядие", 15, "снимает яд и кровотечение" };
        case PotionKind::eBomb:     return { "Огненная склянка", 35, "взрыв и горение, не промахивается" };
        default:                    return { "Дымовая шашка", 30, "верный побег (не от боссов)" };
    }
}
} // namespace

std::string Weapon::Describe() const
{
    const char* speed = m_speed == WeaponSpeed::eFast ? "быстрое: 2 удара"
                      : m_speed == WeaponSpeed::eSlow ? "тяжёлое: пробивает броню, может оглушить, хуже попадает"
                                                      : "среднее: может ударить дважды";
    return "урон " + std::to_string(m_damage) + ", крит " + std::to_string(m_crit) + "%, " + speed + ", для " + ClassName(m_forClass);
}

std::string MagicStaff::Describe() const
{
    return "урон " + std::to_string(GetDamage()) + ", мана -" + std::to_string(m_discount) + "%, шанс эффекта +"
         + std::to_string(m_effectBonus) + "%, для мага";
}

std::string Armor::Describe() const
{
    return "защита " + std::to_string(m_defense) + ", уклонение " + (m_dodge >= 0 ? "+" : "") + std::to_string(m_dodge) + "%";
}

Potion::Potion(PotionKind kind) : Item{ Info(kind).name, Info(kind).price, 1 }, m_kind{ kind } {}

std::string Potion::Describe() const { return Info(m_kind).text; }

bool Inventory::Add(ItemPtr item)
{
    if (!item || IsFull())
    {
        return false;
    }
    m_items.push_back(std::move(item));
    return true;
}

ItemPtr Inventory::Remove(std::size_t slot)
{
    ItemPtr item = m_items.at(slot);
    m_items.erase(m_items.begin() + static_cast<std::ptrdiff_t>(slot));
    return item;
}

int Inventory::Count(PotionKind kind) const
{
    int count = 0;
    for (const auto& item : m_items)
    {
        const auto* potion = dynamic_cast<const Potion*>(item.get());
        count += potion && potion->GetKind() == kind;
    }
    return count;
}

bool Inventory::Consume(PotionKind kind)
{
    for (std::size_t i = 0; i < m_items.size(); ++i)
    {
        const auto* potion = dynamic_cast<const Potion*>(m_items[i].get());
        if (potion && potion->GetKind() == kind)
        {
            Remove(i);
            return true;
        }
    }
    return false;
}

ItemPtr MakePotion(PotionKind kind) { return std::make_shared<Potion>(kind); }

ItemPtr RandomWeapon(int tier, HeroClass heroClass)
{
    using W = Weapon;
    using S = WeaponSpeed;
    using C = HeroClass;
    if (rng::Chance(25))
    {
        heroClass = static_cast<C>(rng::Range(0, 2));
    }
    const int t = tier - 1;
    if (heroClass == C::eMage)
    {
        const char* names[] = { "Посох тлеющих углей", "Посох бурь", "Посох Бездны" };
        return std::make_shared<MagicStaff>(names[t], 80 + 90 * t, tier, 14 + 7 * t, 15 + 5 * t, 10 + 8 * t);
    }
    if (heroClass == C::eThief)
    {
        const char* names[] = { "Парные клинки", "Стилеты тени", "Клыки виверны" };
        return std::make_shared<W>(names[t], 80 + 90 * t, tier, 13 + 6 * t, S::eFast, 18 + 4 * t, C::eThief);
    }
    if (rng::Chance(50))
    {
        const char* names[] = { "Боевой молот", "Секира палача", "Молот Гнева" };
        return std::make_shared<W>(names[t], 85 + 90 * t, tier, 32 + 13 * t, S::eSlow, 8, C::eWarrior);
    }
    const char* names[] = { "Рыцарский клинок", "Клинок дозорного", "Меч Рассвета" };
    return std::make_shared<W>(names[t], 80 + 90 * t, tier, 23 + 10 * t, S::eMedium, 12 + 3 * t, C::eWarrior);
}

ItemPtr RandomArmor(int tier)
{
    const int t = tier - 1;
    if (rng::Chance(40))
    {
        const char* names[] = { "Плащ теней", "Шкура ночного зверя", "Доспех призрака" };
        return std::make_shared<Armor>(names[t], 70 + 70 * t, tier, 3 + 3 * t, 6 + 2 * t);
    }
    const char* names[] = { "Кольчуга", "Пластинчатый доспех", "Латы павшего короля" };
    return std::make_shared<Armor>(names[t], 75 + 80 * t, tier, 5 + 4 * t, -4);
}

ItemPtr RandomLoot(int tier, HeroClass heroClass)
{
    const int roll = rng::Range(1, 100);
    if (roll <= 20) return RandomWeapon(tier, heroClass);
    if (roll <= 35) return RandomArmor(tier);
    if (roll <= 60) return MakePotion(PotionKind::eHealth);
    if (roll <= 72) return MakePotion(PotionKind::eMana);
    if (roll <= 82) return MakePotion(PotionKind::eAntidote);
    if (roll <= 93) return MakePotion(PotionKind::eBomb);
    return MakePotion(PotionKind::eSmoke);
}
} // namespace game
