#pragma once
#include "ui.hpp"

#include <algorithm>
#include <array>
#include <string>

namespace game
{

enum class SpellElement { eFire, eWater, eEarth, eAir, eNone };

struct Spell
{
    const char* name;
    int         damage;
    int         manaCost;
    int         effectChance;
    const char* hint;
};

inline constexpr std::array<Spell, 4> SPELLS{ {
    { "Огонь",  32, 28, 75, "горение, не даёт лечиться" },
    { "Вода",   20, 16, 80, "мокрый враг бьёт слабее" },
    { "Земля",  24, 24, 55, "оглушает, сбивает замах" },
    { "Воздух", 17, 12, 80, "сажает летающих; по мокрому: лёд" },
} };

// Эффекты одной стихии не складываются: повтор только обновляет время
struct StatusEffect
{
    int turnsLeft{ 0 };
    int damagePerTurn{ 0 };
};

// Общая часть героя и монстра
class Combatant
{
public:
    Combatant(std::string name, int level, int health)
        : m_name{ std::move(name) }, m_level{ level }, m_health{ health }, m_maxHealth{ health } {}
    virtual ~Combatant() = default;

    [[nodiscard]] const std::string& GetName() const { return m_name; }
    [[nodiscard]] int GetLevel() const { return m_level; }
    [[nodiscard]] int GetHealth() const { return m_health; }
    [[nodiscard]] int GetMaxHealth() const { return m_maxHealth; }
    [[nodiscard]] int HealthPercent() const { return m_health * 100 / m_maxHealth; }
    [[nodiscard]] bool IsAlive() const { return m_health > 0; }

    void TakeDamage(int damage) { m_health = std::max(0, m_health - std::max(0, damage)); }
    void Heal(int amount) { m_health = std::min(m_maxHealth, m_health + std::max(0, amount)); }

    void ApplyEffect(SpellElement element, int turns, int damage) { m_effects[Index(element)] = { turns, damage }; }
    void RemoveEffect(SpellElement element) { m_effects[Index(element)] = {}; }
    void ClearEffects() { m_effects = {}; }
    [[nodiscard]] bool Has(SpellElement element) const { return m_effects[Index(element)].turnsLeft > 0; }

    // Один ход: возвращает нанесённый эффектами урон
    int TickEffects()
    {
        int total = 0;
        for (auto& effect : m_effects)
        {
            if (effect.turnsLeft > 0)
            {
                total += effect.damagePerTurn;
                --effect.turnsLeft;
            }
        }
        TakeDamage(total);
        return total;
    }

protected:
    std::string m_name;
    int         m_level;
    int         m_health;
    int         m_maxHealth;

private:
    static std::size_t Index(SpellElement element) { return static_cast<std::size_t>(element); }
    std::array<StatusEffect, 4> m_effects{};
};
} // namespace game
