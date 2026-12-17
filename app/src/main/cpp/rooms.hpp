#pragma once
#include "hero.hpp"
#include "monster.hpp"

namespace game
{

// Всё, что нужно событию комнаты
struct Context
{
    Hero&       hero;
    Controller& controller;
    int         floor{ 1 };
    int         damagePercent{ 100 };   // сложность

    std::string Ask(const std::string& kind, std::vector<Option> options, const Monster* monster = nullptr)
    {
        return controller.Choose(Menu{ kind, std::move(options), &hero, monster });
    }
};

class RoomEvent
{
public:
    virtual ~RoomEvent() = default;
    virtual void Resolve(Context& context) = 0;
};

class Chest final : public RoomEvent     { public: void Resolve(Context& context) override; };
class Trap final : public RoomEvent      { public: void Resolve(Context& context) override; };
class RestPlace final : public RoomEvent { public: void Resolve(Context& context) override; };
class Altar final : public RoomEvent     { public: void Resolve(Context& context) override; };

class Merchant final : public RoomEvent
{
public:
    void Resolve(Context& context) override;
private:
    void Buy(Context& context, std::size_t slot);
    void Sell(Context& context);
    [[nodiscard]] Gold Price(const Context& context, const Item& item) const;
    std::vector<ItemPtr> m_stock;
};
} // namespace game
