#include "battle.hpp"

namespace game
{
namespace
{
int Vary(int value) { return value * rng::Range(85, 115) / 100; }

int Power(const Hero& hero)   // физический урон одного удара
{
    const Weapon& weapon = hero.GetWeapon();
    const int perLevel = weapon.GetSpeed() == WeaponSpeed::eFast ? 2 : 3;
    return (weapon.GetDamage() + perLevel * (hero.GetLevel() - 1)) * (100 + hero.WeaponBonus(weapon)) / 100;
}
} // namespace

void LevelUpChoices(Context& c, int levels)
{
    for (int i = 0; i < levels; ++i)
    {
        ui::Say("\n*** НОВЫЙ УРОВЕНЬ! Вы чувствуете, как крепнет тело. Что развить?", ui::YELLOW);
        const std::string pick = c.Ask("levelup", { { "Живучесть (+20 здоровья)", "hp" },
                                                    { "Разум (+20 маны)", "mp" },
                                                    { "Удачу (+2: криты, уклонение, ловушки)", "luck" } });
        if (pick == "hp")      c.hero.AddMaxHealth(20);
        else if (pick == "mp") c.hero.AddMaxMana(20);
        else                   c.hero.AddLuck(2);
    }
}

void Battle::Resolve(Context& c)
{
    Monster& m = *m_monster;
    ui::Title(m.GetName() + " (ур. " + std::to_string(m.GetLevel()) + ")", ui::RED);
    ui::Story(m.Kind().intro, ui::PURPLE);
    ui::Story(m.Kind().taunt, ui::RED);
    ui::Say(m.TraitText(), ui::CYAN);
    m.PlanNext();
    m.SetIntent(Intent::eStrike);
    if (m.GetLevel() > c.hero.GetLevel() && rng::Chance(50 - c.hero.Luck()))
    {
        ui::Say("Враг опытнее вас и бьёт первым!", ui::RED);
        MonsterHit(c, 80, false);
    }

    while (!m_over && c.hero.IsAlive() && m.IsAlive())
    {
        m_defending = false;
        ShowState(c);
        if (!PlayerTurn(c)) break;
        if (!m.IsAlive()) break;

        const int burn = m.TickEffects();
        if (burn > 0) ui::Say(m.GetName() + " страдает от эффектов: -" + std::to_string(burn), ui::YELLOW);
        if (!m.IsAlive()) break;
        CheckPhase();
        MonsterTurn(c);
        if (m_over) break;

        if (m_poisonTurns > 0 && c.hero.IsAlive())
        {
            const int poison = 3 + 3 * c.floor;
            c.hero.TakeDamage(poison);
            --m_poisonTurns;
            ui::Say("Яд жжёт вены: -" + std::to_string(poison), ui::GREEN);
        }
    }

    if (!c.hero.IsAlive())
    {
        m_outcome = Outcome::eDead;
        return;
    }
    if (!m.IsAlive())
    {
        ui::Story("\n" + std::string{ m.Kind().death }, ui::PURPLE);
        if (m.Is(VOLATILE) && !m.Has(SpellElement::eFire))
        {
            const int blast = m_defending ? 6 : 24;
            c.hero.TakeDamage(std::min(blast, c.hero.GetHealth() - 1));
            ui::Say("Труп лопается! Взрыв гнили: -" + std::to_string(blast) + " (огонь бы этого не допустил)", ui::RED);
        }
        Reward(c, 100, true);
    }
}

void Battle::ShowState(Context& c) const
{
    const Hero& h = c.hero;
    const Monster& m = *m_monster;
    ui::Say("\n" + m.GetName() + "  " + ui::Bar(m.GetHealth(), m.GetMaxHealth(), ui::RED));
    std::string status;
    if (m.Has(SpellElement::eFire))  status += "[горит] ";
    if (m.Has(SpellElement::eWater)) status += "[мокрый] ";
    if (m.Has(SpellElement::eAir))   status += "[сбит на землю] ";
    if (m.stunned > 0)               status += "[оглушён] ";
    if (!status.empty()) ui::Say("  " + status, ui::YELLOW);
    ui::Say(h.GetName() + "  HP " + ui::Bar(h.GetHealth(), h.GetMaxHealth(), ui::GREEN));
    std::string charge;
    for (int i = 0; i < MAX_CHARGE; ++i) charge += i < h.Charge() ? "■" : "□";
    ui::Say("  MP " + ui::Bar(h.Mana(), h.MaxMana(), ui::BLUE) + "   заряд " + charge
            + (m_poisonTurns > 0 ? "   [отравлен]" : ""));

    if (m.stunned > 0)                        ui::Say("» Враг не может пошевелиться.", ui::CYAN);
    else if (m.Next() == Intent::eHeavy)      ui::Say("(!) " + m.GetName() + " ЗАМАХИВАЕТСЯ для сокрушительного удара!", ui::RED);
    else if (m.Next() == Intent::eGuard)      ui::Say("» Враг закрывается щитом: оружие сейчас почти бесполезно.", ui::CYAN);
    else if (m.Next() == Intent::eDrainHowl)  ui::Say("» Враг набирает воздух для жуткого воя (лечение и кража маны).", ui::PURPLE);
    else                                      ui::Say("» Враг готовится атаковать.", ui::DIM);
}

bool Battle::PlayerTurn(Context& c)
{
    Hero& h = c.hero;
    Monster& m = *m_monster;
    while (true)
    {
        const std::string ability = std::string{ h.AbilityName() } + " (" + h.AbilityText() + ")"
                                  + (h.Charge() < MAX_CHARGE ? " — нужен заряд ■■■" : " — ГОТОВО!");
        const std::string pick = c.Ask("battle",
            { { "Атаковать: " + h.GetWeapon().GetName(), "attack" },
              { "Защита (урон сильно меньше, +мана, +заряд, перевязать яд)", "defend" },
              { "Магия стихий", "spell" },
              { ability, "ability", h.Charge() == MAX_CHARGE },
              { "Предмет из сумки", "potion" },
              { "Заговорить", "talk", !m_talked && !m.IsBoss() },
              { "Сбежать", "flee", !m.IsBoss() },
              { "Изучить врага (бесплатно)", "info" } },
            &m);

        if (pick == "attack")  { Attack(c); return true; }
        if (pick == "ability") { Ability(c); return true; }
        if (pick == "spell")   { if (CastMenu(c)) return true; continue; }
        if (pick == "potion")  { if (PotionMenu(c)) return !m_over; continue; }
        if (pick == "info")
        {
            ui::Say(m.TraitText().empty() ? "Обычный противник, без хитростей." : m.TraitText(), ui::CYAN);
            continue;
        }
        if (pick == "defend")
        {
            m_defending = true;
            m_poisonTurns = 0;
            h.AddCharge(1);
            h.RestoreMana(h.MaxMana() / 10);
            ui::Say("Вы уходите в защиту и переводите дыхание.", ui::CYAN);
            return true;
        }
        if (pick == "talk")
        {
            m_talked = true;
            const int chance = 18 + h.Luck() * 2 + (h.GetClass() == HeroClass::eThief ? 22 : 0)
                             - (m.GetLevel() - h.GetLevel()) * 6;
            if (m.Kind().talks && rng::Chance(chance))
            {
                ui::Story("Вы находите нужные слова. " + m.GetName() + " отступает во тьму и бросает вам кошель.", ui::GREEN);
                h.Earn(Gold{ 20 * c.floor });
                m_outcome = Outcome::eEscaped;
                return false;
            }
            ui::Say(m.Kind().talks ? "«Поздно для разговоров!»" : "Оно не понимает слов.", ui::RED);
            return true;
        }
        if (pick == "flee")
        {
            if (rng::Chance(45 + h.Luck() * 2 + (h.GetClass() == HeroClass::eThief ? 15 : 0)))
            {
                ui::Say("Вы захлопываете за собой дверь. Сердце колотится.", ui::YELLOW);
                m_outcome = Outcome::eEscaped;
                return false;
            }
            ui::Say("Побег не удался: удар в спину!", ui::RED);
            MonsterHit(c, 100, false);
            return true;
        }
    }
}

bool Battle::CastMenu(Context& c)
{
    std::vector<Option> options;
    static const char* tags[] = { "fire", "water", "earth", "air" };
    for (int i = 0; i < 4; ++i)
    {
        const int cost = c.hero.SpellCost(static_cast<SpellElement>(i));
        options.push_back({ std::string{ SPELLS[i].name } + " — " + std::to_string(cost) + " маны: " + SPELLS[i].hint,
                            tags[i], c.hero.Mana() >= cost });
    }
    options.push_back({ "Назад", "back" });
    const std::string pick = c.Ask("spell", std::move(options), m_monster.get());
    for (int i = 0; i < 4; ++i)
    {
        if (pick == tags[i])
        {
            Cast(c, static_cast<SpellElement>(i));
            return true;
        }
    }
    return false;
}

bool Battle::PotionMenu(Context& c)
{
    Hero& h = c.hero;
    Monster& m = *m_monster;
    const auto entry = [&](const char* name, PotionKind kind, const char* tag) {
        const int count = h.Bag().Count(kind);
        return Option{ std::string{ name } + " x" + std::to_string(count), tag, count > 0 };
    };
    const std::string pick = c.Ask("potion",
        { entry("Зелье исцеления", PotionKind::eHealth, "health"), entry("Зелье маны", PotionKind::eMana, "mana"),
          entry("Противоядие", PotionKind::eAntidote, "antidote"), entry("Огненная склянка", PotionKind::eBomb, "bomb"),
          entry("Дымовая шашка", PotionKind::eSmoke, "smoke"), { "Назад", "back" } },
        &m);
    if (pick == "health" && h.Bag().Consume(PotionKind::eHealth))
    {
        h.Heal(h.GetMaxHealth() * 45 / 100);
        ui::Say("Тепло растекается по телу.", ui::GREEN);
    }
    else if (pick == "mana" && h.Bag().Consume(PotionKind::eMana))
    {
        h.RestoreMana(h.MaxMana() / 2);
        ui::Say("Разум проясняется.", ui::BLUE);
    }
    else if (pick == "antidote" && h.Bag().Consume(PotionKind::eAntidote))
    {
        m_poisonTurns = 0;
        h.Heal(10);
        ui::Say("Яд отступает.", ui::GREEN);
    }
    else if (pick == "bomb" && h.Bag().Consume(PotionKind::eBomb))
    {
        ui::Say("Склянка разбивается в огненный цветок!", ui::YELLOW);
        m.ApplyEffect(SpellElement::eFire, 3, 5 + 3 * c.floor);
        Hurt(c, 20 + 22 * c.floor);
    }
    else if (pick == "smoke" && !m.IsBoss() && h.Bag().Consume(PotionKind::eSmoke))
    {
        ui::Say("Дым скрывает ваш отход.", ui::YELLOW);
        m_outcome = Outcome::eEscaped;
        m_over = true;
    }
    else
    {
        if (pick == "smoke") ui::Say("От такого врага дым не спасёт.", ui::RED);
        return false;
    }
    return true;
}

void Battle::Hurt(Context&, int damage)
{
    m_monster->TakeDamage(damage);
    ui::Say("  " + m_monster->GetName() + ": -" + std::to_string(damage), ui::YELLOW);
}

void Battle::Attack(Context& c)
{
    Hero& h = c.hero;
    Monster& m = *m_monster;
    const Weapon& weapon = h.GetWeapon();
    const bool slow = weapon.GetSpeed() == WeaponSpeed::eSlow;
    int strikes = weapon.GetSpeed() == WeaponSpeed::eFast ? 2 : 1;
    if (weapon.GetSpeed() == WeaponSpeed::eMedium && rng::Chance(10 + h.Luck()))
    {
        strikes = 2;
        ui::Say("Вы ловите ритм и бьёте дважды!", ui::CYAN);
    }
    const bool grounded = m.Has(SpellElement::eAir) || m.stunned > 0;
    int dodge = std::clamp(m.Kind().dodge + (m.GetLevel() - h.GetLevel()) * 3 - h.Luck() / 2, 0, 55);
    if (grounded) dodge = 0;
    bool landed = false;
    for (int i = 0; i < strikes && m.IsAlive(); ++i)
    {
        if (!rng::Chance((slow ? 84 : 95) - dodge))
        {
            ui::Say("  Промах! Враг уходит из-под удара.", ui::DIM);
            continue;
        }
        int damage = Vary(Power(h));
        if (m.Is(ETHEREAL))     { damage = damage * 25 / 100; ui::Say("  Сталь проходит сквозь туман...", ui::DIM); }
        else if (m.Is(ARMORED)) { damage = damage * (slow ? 80 : 45) / 100; ui::Say("  Панцирь гасит удар.", ui::DIM); }
        if (m.Next() == Intent::eGuard && m.stunned == 0) damage = damage * 25 / 100;
        if (rng::Chance(weapon.GetCrit() + h.Luck()))
        {
            damage = damage * 170 / 100;
            ui::Say("  КРИТИЧЕСКИЙ УДАР!", ui::YELLOW);
        }
        Hurt(c, std::max(1, damage));
        landed = true;
        if (m.Is(THORNS))
        {
            const int back = std::max(1, damage / 5);
            h.TakeDamage(back);
            ui::Say("  Шипы впиваются в руку: -" + std::to_string(back), ui::RED);
        }
    }
    if (landed)
    {
        h.AddCharge(1);
        if (slow && m.IsAlive() && rng::Chance(22) && Stun()) ui::Say("  Тяжёлый удар оглушает врага!", ui::CYAN);
    }
}

bool Battle::Stun()
{
    if (m_stunGuard > 0 || (m_monster->IsBoss() && !rng::Chance(60))) return false;
    m_monster->stunned = 1;
    m_stunGuard = 3;
    return true;
}

void Battle::Cast(Context& c, SpellElement element)
{
    Hero& h = c.hero;
    Monster& m = *m_monster;
    const Spell& spell = SPELLS[static_cast<std::size_t>(element)];
    h.SpendMana(h.SpellCost(element));
    h.AddCharge(1);
    ui::Say(std::string{ "Вы взываете к стихии: " } + spell.name + "!", ui::BLUE);
    int damage = Vary(spell.damage * (100 + 13 * (h.GetLevel() - 1)) / 100 * (100 + h.SpellBonus()) / 100);
    if (m.Is(ANTIMAGIC))
    {
        ui::Say("  Амулет тьмы пожирает чары!", ui::PURPLE);
        Hurt(c, damage * 20 / 100);
        return;
    }
    const bool weak = m.Kind().weakness == element;
    if (weak) { damage = damage * 160 / 100; ui::Say("  Уязвимость!", ui::YELLOW); }
    if (m.Kind().resist == element) { damage = damage * 45 / 100; ui::Say("  Враг почти не замечает этого.", ui::DIM); }
    const bool wasWet = m.Has(SpellElement::eWater);
    Hurt(c, damage);
    const bool interrupt = element == SpellElement::eEarth && m.Next() == Intent::eHeavy;
    const bool proc = rng::Chance(spell.effectChance + h.GetWeapon().EffectBonus() + (weak ? 20 : 0));
    switch (element)
    {
        case SpellElement::eFire:
            if (proc) { m.ApplyEffect(element, 3, 4 + 2 * h.GetLevel()); ui::Say("  Враг вспыхивает!", ui::YELLOW); }
            break;
        case SpellElement::eWater:
            if (proc) { m.ApplyEffect(element, 3, 0); ui::Say("  Враг промок: его удары слабее.", ui::CYAN); }
            break;
        case SpellElement::eEarth:
            if (interrupt)
            {
                m.SetIntent(Intent::eStrike);
                m.stunned = 1;
                ui::Say("  Камень бьёт под колени: замах сорван!", ui::GREEN);
            }
            else if (proc && Stun()) ui::Say("  Враг оцепенел.", ui::CYAN);
            break;
        default:
            if (proc)
            {
                m.ApplyEffect(element, 3, 2 + h.GetLevel());
                ui::Say("  Вихрь прижимает врага к земле.", ui::CYAN);
                if (wasWet && Stun())
                {
                    m.RemoveEffect(SpellElement::eWater);
                    ui::Say("  КОМБО! Влага схватывается льдом: враг заморожен.", ui::CYAN);
                }
            }
            break;
    }
}

void Battle::Ability(Context& c)
{
    Hero& h = c.hero;
    Monster& m = *m_monster;
    h.SpendCharge();
    ui::Say(std::string{ "*** " } + h.AbilityName() + "! ✦", ui::YELLOW);
    if (h.GetClass() == HeroClass::eWarrior)
    {
        Hurt(c, Power(h) * (m.Is(ETHEREAL) ? 110 : 220) / 100);
        if (Stun()) ui::Say("  Враг оглушён.", ui::CYAN);
    }
    else if (h.GetClass() == HeroClass::eMage)
    {
        Hurt(c, Vary(45 + 13 * h.GetLevel()));
        h.RestoreMana(h.MaxMana() * 35 / 100);
    }
    else
    {
        Hurt(c, Power(h) * (m.Is(ETHEREAL) ? 130 : 340) / 100);
        const int loot = 8 * c.floor + rng::Range(0, h.Luck());
        h.Earn(Gold{ loot });
        ui::Say("  Заодно вы срезаете кошель: +" + std::to_string(loot) + " зол.", ui::GREEN);
        m_vanished = true;
    }
}

void Battle::MonsterHit(Context& c, int percent, bool heavy)
{
    Hero& h = c.hero;
    Monster& m = *m_monster;
    if (m_vanished)
    {
        m_vanished = false;
        ui::Say(m.GetName() + " бьёт по пустой тени.", ui::CYAN);
        return;
    }
    int dodge = std::clamp(h.Dodge() + (h.GetLevel() - m.GetLevel()) * 3, 3, 45);
    if (heavy) dodge /= 2;
    if (rng::Chance(dodge))
    {
        ui::Say("Вы уклоняетесь! (+заряд)", ui::GREEN);
        h.AddCharge(1);
        return;
    }
    int damage = Vary(m.Damage() * percent / 100) * c.damagePercent / 100;
    if (m.Has(SpellElement::eWater)) damage = damage * 70 / 100;
    if (m_defending) damage = damage * (heavy ? 22 : 40) / 100;
    if (rng::Chance(7))
    {
        damage = damage * 140 / 100;
        ui::Say("Враг находит брешь в защите!", ui::RED);
    }
    damage = std::max(1, damage - h.Defense());
    h.TakeDamage(damage);
    ui::Say(m.GetName() + " бьёт: вы теряете " + std::to_string(damage) + " здоровья.", ui::RED);
    if (m_defending)
    {
        if (heavy) { h.AddCharge(1); ui::Say("Замах принят на защиту! +заряд", ui::GREEN); }
        return;
    }
    if (m.Is(VAMPIRE)) { m.Heal(damage * 90 / 100); ui::Say("Он пьёт вашу кровь и крепнет.", ui::PURPLE); }
    if (m.Is(VENOM) && rng::Chance(45)) { m_poisonTurns = 3; ui::Say("Яд проникает в рану!", ui::GREEN); }
    if (m.Is(MANAEATER)) { h.SpendMana(12); ui::Say("Вы чувствуете, как уходит мана.", ui::PURPLE); }
}

void Battle::MonsterTurn(Context& c)
{
    Monster& m = *m_monster;
    if (m.Is(REGEN) && !m.Has(SpellElement::eFire))
    {
        m.Heal(m.GetMaxHealth() * (m.IsBoss() ? 4 : 9) / 100);
        ui::Say("Раны врага затягиваются на глазах...", ui::PURPLE);
    }
    if (m_stunGuard > 0) --m_stunGuard;
    if (m.stunned > 0)
    {
        --m.stunned;
        ui::Say(m.GetName() + " пропускает ход.", ui::CYAN);
        m.PlanNext();
        return;
    }
    const MonsterAction action = m.IsBoss() ? MonsterAction::eAttack : m.ChooseAction();
    if (action == MonsterAction::eFlee && rng::Chance(60))
    {
        ui::Story(m.GetName() + " с визгом убегает в темноту!", ui::YELLOW);
        m_over = true;
        Reward(c, 60, false);
        return;
    }
    if (action == MonsterAction::eBegForMercy && !m_talked)
    {
        m_talked = true;
        ui::Story(m.GetName() + " падает на колени: «Пощади! Я отдам всё, что есть!»", ui::YELLOW);
        const std::string pick = c.Ask("beg", { { "Пощадить (золото и удача)", "spare" }, { "Добить (опыт)", "kill" } }, &m);
        m_over = true;
        if (pick == "spare")
        {
            c.hero.Earn(Gold{ 25 * c.floor });
            c.hero.AddLuck(1);
            ui::Say("Милосердие в таком месте — редкость. Удача это заметила.", ui::GREEN);
            Reward(c, 60, false);
        }
        else
        {
            ui::Story(m.Kind().death, ui::PURPLE);
            Reward(c, 120, true);
        }
        return;
    }
    switch (m.Next())
    {
        case Intent::eStrike: MonsterHit(c, 100, false); break;
        case Intent::eHeavy:  MonsterHit(c, 230, true); break;
        case Intent::eGuard:  ui::Say(m.GetName() + " отсиживается за щитом.", ui::DIM); break;
        case Intent::eDrainHowl:
            m.Heal(m.GetMaxHealth() * 7 / 100);
            c.hero.SpendMana(18);
            ui::Say("Вой пробирает до костей: враг лечится, ваша мана тает.", ui::PURPLE);
            break;
    }
    if (m.IsBoss() && rng::Chance(30)) ui::Story(m.Kind().taunt, ui::RED);
    m.PlanNext();
}

// Боссы меняют правила по ходу боя
void Battle::CheckPhase()
{
    Monster& m = *m_monster;
    if (!m.IsBoss()) return;
    const bool last = std::string{ m.Kind().name } == "Повелитель Глубин";
    if (m_phase == 0 && m.HealthPercent() < (last ? 66 : 50))
    {
        m_phase = 1;
        if (last)
        {
            m.SetTraits(ANTIMAGIC);
            ui::Story("\n*** Панцирь трескается. Под ним — пустота, пожирающая чары. Теперь только сталь! ***", ui::RED);
        }
        else
        {
            m.Enrage(15);
            ui::Story("\n*** " + m.GetName() + " приходит в ярость! ***", ui::RED);
        }
    }
    else if (last && m_phase == 1 && m.HealthPercent() < 33)
    {
        m_phase = 2;
        m.SetTraits(REGEN | VAMPIRE);
        ui::Story("\n*** Амулет лопается. Повелитель пьёт кровь и срастается: жгите его и берегитесь! ***", ui::RED);
    }
}

void Battle::Reward(Context& c, int xpPercent, bool loot)
{
    Hero& h = c.hero;
    const bool boss = m_monster->IsBoss();
    constexpr int XP[] = { 80, 170, 310 };
    const int xp = XP[c.floor - 1] * xpPercent / 100 * (boss ? 25 : 10) / 10;
    const int gold = (rng::Range(14, 26) * c.floor) * (boss ? 4 : 1);
    h.Earn(Gold{ gold });
    ui::Say("\nПобеда. Опыт +" + std::to_string(xp) + ", золото +" + std::to_string(gold), ui::GREEN);
    if (boss)
    {
        const int tier = std::min(3, c.floor + 1);
        h.Give(RandomWeapon(tier, h.GetClass()));
        h.Give(RandomArmor(tier));
        h.Give(MakePotion(PotionKind::eHealth));
        h.Heal(h.GetMaxHealth());
        h.RestoreMana(h.MaxMana());
        ui::Say("Сила поверженного врага исцеляет вас полностью.", ui::GREEN);
    }
    else
    {
        if (loot && rng::Chance(40 + h.Luck())) h.Give(RandomLoot(c.floor, h.GetClass()));
        h.Heal(h.GetMaxHealth() * 12 / 100);
        h.RestoreMana(h.MaxMana() * 18 / 100);
    }
    LevelUpChoices(c, h.GainExperience(xp));
}
} // namespace game
