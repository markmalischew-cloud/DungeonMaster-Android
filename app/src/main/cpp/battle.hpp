#pragma once
#include "rooms.hpp"

namespace game
{

enum class Outcome { eWon, eEscaped, eDead };

class Battle final : public RoomEvent
{
public:
    explicit Battle(std::unique_ptr<Monster> monster) : m_monster{ std::move(monster) } {}
    void Resolve(Context& context) override;
    [[nodiscard]] Outcome Result() const { return m_outcome; }

private:
    void ShowState(Context& c) const;
    bool PlayerTurn(Context& c);        // false: бой окончен
    bool CastMenu(Context& c);
    bool PotionMenu(Context& c);
    void Attack(Context& c);
    void Cast(Context& c, SpellElement element);
    void Ability(Context& c);
    void MonsterTurn(Context& c);
    void MonsterHit(Context& c, int percent, bool heavy);
    void Hurt(Context& c, int damage);  // урон монстру
    bool Stun();
    void CheckPhase();
    void Reward(Context& c, int xpPercent, bool loot);

    std::unique_ptr<Monster> m_monster;
    Outcome m_outcome{ Outcome::eWon };
    bool m_over{ false };
    bool m_defending{ false };
    bool m_vanished{ false };
    bool m_talked{ false };
    int  m_poisonTurns{ 0 };
    int  m_stunGuard{ 0 };   // защита от бесконечного оглушения
    int  m_phase{ 0 };
};

void LevelUpChoices(Context& context, int levels);
} // namespace game
