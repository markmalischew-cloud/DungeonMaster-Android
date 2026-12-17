#include "monster.hpp"

#include <algorithm>

namespace game
{
namespace
{
constexpr auto FIRE  = SpellElement::eFire;
constexpr auto WATER = SpellElement::eWater;
constexpr auto EARTH = SpellElement::eEarth;
constexpr auto AIR   = SpellElement::eAir;
constexpr auto NONE  = SpellElement::eNone;

const std::vector<MonsterKind> KINDS{
    // ---------- этаж 1: Катакомбы ----------
    { "Гоблин-падальщик", 1, 90, 95, 10, 0, NONE, NONE, 1, true,
      "хихиканье и звон монет", "Гоблин облизывает нож и косится на ваш кошель.",
      "«Блестяшки! Отдай блестяшки!»", "«Не... мои... блестяшки...»" },
    { "Скелет-страж", 1, 80, 100, 5, ARMORED, EARTH, AIR, 0, false,
      "сухой стук кости о щит", "Груда костей в ржавом панцире поднимается с пола.",
      "Челюсть щёлкает: он считает ваши рёбра.", "Кости рассыпаются. Череп всё ещё смотрит." },
    { "Пещерная тварь-нетопырь", 1, 70, 90, 35, FLYING | VAMPIRE, AIR, NONE, 0, false,
      "хлопанье кожистых крыльев", "С потолка срывается нетопырь размером с собаку.",
      "Визг впивается в уши.", "Тварь шлёпается в лужу и долго дёргается." },
    { "Крысиный король", 1, 100, 90, 8, VENOM, FIRE, NONE, 1, false,
      "сотни коготков по камню", "Клубок крыс со сросшимися хвостами шевелится в углу.",
      "Десятки глоток пищат в унисон.", "Клубок распадается и разбегается по щелям." },
    { "Раздутый мертвец", 1, 110, 80, 0, VOLATILE, FIRE, WATER, 0, false,
      "булькающее дыхание и вонь", "Утопленник, раздувшийся от газов, бредёт к вам.",
      "«Хххолодно...»", "Тело оседает." },
    // ---------- этаж 2: Гнилые копи ----------
    { "Тролль-копатель", 2, 130, 95, 3, REGEN, FIRE, NONE, 0, true,
      "чавканье и тяжёлые шаги", "Тролль отрывается от чьей-то ноги и ухмыляется.",
      "«Мясо само пришло!»", "«Мясо... кусается...»" },
    { "Каменный голем", 2, 90, 110, 0, ARMORED, WATER, FIRE, 0, false,
      "скрежет камня о камень", "Стена оказывается не стеной. Она открывает глаза.",
      "Гул, от которого крошатся зубы.", "Голем разваливается на валуны." },
    { "Плакальщица", 2, 75, 100, 15, ETHEREAL | MANAEATER, FIRE, WATER, 0, true,
      "тихий женский плач", "Полупрозрачная женщина поднимает лицо без глаз.",
      "«Ты видел моего сына?..»", "Плач обрывается. Становится ещё страшнее." },
    { "Шипастый ползун", 2, 90, 90, 8, THORNS | VENOM, EARTH, NONE, 0, false,
      "шорох игл по стенам", "Многоножка в панцире из игл разворачивается кольцами.",
      "Жвала капают зелёным.", "Ползун сворачивается и затихает." },
    { "Культист Глубин", 2, 95, 105, 10, ANTIMAGIC, NONE, NONE, 2, true,
      "монотонный шёпот молитвы", "Человек в капюшоне улыбается. На нём амулет, пьющий свет.",
      "«Он уже знает твоё имя.»", "«Он... всё равно... проснётся...»" },
    // ---------- этаж 3: Чертоги Бездны ----------
    { "Рыцарь-отступник", 3, 100, 105, 8, ARMORED, EARTH, NONE, 2, true,
      "лязг латных сапог", "Рыцарь в чёрных латах медленно опускает забрало.",
      "«Я тоже пришёл сюда героем.»", "«Наконец-то... тишина...»" },
    { "Кровавый граф", 3, 100, 100, 18, VAMPIRE, FIRE, WATER, 2, true,
      "звон бокала и смех", "Бледный господин промокает губы кружевным платком.",
      "«Какой редкий букет у вашего страха.»", "«Как... вульгарно...»" },
    { "Тень без имени", 3, 80, 105, 20, ETHEREAL, AIR, EARTH, 0, false,
      "ничего. Даже ваших шагов", "Ваша тень встаёт с пола. Только она выше вас.",
      "Она повторяет ваши слова раньше, чем вы их скажете.", "Тень ложится на место. Почти на место." },
    { "Глазастая мерзость", 3, 110, 95, 5, ANTIMAGIC | REGEN, FIRE, NONE, 0, false,
      "мокрое моргание множества век", "Комок плоти открывает сразу сорок глаз.",
      "Все глаза смотрят в одну точку: в вашу.", "Глаза закрываются по одному." },
    { "Костяная виверна", 3, 105, 110, 28, FLYING | VENOM, AIR, NONE, 1, false,
      "свист крыльев без перепонок", "Скелет крылатого ящера падает из темноты.",
      "Костяной рёв сотрясает своды.", "Виверна ломается о камни." },
};

const MonsterKind MIMIC{ "Мимик", 1, 110, 110, 5, ARMORED, FIRE, NONE, 0, false, "", 
    "Крышка сундука распахивается: внутри зубы, зубы, зубы.", "Сундук чавкает.", "Мимик выплёвывает проглоченное." };

const std::vector<MonsterKind> BOSSES{
    { "Костяной Надзиратель", 1, 100, 100, 5, ARMORED, EARTH, AIR, 0, false, "удары цепи о решётку",
      "Великан из сотен костей волочит цепь с крюком. «ПОБЕГОВ НЕ БУДЕТ».",
      "«ВЕРНИСЬ В СВОЮ МОГИЛУ!»", "Цепь падает. Где-то внизу открываются ворота." },
    { "Матерь Пауков", 2, 100, 95, 12, VENOM, FIRE, NONE, 0, false, "стрекот и плач младенца",
      "Паутина вздрагивает. То, что вы приняли за свод пещеры, спускается на восьми ногах.",
      "«Мои деточки голодны...»", "Матерь поджимает лапы. Тысячи мелких глаз гаснут." },
    { "Повелитель Глубин", 3, 100, 100, 10, ARMORED, NONE, NONE, 0, false, "биение огромного сердца",
      "На троне из черепов сидит тот, кто называет себя вашим именем. За его спиной мерцает артефакт.",
      "«Все герои кормят меня. Накорми и ты.»", "Повелитель рассыпается пеплом, и сердце подземелья замолкает." },
};
} // namespace

Monster::Monster(const MonsterKind& kind, int level, int health, int damage, bool boss)
    : Combatant{ kind.name, level, health }, m_kind{ kind }, m_traits{ kind.traits }, m_damage{ damage }, m_boss{ boss }
{
    if (kind.tactic == 1)      m_tactic = std::make_unique<CowardlyTactic>();
    else if (kind.tactic == 2) m_tactic = std::make_unique<BeggingTactic>();
    else                       m_tactic = std::make_unique<AggressiveTactic>();
}

void Monster::PlanNext()
{
    ++m_sinceHeavy;
    // Замах: не два раза подряд и не реже чем раз в четыре хода
    if (m_sinceHeavy >= 2 && (m_sinceHeavy >= 4 || rng::Chance(m_boss ? 40 : 28)))
    {
        m_intent = Intent::eHeavy;
        m_sinceHeavy = 0;
    }
    else if (Is(ARMORED) && rng::Chance(20))
    {
        m_intent = Intent::eGuard;
    }
    else if ((m_boss || Is(MANAEATER)) && rng::Chance(15))
    {
        m_intent = Intent::eDrainHowl;
    }
    else
    {
        m_intent = Intent::eStrike;
    }
}

std::string Monster::TraitText() const
{
    std::string text;
    const auto add = [&](Trait trait, const char* description) {
        if (Is(trait)) text += std::string{ "  • " } + description + "\n";
    };
    add(ARMORED, "Панцирь: оружие вязнет (тяжёлое пробивает лучше). Бейте магией.");
    add(ETHEREAL, "Бесплотный: сталь проходит насквозь. Нужна магия.");
    add(FLYING, "Летает: трудно попасть, пока не сбит Воздухом.");
    add(REGEN, "Регенерация: раны затягиваются, пока не горит.");
    add(THORNS, "Шипы: удары оружием ранят и вас.");
    add(ANTIMAGIC, "Амулет тьмы: заклинания гаснут. Только оружие.");
    add(VAMPIRE, "Вампиризм: лечится, попадая по вам. Защищайтесь и уклоняйтесь.");
    add(VENOM, "Яд: его укусы отравляют.");
    add(MANAEATER, "Пожирает ману.");
    add(VOLATILE, "Раздут газом: взорвётся при смерти, если не горит.");
    static const char* elements[] = { "Огонь", "Вода", "Земля", "Воздух" };
    if (m_kind.weakness != NONE) text += std::string{ "  Слабость: " } + elements[static_cast<int>(m_kind.weakness)] + "\n";
    if (m_kind.resist != NONE) text += std::string{ "  Устойчивость: " } + elements[static_cast<int>(m_kind.resist)] + "\n";
    return text;
}

const MonsterKind& RandomKind(int floor)
{
    std::vector<const MonsterKind*> pool;
    for (const auto& kind : KINDS)
    {
        if (kind.floor == floor) pool.push_back(&kind);
    }
    return *rng::Pick(pool);
}

const MonsterKind& MimicKind() { return MIMIC; }
const MonsterKind& BossKind(int floor) { return BOSSES.at(static_cast<std::size_t>(floor - 1)); }

std::unique_ptr<Monster> MakeMonster(const MonsterKind& kind, int floor, int heroLevel, bool boss)
{
    constexpr int HEALTH[] = { 82, 178, 280 };
    constexpr int DAMAGE[] = { 16, 28, 41 };
    constexpr int BOSS_HEALTH[] = { 230, 480, 820 };
    constexpr int BOSS_DAMAGE[] = { 19, 32, 45 };
    const int f = floor - 1;
    // Уровень монстра отличается от героя не больше чем на 3
    const int expected = 1 + f * 3 + rng::Range(0, 2) + (boss ? 1 : 0);
    const int level = std::clamp(expected, std::max(1, heroLevel - 3), std::min(10, heroLevel + 3));
    const int health = (boss ? BOSS_HEALTH[f] : HEALTH[f] * kind.health / 100);
    const int damage = (boss ? BOSS_DAMAGE[f] : DAMAGE[f]) * kind.damage / 100;
    return std::make_unique<Monster>(kind, level, health, damage, boss);
}
} // namespace game
