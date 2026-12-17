#include "game.hpp"

namespace game
{
std::string Room::Hint() const
{
    switch (kind)
    {
        case RoomKind::eMonster:  return std::string{ "За ней слышно: " } + monster->hint;
        case RoomKind::eChest:    return "Тянет сыростью старого дерева и блеском металла";
        case RoomKind::eTrap:     return "Подозрительно чистый пол и запах ржавчины";
        case RoomKind::eMerchant: return "Свет фонаря и звон весов: торговец";
        case RoomKind::eRest:     return "Треск догорающего костра";
        case RoomKind::eAltar:    return "Шёпот, зовущий вас по имени";
        default:                  return std::string{ "ОГРОМНЫЕ ВРАТА. За ними " } + monster->hint;
    }
}

std::vector<Room> Dungeon::Doors(int floor, int room) const
{
    if (room == ROOMS_PER_FLOOR) return { { RoomKind::eBoss, &BossKind(floor) } };
    if (m_sinceMerchant >= 3) return { { RoomKind::eMerchant } };          // торговец обязателен
    if (room == ROOMS_PER_FLOOR - 1) return { { RoomKind::eRest }, { RoomKind::eMerchant } };
    const auto monster = [&] { return Room{ RoomKind::eMonster, &RandomKind(floor) }; };
    if (room % 2 == 1) return { monster(), monster() };                     // бой неизбежен, но можно выбрать
    const auto any = [&] {
        const int roll = rng::Range(1, 100);
        if (roll <= 28) return Room{ RoomKind::eChest };
        if (roll <= 45) return Room{ RoomKind::eTrap };
        if (roll <= 60) return Room{ RoomKind::eAltar };
        if (roll <= 70) return Room{ RoomKind::eRest };
        if (roll <= 82) return Room{ RoomKind::eMerchant };
        return monster();
    };
    Room first = any();
    Room second = any();
    while (second.kind == first.kind) second = any();
    return { first, second };
}

void Game::Camp(Context& c)
{
    Hero& h = *m_hero;
    while (true)
    {
        std::vector<Option> options;
        const auto& items = h.Bag().Items();
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            options.push_back({ items[i]->GetName() + " — " + items[i]->Describe()
                                    + (h.IsEquipped(items[i].get()) ? " [надето]" : ""), std::to_string(i) });
        }
        options.push_back({ "Назад", "back" });
        ui::Title("СУМКА (выберите, чтобы надеть или выпить)", ui::CYAN);
        const std::string pick = c.Ask("bag", std::move(options));
        if (pick == "back") return;
        const std::size_t slot = static_cast<std::size_t>(std::stoi(pick));
        const ItemPtr item = h.Bag().Items().at(slot);
        if (const auto potion = std::dynamic_pointer_cast<Potion>(item))
        {
            if (potion->GetKind() == PotionKind::eHealth)    h.Heal(h.GetMaxHealth() * 45 / 100);
            else if (potion->GetKind() == PotionKind::eMana) h.RestoreMana(h.MaxMana() / 2);
            else { ui::Say("Это пригодится только в бою.", ui::DIM); continue; }
            h.Bag().Remove(slot);
            ui::Say("Выпито.", ui::GREEN);
        }
        else
        {
            h.Equip(item);
        }
    }
}

GameState Game::Run()
{
    Context c{ *m_hero, m_controller, 1, m_damagePercent };
    Hero& h = *m_hero;
    static const char* floorName[] = { "КАТАКОМБЫ", "ГНИЛЫЕ КОПИ", "ЧЕРТОГИ БЕЗДНЫ" };
    static const char* floorText[] = {
        "Дверь наверху захлопывается. Факел дрожит. Пахнет мокрой землёй и чем-то сладковатым.",
        "Ступени уходят вниз. Крепи стонут, будто копи жуют сами себя. На стене ногтями: «НЕ СПИ».",
        "Здесь нет эха. Стены тёплые и едва заметно пульсируют, как будто вы внутри чего-то живого." };
    const std::vector<std::string> whispers{
        "Где-то позади капает вода. Или не вода.", "Ваш факел на миг гаснет. Кто-то дышит рядом.",
        "На стене отпечаток ладони. Свежий.", "Вдалеке кричит человек. Крик обрывается на полуслове.",
        "Записка под камнем: «Голем боится воды. Я узнал это слишком поздно».",
        "Записка: «Если враг замахнулся — не геройствуй. Закройся или выбей землю из-под ног».",
        "Записка: «Мокрого бей воздухом. Замёрзнет, как зимний пруд».",
        "Вам кажется, что коридор за спиной стал короче.", "Чей-то голос шепчет ваше имя: «%NAME%...»" };

    for (int floor = 1; floor <= Dungeon::FLOORS; ++floor)
    {
        c.floor = floor;
        ui::Clear();
        ui::Title(std::string{ "ЭТАЖ " } + std::to_string(floor) + ": " + floorName[floor - 1], ui::RED);
        ui::Story(floorText[floor - 1], ui::PURPLE);
        for (int number = 1; number <= Dungeon::ROOMS_PER_FLOOR; ++number)
        {
            std::vector<Room> doors = m_dungeon.Doors(floor, number);
            // С 8 уровня к финальному боссу можно пойти раньше, на 10-м — только к нему
            if (floor == Dungeon::FLOORS && h.GetLevel() >= MAX_LEVEL) doors = { { RoomKind::eBoss, &BossKind(floor) } };
            else if (floor == Dungeon::FLOORS && h.GetLevel() >= 8 && number < Dungeon::ROOMS_PER_FLOOR)
                doors.push_back({ RoomKind::eBoss, &BossKind(floor) });

            std::string pick;
            while (true)
            {
                ui::Title("Этаж " + std::to_string(floor) + " · зал " + std::to_string(number) + "/8", ui::YELLOW);
                if (rng::Chance(45))
                {
                    std::string whisper = rng::Pick(whispers);
                    if (const auto at = whisper.find("%NAME%"); at != std::string::npos) whisper.replace(at, 6, h.GetName());
                    ui::Story(whisper, ui::DIM);
                }
                ui::Say(h.GetName() + " · " + h.ClassName() + " · ур. " + std::to_string(h.GetLevel()) + " · опыт "
                        + std::to_string(h.Experience()) + " · удача " + std::to_string(h.Luck()) + " · "
                        + std::to_string(h.GetGold().GetAmount()) + " зол.");
                ui::Say("HP " + ui::Bar(h.GetHealth(), h.GetMaxHealth(), ui::GREEN) + "\nMP " + ui::Bar(h.Mana(), h.MaxMana(), ui::BLUE));
                if (h.GetHealth() * 100 / h.GetMaxHealth() < 30) ui::Say("Кровь заливает глаза. Ещё один такой бой — и всё.", ui::RED);
                std::vector<Option> options;
                for (std::size_t i = 0; i < doors.size(); ++i)
                {
                    options.push_back({ "Дверь. " + doors[i].Hint(), "door:" + std::to_string(i) + (doors[i].kind == RoomKind::eMonster ? ":monster"
                                        : doors[i].kind == RoomKind::eMerchant ? ":merchant" : doors[i].kind == RoomKind::eRest ? ":rest" : ":other") });
                }
                options.push_back({ "Открыть сумку (сменить оружие/броню, выпить зелье)", "bag" });
                options.push_back({ "Выйти из игры", "quit" });
                pick = c.Ask("door", std::move(options));
                if (pick == "bag") { Camp(c); continue; }
                break;
            }
            if (pick == "quit") return GameState::eQuit;
            const Room room = doors.at(static_cast<std::size_t>(std::stoi(pick.substr(5))));
            m_dungeon.Visit(room);
            ++m_depth;
            ui::Clear();

            std::unique_ptr<RoomEvent> event;
            switch (room.kind)
            {
                case RoomKind::eChest:    event = std::make_unique<Chest>(); break;
                case RoomKind::eTrap:     event = std::make_unique<Trap>(); break;
                case RoomKind::eMerchant: event = std::make_unique<Merchant>(); break;
                case RoomKind::eRest:     event = std::make_unique<RestPlace>(); break;
                case RoomKind::eAltar:    event = std::make_unique<Altar>(); break;
                default:
                    event = std::make_unique<Battle>(MakeMonster(*room.monster, floor, h.GetLevel(), room.kind == RoomKind::eBoss));
                    break;
            }
            event->Resolve(c);
            if (!h.IsAlive()) return GameState::eLost;
            ui::Pause();
            ui::Clear();
            if (room.kind == RoomKind::eBoss)
            {
                if (floor == Dungeon::FLOORS) return GameState::eWon;
                break;
            }
        }
    }
    return GameState::eWon;
}
} // namespace game
