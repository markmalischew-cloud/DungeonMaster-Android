#include "game.hpp"

#include <cstring>

using namespace game;

namespace
{
void Intro()
{
    ui::Clear();
    ui::Say(R"(
   ▓█████▄  █    ██  ███▄    █   ▄████ ▓█████  ▒█████   ███▄    █
   ▒██▀ ██▌ ██  ▓██▒ ██ ▀█   █  ██▒ ▀█▒▓█   ▀ ▒██▒  ██▒ ██ ▀█   █
   ░██   █▌▓██  ▒██░▓██  ▀█ ██▒▒██░▄▄▄░▒███   ▒██░  ██▒▓██  ▀█ ██▒
   ░▓█▄   ▌▓▓█  ░██░▓██▒  ▐▌██▒░▓█  ██▓▒▓█  ▄ ▒██   ██░▓██▒  ▐▌██▒
   ░▒████▓ ▒▒█████▓ ▒██░   ▓██░░▒▓███▀▒░▒████▒░ ████▓▒░▒██░   ▓██░

                     M  A  S  T  E  R
)", ui::RED);
    ui::Story("Третью зиму идёт война. Деревни пустеют, реки несут пепел.", ui::PURPLE);
    ui::Story("Старая жрица сказала: на дне подземелья лежит Сердце Рассвета — артефакт,");
    ui::Story("способный остановить войну. За ним уходили многие. Не вернулся никто.");
    ui::Story("Сегодня спускаетесь вы.\n", ui::YELLOW);
}
} // namespace

int DungeonMain(int argc, char** argv)
{
    ui::Init();
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--fast") == 0) ui::slow = false;
    }
    ConsoleController controller;
    while (true)
    {
        Intro();
        ui::Say("Как вас зовут, герой?");
        std::string name = ui::ReadLine();
        if (name.empty()) name = "Безымянный";

        ui::Say("\nКем вы были до войны?");
        const std::string cls = controller.Choose({ "class", {
            { "Воин — крепкий, +15% урона воинским оружием. Способность: Сокрушение", "warrior" },
            { "Маг — много маны, сильные заклинания. Способность: Резонанс", "mage" },
            { "Вор — удачлив, ловок, красноречив. Способность: Удар из тени", "thief" } } });
        std::unique_ptr<Hero> hero;
        if (cls == "warrior")   hero = std::make_unique<Warrior>(name);
        else if (cls == "mage") hero = std::make_unique<Mage>(name);
        else                    hero = std::make_unique<Thief>(name);

        ui::Say("\nСложность:");
        const std::string mode = controller.Choose({ "mode", { { "Искатель (враги бьют слабее)", "easy" },
                                                               { "Герой (как задумано)", "normal" } } });
        ui::Say("\nСОВЕТ: читайте, что собирается сделать враг. Замах встречайте защитой или Землёй.", ui::CYAN);
        ui::Pause();

        Game session{ std::move(hero), controller, mode == "easy" ? 75 : 100 };
        const GameState result = session.Run();
        if (result == GameState::eQuit) break;
        if (result == GameState::eWon)
        {
            ui::Title("ПОБЕДА", ui::GREEN);
            ui::Story("Сердце Рассвета тёплое, как живое. Когда вы выходите на поверхность,", ui::GREEN);
            ui::Story("над полем боя впервые за три года встаёт чистое солнце. Мечи опускаются.", ui::GREEN);
        }
        else
        {
            ui::Title("ВЫ ПОГИБЛИ", ui::RED);
            ui::Story("Факел гаснет. Во тьме кто-то неторопливо забирает ваше имя.", ui::RED);
        }
        ui::Say("Пройдено залов: " + std::to_string(session.Depth()) + ", уровень " + std::to_string(session.GetHero().GetLevel()));
        ui::Say("\nЕщё раз?");
        if (controller.Choose({ "again", { { "Да", "yes" }, { "Нет, выйти", "no" } } }) == "no") break;
    }
    return 0;
}

#ifndef __ANDROID__
int main(int argc, char** argv) { return DungeonMain(argc, argv); }
#endif
