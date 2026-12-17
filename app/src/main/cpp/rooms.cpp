#include "battle.hpp"

namespace game
{
void Chest::Resolve(Context& c)
{
    Hero& h = c.hero;
    const bool mimic = rng::Chance(25);
    ui::Story("Посреди зала стоит сундук. Вокруг — чьи-то кости и свежие царапины на полу.", ui::PURPLE);
    std::string pick = c.Ask("chest", { { "Открыть", "open" }, { "Сначала осмотреть (проверка удачи)", "check" },
                                        { "Не трогать и уйти", "leave" } });
    if (pick == "check")
    {
        if (mimic && rng::Chance(40 + h.Luck() * 4))
        {
            ui::Say("Сундук ДЫШИТ. Это мимик!", ui::RED);
            pick = c.Ask("mimic", { { "Напасть первым", "open" }, { "Тихо уйти", "leave" } });
            if (pick == "leave") return;
        }
        else
        {
            ui::Say("Ничего подозрительного... кажется.", ui::DIM);
            pick = c.Ask("chest2", { { "Открыть", "open" }, { "Уйти", "leave" } });
        }
    }
    if (pick == "leave") return;
    if (mimic)
    {
        Battle battle{ MakeMonster(MimicKind(), c.floor, h.GetLevel()) };
        battle.Resolve(c);
        if (battle.Result() == Outcome::eWon && h.IsAlive()) h.Give(RandomLoot(c.floor, h.GetClass()));
        return;
    }
    ui::Say("Внутри:", ui::GREEN);
    const int gold = rng::Range(25, 45) * c.floor;
    h.Earn(Gold{ gold });
    ui::Say("  + " + std::to_string(gold) + " зол.", ui::GREEN);
    h.Give(RandomLoot(c.floor, h.GetClass()));
    if (rng::Chance(30 + h.Luck() * 2)) h.Give(RandomLoot(c.floor, h.GetClass()));
}

void Trap::Resolve(Context& c)
{
    Hero& h = c.hero;
    const int kind = rng::Range(0, 2);
    static const char* intro[] = { "Плита под ногой щёлкает. Из стен выдвигаются ржавые копья!",
                                   "На полу вспыхивают руны, и воздух начинает высасывать силы!",
                                   "Коридор наполняется зелёным газом. Где-то смеются." };
    ui::Story(intro[kind], ui::RED);
    const int cost = 15 + 5 * c.floor;
    const bool thief = h.GetClass() == HeroClass::eThief;
    const std::string pick = c.Ask("trap",
        { { "Рвануть вперёд (удача; при провале полный урон)", "dash" },
          { thief ? "Обезвредить (воровская сноровка)" : "Пробираться осторожно (урон меньше, но почти наверняка)", "careful" },
          { "Прикрыться магией (" + std::to_string(cost) + " маны, без риска)", "shield", h.Mana() >= cost } });
    int percent = 0;
    if (pick == "shield")       h.SpendMana(cost);
    else if (pick == "dash")    percent = rng::Chance(40 + h.Luck() * 3) ? 0 : 28;
    else if (thief)             percent = rng::Chance(80 + h.Luck()) ? 0 : 14;
    else                        percent = rng::Chance(15 + h.Luck()) ? 0 : 12;
    if (percent == 0)
    {
        ui::Say("Вы невредимы.", ui::GREEN);
        return;
    }
    const int damage = std::min(h.GetHealth() - 1, h.GetMaxHealth() * percent / 100);
    h.TakeDamage(damage);
    ui::Say("Вы теряете " + std::to_string(damage) + " здоровья.", ui::RED);
    if (kind == 1) { h.SpendMana(h.MaxMana() / 5); ui::Say("Руны выпили часть маны.", ui::PURPLE); }
}

void RestPlace::Resolve(Context& c)
{
    Hero& h = c.hero;
    ui::Story("Тихая ниша с догорающим костром. Кто-то ушёл отсюда в спешке... или не ушёл.", ui::CYAN);
    const std::string pick = c.Ask("rest", { { "Поспать (+50% здоровья, +30% маны)", "sleep" },
                                             { "Медитировать (+80% маны, +15% здоровья)", "meditate" },
                                             { "Наточить оружие (+3 урона навсегда)", "sharpen" } });
    if (pick == "sharpen")
    {
        h.SharpenWeapon(3);
        ui::Say("Лезвие поёт на камне.", ui::GREEN);
        return;
    }
    h.Heal(h.GetMaxHealth() * (pick == "sleep" ? 50 : 15) / 100);
    h.RestoreMana(h.MaxMana() * (pick == "sleep" ? 30 : 80) / 100);
    ui::Say("Силы возвращаются.", ui::GREEN);
}

void Altar::Resolve(Context& c)
{
    Hero& h = c.hero;
    ui::Story("Чёрный алтарь. Желоба для крови ещё влажные. Голос внутри головы: «Поделись».", ui::PURPLE);
    const int price = h.GetMaxHealth() / 4;
    const std::string pick = c.Ask("altar",
        { { "Отдать кровь (-" + std::to_string(price) + " HP): дар алтаря", "blood", h.GetHealth() > price },
          { "Отдать золото (50): +2 удачи", "gold", h.GetGold() >= Gold{ 50 } },
          { "Уйти не оглядываясь", "leave" } });
    if (pick == "blood")
    {
        h.TakeDamage(price);
        h.Give(rng::Chance(50) ? RandomWeapon(std::min(3, c.floor + 1), h.GetClass())
                               : RandomArmor(std::min(3, c.floor + 1)));
    }
    else if (pick == "gold" && h.Spend(Gold{ 50 }))
    {
        h.AddLuck(2);
        ui::Say("Монеты тонут в камне. Вам странно везёт.", ui::GREEN);
    }
}

Gold Merchant::Price(const Context& c, const Item& item) const
{
    return Gold{ item.GetPrice().GetAmount() * (100 + 10 * (c.floor - 1)) / 100 };
}

void Merchant::Resolve(Context& c)
{
    Hero& h = c.hero;
    ui::Story("Фонарь в темноте. Горбатый торговец раскладывает товар прямо на гробовой крышке.", ui::CYAN);
    ui::Story("«Живой покупатель! Какая редкость. Берите, пока дышите.»", ui::YELLOW);
    m_stock = { MakePotion(PotionKind::eHealth), MakePotion(PotionKind::eHealth), MakePotion(PotionKind::eMana),
                MakePotion(PotionKind::eAntidote), MakePotion(PotionKind::eBomb), MakePotion(PotionKind::eSmoke),
                RandomWeapon(c.floor, h.GetClass()), RandomArmor(c.floor) };
    while (true)
    {
        ui::Say("\nУ вас " + std::to_string(h.GetGold().GetAmount()) + " зол. Сумка: "
                    + std::to_string(h.Bag().Items().size()) + "/20", ui::YELLOW);
        ui::Say("Оружие: " + h.GetWeapon().GetName() + " (" + h.GetWeapon().Describe() + ")", ui::DIM);
        if (h.GetArmor()) ui::Say("Броня: " + h.GetArmor()->GetName() + " (" + h.GetArmor()->Describe() + ")", ui::DIM);
        std::vector<Option> options;
        for (std::size_t i = 0; i < m_stock.size(); ++i)
        {
            const Item& item = *m_stock[i];
            std::string type = "potion";
            if (const auto* weapon = dynamic_cast<const Weapon*>(&item))
            {
                const bool fits = weapon->GetClass() == h.GetClass();
                type = fits && weapon->GetDamage() > h.GetWeapon().GetDamage() ? "weapon+" : "weapon";
            }
            else if (const auto* armor = dynamic_cast<const Armor*>(&item))
            {
                type = !h.GetArmor() || armor->GetDefense() > h.GetArmor()->GetDefense() ? "armor+" : "armor";
            }
            else
            {
                static const char* names[] = { "health", "mana", "antidote", "bomb", "smoke" };
                type = names[static_cast<int>(static_cast<const Potion&>(item).GetKind())];
            }
            options.push_back({ item.GetName() + " — " + std::to_string(Price(c, item).GetAmount()) + " зол. (" + item.Describe() + ")",
                                "buy:" + std::to_string(i) + ":" + type, h.GetGold() >= Price(c, item) && !h.Bag().IsFull() });
        }
        options.push_back({ "Продать свои вещи", "sell" });
        options.push_back({ "Уйти", "leave" });
        const std::string pick = c.Ask("shop", std::move(options));
        if (pick == "leave") break;
        if (pick == "sell") Sell(c);
        else Buy(c, static_cast<std::size_t>(std::stoi(pick.substr(4))));
    }
    ui::Story("«Возвращайтесь. Если сможете.»", ui::YELLOW);
}

void Merchant::Buy(Context& c, std::size_t slot)
{
    const ItemPtr item = m_stock.at(slot);
    const Gold price = Price(c, *item);
    // сначала предмет, потом золото: при полной сумке деньги не пропадут
    if (c.hero.GetGold() < price || !c.hero.Bag().Add(item)) return;
    c.hero.Spend(price);
    m_stock.erase(m_stock.begin() + static_cast<std::ptrdiff_t>(slot));
    ui::Say("Куплено: " + item->GetName(), ui::GREEN);
    if (!std::dynamic_pointer_cast<Potion>(item)
        && c.Ask("equipnow", { { "Экипировать сразу", "yes" }, { "Пока в сумку", "no" } }) == "yes")
    {
        c.hero.Equip(item);
    }
}

void Merchant::Sell(Context& c)
{
    while (true)
    {
        std::vector<Option> options;
        const auto& items = c.hero.Bag().Items();
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            const bool worn = c.hero.IsEquipped(items[i].get());
            options.push_back({ items[i]->GetName() + " — " + std::to_string(items[i]->GetPrice().GetAmount() / 2) + " зол."
                                    + (worn ? " (надето)" : ""), std::to_string(i), !worn });
        }
        options.push_back({ "Назад", "back" });
        const std::string pick = c.Ask("sell", std::move(options));
        if (pick == "back") return;
        const ItemPtr sold = c.hero.Bag().Remove(static_cast<std::size_t>(std::stoi(pick)));
        c.hero.Earn(Gold{ sold->GetPrice().GetAmount() / 2 });
        ui::Say("Продано: " + sold->GetName(), ui::YELLOW);
    }
}
} // namespace game
