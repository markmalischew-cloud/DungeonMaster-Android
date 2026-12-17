#pragma once
#include "combatant.hpp"
#include "rng.hpp"

#include <memory>
#include <string>
#include <vector>

namespace game
{

enum class MonsterAction { eAttack, eFlee, eBegForMercy };

class MonsterTactic
{
public:
    virtual ~MonsterTactic() = default;
    [[nodiscard]] virtual MonsterAction Decide(int healthPercent) const = 0;
};
class AggressiveTactic final : public MonsterTactic
{
public:
    MonsterAction Decide(int) const override { return MonsterAction::eAttack; }
};
class CowardlyTactic final : public MonsterTactic
{
public:
    MonsterAction Decide(int hp) const override { return hp < 22 ? MonsterAction::eFlee : MonsterAction::eAttack; }
};
class BeggingTactic final : public MonsterTactic
{
public:
    MonsterAction Decide(int hp) const override { return hp < 22 ? MonsterAction::eBegForMercy : MonsterAction::eAttack; }
};

// Особенности монстров: именно они заставляют менять тактику
enum Trait : unsigned
{
    ARMORED  = 1u << 0,     // броня против оружия
    ETHEREAL = 1u << 1,     // оружие почти не вредит
    FLYING   = 1u << 2,     // высокое уклонение, пока не сбит воздухом
    REGEN    = 1u << 3,     // лечится, пока не горит
    THORNS   = 1u << 4,     // возвращает часть урона оружия
    ANTIMAGIC= 1u << 5,     // гасит заклинания
    VAMPIRE  = 1u << 6,     // лечится ударом
    VENOM    = 1u << 7,     // отравляет
    MANAEATER= 1u << 8,     // выпивает ману
    VOLATILE = 1u << 9,     // взрывается при смерти, если не горит
};

// Что монстр собирается сделать: игрок видит это заранее
enum class Intent { eStrike, eHeavy, eGuard, eDrainHowl };

struct MonsterKind
{
    const char* name;
    int         floor;          // 1..3
    int         health;         // в процентах от нормы этажа
    int         damage;         // в процентах от нормы этажа
    int         dodge;
    unsigned    traits;
    SpellElement weakness;
    SpellElement resist;
    int         tactic;         // 0 атакует, 1 бежит, 2 молит
    bool        talks;
    const char* hint;           // что слышно за дверью
    const char* intro;
    const char* taunt;
    const char* death;
};

class Monster final : public Combatant
{
public:
    Monster(const MonsterKind& kind, int level, int health, int damage, bool boss);

    [[nodiscard]] const MonsterKind& Kind() const { return m_kind; }
    [[nodiscard]] bool Is(Trait trait) const { return (m_traits & trait) != 0; }
    [[nodiscard]] bool IsBoss() const { return m_boss; }
    [[nodiscard]] int Damage() const { return m_damage; }
    [[nodiscard]] Intent Next() const { return m_intent; }
    [[nodiscard]] MonsterAction ChooseAction() const { return m_tactic->Decide(HealthPercent()); }
    [[nodiscard]] std::string TraitText() const;

    void PlanNext();
    void SetIntent(Intent intent) { m_intent = intent; }
    void SetTraits(unsigned traits) { m_traits = traits; }
    void Enrage(int percent) { m_damage = m_damage * (100 + percent) / 100; }

    int stunned{ 0 };   // сколько ходов пропустит

private:
    const MonsterKind& m_kind;
    unsigned m_traits;
    int      m_damage;
    bool     m_boss;
    Intent   m_intent{ Intent::eStrike };
    int      m_sinceHeavy{ 0 };
    std::unique_ptr<MonsterTactic> m_tactic;
};

const MonsterKind& RandomKind(int floor);
const MonsterKind& MimicKind();
const MonsterKind& BossKind(int floor);
std::unique_ptr<Monster> MakeMonster(const MonsterKind& kind, int floor, int heroLevel, bool boss = false);
} // namespace game
