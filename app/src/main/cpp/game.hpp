#pragma once
#include "battle.hpp"

namespace game
{

enum class GameState { eRunning, eWon, eLost, eQuit };
enum class RoomKind { eMonster, eChest, eTrap, eMerchant, eRest, eAltar, eBoss };

struct Room
{
    RoomKind           kind{ RoomKind::eMonster };
    const MonsterKind* monster{ nullptr };
    [[nodiscard]] std::string Hint() const;
};

// Подземелье выдаёт двери: что может оказаться за следующей
class Dungeon
{
public:
    static constexpr int FLOORS = 3;
    static constexpr int ROOMS_PER_FLOOR = 8;
    [[nodiscard]] std::vector<Room> Doors(int floor, int room) const;
    void Visit(const Room& room) { m_sinceMerchant = room.kind == RoomKind::eMerchant ? 0 : m_sinceMerchant + 1; }

private:
    int m_sinceMerchant{ 0 };
};

class Game
{
public:
    Game(std::unique_ptr<Hero> hero, Controller& controller, int damagePercent)
        : m_hero{ std::move(hero) }, m_controller{ controller }, m_damagePercent{ damagePercent } {}
    GameState Run();
    [[nodiscard]] const Hero& GetHero() const { return *m_hero; }
    [[nodiscard]] int Depth() const { return m_depth; }

private:
    void Camp(Context& c);      // подготовка перед дверью
    std::unique_ptr<Hero> m_hero;
    Controller&           m_controller;
    Dungeon               m_dungeon;
    int                   m_damagePercent;
    int                   m_depth{ 0 };
    GameState             m_state{ GameState::eRunning };
};
} // namespace game
