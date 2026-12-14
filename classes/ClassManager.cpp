#include "ClassManager.h"
#include "../UI.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>

using namespace std;

string getClassName(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return "Воин";
    if (hClass == HeroClass::Rogue)       return "Разбойник";
    if (hClass == HeroClass::Mage)        return "Маг";
    if (hClass == HeroClass::DarkKnight)  return "Чёрный рыцарь";
    if (hClass == HeroClass::Legionnaire) return "Легионер";
    return "Стрелок";
}

string getClassColor(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return GREEN;
    if (hClass == HeroClass::Rogue)       return CYAN;
    if (hClass == HeroClass::Mage)        return MAGENTA;
    if (hClass == HeroClass::DarkKnight)  return RED;
    if (hClass == HeroClass::Legionnaire) return YELLOW;
    return BLUE;
}

string getClassRelicName(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return "Клинок Берсерка (Навык: Вихрь стали)";
    if (hClass == HeroClass::Rogue)       return "Теневой кинжал (Навык: Танец теней)";
    if (hClass == HeroClass::Mage)        return "Древний гримуар (Навык: Метеоритный дождь)";
    if (hClass == HeroClass::DarkKnight)  return "Проклятый цвайхандер (Навык: Жатва душ)";
    if (hClass == HeroClass::Legionnaire) return "Штандарт Легиона (Навык: Натиск когорты)";
    return "Лук Бури (Навык: Град стрел)";
}

bool classUsesMana(HeroClass hClass) {
    return hClass == HeroClass::Mage || hClass == HeroClass::DarkKnight;
}

void chooseHeroClass(Hero& player) {
    int selected = 0; // 0..5
    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l" << endl;
        printCentered(CYAN + BOLD + "╔══════════════════════════════════════════════════════════════════════════════╗" + RESET);
        printCentered(CYAN + BOLD + "║                          ВЫБЕРИТЕ КЛАСС ПЕРСОНАЖА                            ║" + RESET);
        printCentered(CYAN + BOLD + "╚══════════════════════════════════════════════════════════════════════════════╝" + RESET);
        cout << endl;

        vector<string> lines = {
            (selected == 0 ? GREEN + BOLD + "► [ 1. ВОИН ]          " : "    1. Воин            ") + "16 HP | 4 урон | 3 ОД — Глухая оборона (щит)" + RESET,
            (selected == 1 ? CYAN + BOLD + "► [ 2. РАЗБОЙНИК ]     " : "    2. Разбойник       ") + "12 HP | 4 урон | 4 ОД | +1 Отмычка — Крит и уклонение" + RESET,
            (selected == 2 ? MAGENTA + BOLD + "► [ 3. МАГ ]           " : "    3. Маг             ") + "10 HP | 3 урон | 3 ОД | 6 MP — Мощная магия и ТП" + RESET,
            (selected == 3 ? RED + BOLD + "► [ 4. ЧЁРНЫЙ РЫЦАРЬ ] " : "    4. Чёрный рыцарь   ") + "14 HP | 4 урон | 3 ОД | 4 MP — Вампиризм и тёмный щит" + RESET,
            (selected == 4 ? YELLOW + BOLD + "► [ 5. ЛЕГИОНЕР ]      " : "    5. Легионер        ") + "15 HP | 3 урон | 3 ОД — Дротик и стена щитов" + RESET,
            (selected == 5 ? BLUE + BOLD + "► [ 6. СТРЕЛОК ]       " : "    6. Стрелок         ") + "12 HP | 4 урон | 3 ОД — Дальний бой, меткость и криты" + RESET
        };

        printCentered("┌──────────────────────────────────────────────────────────────────────────────┐");
        for (const string& l : lines) printCentered(l);
        printCentered("└──────────────────────────────────────────────────────────────────────────────┘");
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-6] — выбор, [Enter] — подтвердить" + RESET);
        MenuKey key = readMenuKey();
        if (key == MenuKey::Up)        selected = (selected + 5) % 6;
        else if (key == MenuKey::Down) selected = (selected + 1) % 6;
        else if (key == MenuKey::Key1) { selected = 0; key = MenuKey::Enter; }
        else if (key == MenuKey::Key2) { selected = 1; key = MenuKey::Enter; }
        else if (key == MenuKey::Key3) { selected = 2; key = MenuKey::Enter; }
        else if (key == MenuKey::Key4) { selected = 3; key = MenuKey::Enter; }
        else if (key == MenuKey::Key5) { selected = 4; key = MenuKey::Enter; }
        else if (key == MenuKey::Key6) { selected = 5; key = MenuKey::Enter; }

        if (key == MenuKey::Enter) {
            cout << "\033[?25h";
            player.maxMana = player.mana = 0;
            if (selected == 0) { player.hClass = HeroClass::Warrior; player.maxHp = player.hp = 16; player.dmg = 4; player.maxAp = player.ap = 3; }
            else if (selected == 1) { player.hClass = HeroClass::Rogue; player.maxHp = player.hp = 12; player.dmg = 4; player.maxAp = player.ap = 4; player.lockpicks += 1; }
            else if (selected == 2) { player.hClass = HeroClass::Mage; player.maxHp = player.hp = 10; player.dmg = 3; player.maxAp = player.ap = 3; player.maxMana = player.mana = 6; }
            else if (selected == 3) { player.hClass = HeroClass::DarkKnight; player.maxHp = player.hp = 14; player.dmg = 4; player.maxAp = player.ap = 3; player.maxMana = player.mana = 4; }
            else if (selected == 4) { player.hClass = HeroClass::Legionnaire; player.maxHp = player.hp = 15; player.dmg = 3; player.maxAp = player.ap = 3; }
            else { player.hClass = HeroClass::Marksman; player.maxHp = player.hp = 12; player.dmg = 4; player.maxAp = player.ap = 3; }
            return;
        }
    }
}

vector<string> getHeroBattleArt(HeroClass hClass, int animState) {
    if (hClass == HeroClass::Warrior) return {
        "      .---.          ",
        "     /_____\\     /\\  ",
        "    | [===] |    ||  ",
        "     \\  -  /     ||  ",
        "   .-[=====]-.  _||_ ",
        "  /  |  +  |  \\ \\__/ ",
        " | .---.|  |  |  ||  "
    };
    if (hClass == HeroClass::Rogue) return {
        "       _____         ",
        "      / / \\ \\        ",
        "     |_|-_-|_|       ",
        "      \\_____/        ",
        "    .-'-----'-.      ",
        "   // |\\\\   | \\\\     ",
        "  V   |_____|   V    "
    };
    if (hClass == HeroClass::Mage) return {
        "         /\\          ",
        "        /  \\         ",
        "     __-'--'-__   _  ",
        "      | (o o) |  (*) ",
        "       \\  -  /   \\|/ ",
        "     .-'-----'-.  |  ",
        "    /  |  *  |  \\ |  "
    };
    if (hClass == HeroClass::DarkKnight) {
        if (animState == 2) return {
            "      ._____.        ",
            "      |[===]|     _  ",
            "      \\ --- / ___| |_",
            "    .-[=====]()__|___",
            "   /   / + \\     |_| ",
            "  |___|__|__|        ",
            "      ||   ||        "
        };
        return {
            "      ._____.     /\\ ",
            "      |[===]|    / / ",
            "      \\ --- /   / /  ",
            "    .-[=====]-./ /   ",
            "   /   / + __/ /__   ",
            "  |___|__|0_|__|     ",
            "      ||   ||        "
        };
    }
    return {
        "       .---.         ",
        "   ^  /_____\\        ",
        "   \\\\| [===] |       ",
        " /\\ .-[===]_______   ",
        " ||/ |++++|  ___  |  ",
        " ==| |++++| |___| |  ",
        " ()|_||  ||_______|  "
    };
    return {
        "       .---.         ",
        "      / ___ \\   |)   ",
        "     | (o o) |  | \\  ",
        "      \\  -  / --|--|>",
        "    .-'-----'-  | /  ",
        "   /  | [X] | \\ |)   ",
        "  |___|_____|__|     "
    };

}
vector<SkillCard> getClassSkillCards(const Hero& player, const BattleContext& ctx) {
    vector<SkillCard> cards;
    int effDmg = (int)std::round(player.dmg * ctx.dmgBuffMult);
    int atc1Bonus = (player.generalPassive == 3 ? 10 : 0) + (player.hClass == HeroClass::Warrior && player.classPassive == 1 ? 5 : 0)
                  + (player.hClass == HeroClass::Mage && player.classPassive == 4 ? 50 : 0);
    int atc1Dmg = (int)std::round(effDmg * (1.0f + atc1Bonus / 100.0f))

    + ((player.hClass == HeroClass::Legionnaire && player.classPassive == 1) ? 1 : 0);

        auto apCost = [&](int base, float mult) {
        return std::max(1, (int)std::round(base * mult));
    };


    

    if (player.hClass == HeroClass::Warrior) {
        int shldBonus = (player.classPassive == 3) ? 65 : 60;
        cards.push_back({"Быстрый удар", "Наносит " + to_string(atc1Dmg) + " физ. урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({"Глухая оборона", "Удар (" + to_string((int)std::round(effDmg * 0.8f)) + ") + блок щитом (-" + to_string(shldBonus) + "% урона).", "2 ОД", CYAN, 2, {"  .-----.  ", "  | [+] |  ", "  \\     /  ", "   '---'   "}});
        if (player.hasUltimate) cards.push_back({"Вихрь стали", "Урон x3 + вампиризм 35% от нанесённого.", "3 ОД", YELLOW, 3, {"   \\ | /   ", "   - * -   ", "   / | \\   ", "  ( === )  "}});
    } else if (player.hClass == HeroClass::Rogue) {
        cards.push_back({"Быстрый удар", "Выпад клинком на " + to_string(atc1Dmg) + " урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({"Удар в спину", "Критический удар x2 (" + to_string(effDmg * 2) + " урона).", "2 ОД", MAGENTA, 2, {"    /\\     ", "   /  \\    ", "   \\  /    ", "    \\/     "}});
        if (player.hasUltimate) cards.push_back({"Танец теней", "Шквал клинков x3.6 (" + to_string((int)std::round(effDmg * 3.6f)) + " урона).", "3 ОД", YELLOW, 3, {"  \\  |  /  ", "   --X--   ", "  /  |  \\  ", "  *  *  *  "}});
    } else if (player.hClass == HeroClass::Mage) {
        float mApMult  = (player.classPassive == 2) ? 0.80f : 1.0f;
        float mDmgMult = (player.classPassive == 2) ? 0.80f : ((player.classPassive == 3) ? 1.20f : 1.0f);
        int fbAp = apCost(2, mApMult), metAp = apCost(3, mApMult), healAp = apCost(2, mApMult);
        cards.push_back({"Удар посохом", "Базовая атака на " + to_string(atc1Dmg) + " урона.", "1 ОД", RED, 1, {"    (*)    ", "    \\|/    ", "     |     ", "     |     "}});
        cards.push_back({"Огненный шар", "Магия x2.3 (" + to_string((int)std::round(effDmg * 2.3f * mDmgMult)) + " урона).", to_string(fbAp) + "ОД 2MP", RED, 2, {"    ( )    ", "   ( * )   ", "    `~'    ", "           "}});
        if (player.hasUltimate) cards.push_back({"Метеоритный дождь", "Мощная магия x4.2 (" + to_string((int)std::round(effDmg * 4.2f * mDmgMult)) + " урона).", to_string(metAp) + "ОД 4MP", MAGENTA, 3, {"   * . *   ", "  . * * .  ", "   v v v   ", "           "}});
        if (player.hasHealSpell) cards.push_back({"Молитва жизни", "Восстанавливает +60% макс. HP.", to_string(healAp) + "ОД 2MP", GREEN, 4, {"    .+.    ", "   ( + )   ", "    '|'    ", "           "}});
    } else if (player.hClass == HeroClass::DarkKnight) {
        cards.push_back({"Тёмный выпад", "Удар (" + to_string(atc1Dmg) + ") + вампиризм 10% от урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({"Тёмный щит", "Поглощает 50% урона врага на этот ход.", "1 ОД 1MP", MAGENTA, 2, {"  .-----.  ", "  | [#] |  ", "  \\     /  ", "   '---'   "}});
        cards.push_back({"Тёмный клинок", "+10% урона и +5% шанса крита до конца боя.", "2 ОД", RED, 5, {"    /\\     ", "   /++\\    ", "   _||_    ", "    ()     "}});
        if (player.hasUltimate) cards.push_back({"Жатва душ", "Мощный удар x3.2 + вампиризм 35%.", "3 ОД 2MP", YELLOW, 3, {"   \\ | /   ", "   - X -   ", "   / | \\   ", "  ( === )  "}});
    } else if (player.hClass == HeroClass::Legionnaire) {
        float lApMult = (player.classPassive == 3) ? 0.50f : 1.0f;
        cards.push_back({"Удар гладиусом", "Наносит " + to_string(atc1Dmg) + " физ. урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        string dartTag = ctx.dartUsed ? "ИСП." : (to_string(apCost(1, lApMult)) + " ОД");
        cards.push_back({"Бросок дротика", "Удар (" + to_string(effDmg) + ") и +20% уклонения на ход (1 раз за бой).", dartTag, CYAN, 5, {"     ^     ", "     |     ", "     |     ", "     v     "}});
        cards.push_back({"Стена щитов", "Блокирует 50% входящего урона врага на ход.", to_string(apCost(1, lApMult)) + " ОД", YELLOW, 2, {"  .-----.  ", "  |[+++]|  ", "  \\     /  ", "   '---'   "}});
        if (player.hasUltimate) cards.push_back({"Натиск когорты", "Сокрушающий удар x3.2 + блок 50%.", to_string(apCost(3, lApMult)) + " ОД", YELLOW, 3, {"   | | |   ", "  [=====]  ", "   | | |   ", "   v v v   "}});
    } else {
        int distAp = (player.classPassive == 3) ? 1 : 2;
        cards.push_back({"Выстрел из лука", "Быстрый выстрел на " + to_string(atc1Dmg) + " урона.", "1 ОД", RED, 1, {"     |     ", "    -+-    ", "     |     ", "     v     "}});
        cards.push_back({"Прицельный выстрел", "Дальний выстрел x1.9 (" + to_string((int)std::round(effDmg * 1.9f)) + " урона).", to_string(distAp) + " ОД", CYAN, 2, {"    .-.    ", "   ( + )   ", "    '-'    ", "     |     "}});
        if (player.hasUltimate) cards.push_back({"Град стрел", "Шквал стрел x3.5 (" + to_string((int)std::round(effDmg * 3.5f)) + " урона).", "3 ОД", YELLOW, 3, {"   | | |   ", "   | | |   ", "   v v v   ", "   * * *   "}});
    }
    cards.push_back({"Завершить ход", "Передать ход врагу (сохранить остаток ОД/маны).", "0 ОД", YELLOW, 6, {"    -->    ", "   [>>>]   ", "    -->    ", "           "}});
    return cards;
}

bool executeClassSkill(Hero& player, Enemy& enemy, BattleContext& ctx, int code, string& log, string& pop) {
    auto calcDmg = [&](float mult, int flatBonus, bool& isCrit) {
        int totalCrit = player.baseCrit + ctx.critChance;
        isCrit = (totalCrit > 0) && ((rand() % 100) < totalCrit);
        float d = std::round(player.dmg * ctx.dmgBuffMult * mult * (isCrit ? 1.5f : 1.0f)) + flatBonus;
        return std::max(1.0f, d);
    };
    auto checkDodge = [&](bool isMagicSpell) {
        if (isMagicSpell && player.hClass == HeroClass::Mage) return false; // Заклинания мага имеют 100% попадания
        int effDodge = std::max(0, enemy.dodgeChance - player.baseAccuracy);
        if (effDodge > 0 && (rand() % 100) < effDodge) {
            pop = "УКЛОНЕНИЕ!"; log = YELLOW + enemy.name + " ловко уклонился от удара!" + RESET;
            return true;
        }
        return false;
    };
    auto apCost = [&](int base, float mult) {
        return std::max(1, (int)std::round(base * mult));
    };

           if (code == 1) {
        if (player.ap < 1) { log = RED + "Нужно 1 ОД!" + RESET; return false; }
        player.ap -= 1;

        if (checkDodge(false)) return true;

        int atc1Bonus = (player.generalPassive == 3 ? 10 : 0)
                      + (player.hClass == HeroClass::Warrior && player.classPassive == 1 ? 5 : 0)
                      + (player.hClass == HeroClass::Mage && player.classPassive == 4 ? 50 : 0);
        int flat = (player.hClass == HeroClass::Legionnaire && player.classPassive == 1) ? 1 : 0;

        bool crit = false;
        float d = calcDmg(1.0f + atc1Bonus / 100.0f, flat, crit);
        enemy.hp -= d;

        if (player.hClass == HeroClass::DarkKnight) {
            float vampPct = (player.classPassive == 1) ? 0.20f : 0.10f;
            player.hp = std::min(player.maxHp, player.hp + std::max(1.0f, std::round(d * vampPct)));
        }

        pop = (crit ? "CRIT -" : "-") + to_string((int)d) + "!";
        log = "Атака! Нанесено " + YELLOW + to_string((int)d) + RESET + " урона.";
        return true;
    }


    if (code == 5 && player.hClass == HeroClass::DarkKnight) {
        if (player.ap < 2) { log = RED + "Нужно 2 ОД!" + RESET; return false; }
        player.ap -= 2; ctx.dmgBuffMult += 0.10f; ctx.critChance += 5;
        log = RED + BOLD + "Тёмный клинок! Урон +10%, шанс крита +5%." + RESET;
        return false;
    }
    if (code == 5 && player.hClass == HeroClass::Legionnaire) {
        if (ctx.dartUsed) { log = YELLOW + "Дротик уже использован в этом бою!" + RESET; return false; }
        int reqAp = (player.classPassive == 3) ? apCost(1, 0.50f) : 1;
        if (player.ap < reqAp) { log = RED + "Нужно " + to_string(reqAp) + " ОД!" + RESET; return false; }
        player.ap -= reqAp; ctx.dartUsed = true; ctx.tempDodgeBonus += 20;
        if (checkDodge(false)) return true;
        bool crit = false; float d = calcDmg(1.0f, 0, crit); enemy.hp -= d;
        pop = "БРОСОК -" + to_string((int)d) + "!";
        log = CYAN + BOLD + "Бросок дротика! Урон " + to_string((int)d) + " и +20% уклонения на ход!" + RESET;
        return true;
    }

    int baseAp = (code == 3) ? 3 : ((code == 2 && (player.hClass == HeroClass::DarkKnight || player.hClass == HeroClass::Legionnaire)) ? 1 : 2);
    float apMult = 1.0f;
    if (player.hClass == HeroClass::Mage && player.classPassive == 2) apMult = 0.80f;
    if (player.hClass == HeroClass::Legionnaire && player.classPassive == 3) apMult = 0.50f;
    if (player.hClass == HeroClass::Marksman && player.classPassive == 3 && code == 2) apMult = 0.50f;

    int reqAp = apCost(baseAp, apMult);
    int reqMp = (player.hClass == HeroClass::Mage) ? (code == 3 ? 4 : 2) : ((player.hClass == HeroClass::DarkKnight && code != 2) ? 2 : (player.hClass == HeroClass::DarkKnight ? 1 : 0));
    if (player.ap < reqAp) { log = RED + "Нужно " + to_string(reqAp) + " ОД!" + RESET; return false; }
    if (player.mana < reqMp) { log = BLUE + "Нужно " + to_string(reqMp) + " MP!" + RESET; return false; }
    player.ap -= reqAp; player.mana -= reqMp;

    if (code == 4) {
        float hAmt = std::round(player.maxHp * 0.6f); player.hp = std::min(player.maxHp, player.hp + hAmt);
        log = GREEN + BOLD + "Молитва жизни! Восстановлено +" + to_string((int)hAmt) + " HP!" + RESET;
        return false;
    }
    if (code == 2 && (player.hClass == HeroClass::DarkKnight || player.hClass == HeroClass::Legionnaire)) {
        ctx.shieldReduction = std::max(ctx.shieldReduction, 0.50f);
        log = CYAN + BOLD + "Защитная стойка! Входящий урон снижен на 50%." + RESET;
        return false;
    }

    bool isMagic = (player.hClass == HeroClass::Mage);
    if (checkDodge(isMagic)) return true;

    float mult = (code == 2) ? (player.hClass == HeroClass::Warrior ? 0.8f : (player.hClass == HeroClass::Rogue ? 2.0f : (player.hClass == HeroClass::Mage ? 2.3f : 1.9f)))
                             : (player.hClass == HeroClass::Warrior ? 3.0f : (player.hClass == HeroClass::Rogue ? 3.6f : (player.hClass == HeroClass::Mage ? 4.2f : (player.hClass == HeroClass::Marksman ? 3.5f : 3.2f))));
    if (isMagic && player.classPassive == 2) mult *= 0.80f;
    if (isMagic && player.classPassive == 3) mult *= 1.20f;

    bool crit = false; float d = calcDmg(mult, 0, crit); enemy.hp -= d;
    if (code == 2 && player.hClass == HeroClass::Warrior) {
        float blockVal = (player.classPassive == 3) ? 0.65f : 0.60f;
        ctx.shieldReduction = std::max(ctx.shieldReduction, blockVal);
    }
    if (code == 3 && player.hClass == HeroClass::Legionnaire) ctx.shieldReduction = std::max(ctx.shieldReduction, 0.50f);
    if (code == 3 && (player.hClass == HeroClass::Warrior || player.hClass == HeroClass::DarkKnight))
        player.hp = std::min(player.maxHp, player.hp + std::round(d * 0.35f));
    pop = (code == 3 || crit ? "CRIT -" : "-") + to_string((int)d) + "!";
    log = MAGENTA + BOLD + "Способность применена! Нанесено " + to_string((int)d) + " урона!" + RESET;
    return true;
}


int getHeroTotalDodge(const Hero& player, const BattleContext& ctx) {
    int base = (player.hClass == HeroClass::Rogue) ? 20 : 0;
    return base + player.baseDodge + ctx.tempDodgeBonus;
}

void onHeroTurnEnd(Hero& player, BattleContext& ctx) {
    ctx.shieldReduction = 0.0f;
    ctx.tempDodgeBonus = 0;
    bool canRegenMana = (player.hClass == HeroClass::Mage)
                     || (player.hClass == HeroClass::DarkKnight && player.classPassive == 4)
                     || (player.maxMana > 0 && player.hClass != HeroClass::DarkKnight);
    if (canRegenMana && player.mana < player.maxMana)
        player.mana = std::min(player.maxMana, player.mana + 1);
}


vector<string> getHeroExplorationArt(HeroClass hClass) {
    if (hClass == HeroClass::Warrior) return {
        "       .---.       ",
        "      /_____\\   /\\ ",
        "     | [===] |  || ",
        "      \\  -  /   || ",
        "    .-[=====]-._||_",
        "   /  |  +  |  \\__/",
        "  | .---. | |  | ||",
        "  | | + | |_|__| ()",
        "  | '---' /     \\  ",
        "   \\_____/ |   |   ",
        "     [==] [==]     "
    };
    if (hClass == HeroClass::Rogue) return {
        "       .___.       ",
        "      //_ _\\\\      ",
        "      |-----|      ",
        "     _\\_____/_     ",
        "    /    _    \\    ",
        "   /____/\\\\____\\   ",
        "  //  |___\\\\|  \\\\  ",
        "  V   /_____\\   V  ",
        " ()   //   \\\\   () ",
        "      ||   ||      ",
        "     _||   ||_     "
    };
    if (hClass == HeroClass::Mage) return {
        "        /\\         ",
        "       /  \\        ",
        "    __-'--'-__   _ ",
        "     | (o o) |  (*)",
        "      \\  -  /   \\|/",
        "    .-'-----'-.  | ",
        "   /  . * \\.  \\  | ",
        "  |   |  *  |  \\\\| ",
        "  |   |_____|  |\\()",
        "  |   | | | |  | | ",
        "  |___|_| |_|__| | "
    };
    if (hClass == HeroClass::DarkKnight) return {
        "      ._____.      ",
        "    0 |     |      ",
        "    \\\\|[===||      ",
        "   __\\\\ --- /      ",
        "   `.-[=====]-.    ",
        "   /   / + \\  \\    ",
        "  |   |  |  |  |   ",
        "  |   |  |  |  |   ",
        "  |___|__|__|__|   ",
        "      ||   || \\ \\  ",
        "     [==] [==] \\/  "
    };
    return {
        "       .---.       ",
        "   ^  /_____\\      ",
        "   \\\\| [===] |     ",
        "    \\\\\\  -  /      ",
        "     .-[===]_______",
        "    / |++++|  ___  ",
        "  ()| |++++| |   | ",
        "  ==| |++++| |___| ",
        "  ||| |++++|_______",
        "  |||_||  ||       ",
        "  \\/[==]  [==]     "
    };
    return {
        "       .---.       ",
        "      / ___ \\   |) ",
        "     | (o o) |  | \\",
        "      \\  -  /   | |",
        "    .-'-----'-. | |",
        "   /  | [X] |  \\| |",
        "  |   |     |   | |",
        "  |   |     |   | /",
        "  |___|_____|___|)|",
        "      ||   ||      ",
        "     _||   ||_     "
    };
}

string getGeneralPassiveName(int id) {
    if (id == 1) return "Здоровое тело";
    if (id == 2) return "Зоркий глаз";
    if (id == 3) return "Сильная рука";
    if (id == 4) return "Тренированный боец";
    return "Нет (пропущено)";
}

string getGeneralPassiveDesc(int id) {
    if (id == 1) return "+10% к макс. HP";
    if (id == 2) return "+5% к шансу критического удара (CRT)";
    if (id == 3) return "+10% к урону базовой атаки (ATC1)";
    if (id == 4) return "+2 к макс. Очкам Действия (ОД)";
    return "Без общего пассивного бонуса";
}

string getClassPassiveName(HeroClass hClass, int id) {
    if (id == 0) return "Нет (пропущено)";
    if (hClass == HeroClass::Warrior) {
        if (id == 1) return "Крепкая рука";
        if (id == 2) return "Бывший маг";
        if (id == 3) return "Мастер щита";
        return "Крепкое тело";
    }
    if (hClass == HeroClass::Rogue) {
        if (id == 1) return "Ловкость рук";
        if (id == 2) return "Вёрткий тип";
        if (id == 3) return "Карманник";
        return "Теневой маг";
    }
    if (hClass == HeroClass::Mage) {
        if (id == 1) return "Прошлое немага";
        if (id == 2) return "Поспешное чтение";
        if (id == 3) return "Стеклянная пушка";
        return "Никудышный маг";
    }
    if (hClass == HeroClass::DarkKnight) {
        if (id == 1) return "Чёрная кровь";
        if (id == 2) return "Забытая клятва";
        if (id == 3) return "Твёрдое намерение";
        return "Тяжкий груз";
    }
    if (hClass == HeroClass::Legionnaire) {
        if (id == 1) return "Выучка легиона";
        if (id == 2) return "Лагерная тренировка";
        if (id == 3) return "Память о походах";
        return "Авангард Империи";
    }
    if (id == 1) return "Глаз намётан";
    if (id == 2) return "Контуженный";
    if (id == 3) return "Стрельба от бедра";
    return "Уклонист";
}

string getClassPassiveDesc(HeroClass hClass, int id) {
    if (id == 0) return "Без классового пассивного бонуса";
    if (hClass == HeroClass::Warrior) {
        if (id == 1) return "Базовая атака (ATC1) +5% урона";
        if (id == 2) return "Открывает запас маны (MP = 40% от ОД, минимум 2 MP)";
        if (id == 3) return "Эффективность блока щитом (SHLD) +5%";
        return "Пассивная броня (ARMOR) +10%";
    }
    if (hClass == HeroClass::Rogue) {
        if (id == 1) return "+5% к меткости (МТК)";
        if (id == 2) return "+10% к уклонению (УКЛ)";
        if (id == 3) return "+10% золота с врагов и доп. находки в сундуках";
        return "Даёт ману (+40%/ОД), но -2 макс. ОД";
    }
    if (hClass == HeroClass::Mage) {
        if (id == 1) return "+4 макс. ОД, -20% макс. MP";
        if (id == 2) return "Заклинания стоят -20% ОД, но -20% урона";
        if (id == 3) return "Урон заклинаний +20%, +2 ОД, но -60% макс. HP";
        return "-80% макс. MP, +4 ОД, +40% HP, атака посохом +50%";
    }
    if (hClass == HeroClass::DarkKnight) {
        if (id == 1) return "+10% вампиризм от атак, но получаемый урон x1.5";
        if (id == 2) return "+2 макс. ОД, но -50% макс. MP";
        if (id == 3) return "+10% макс. HP, но -20% макс. ОД";
        return "+10% макс. MP, -2 ОД, открывает автореген маны";
    }
    if (hClass == HeroClass::Legionnaire) {
        if (id == 1) return "+5% МТК, +5% CRT, базовая атака +1 ОД урона/бонус";
        if (id == 2) return "+2 макс. ОД";
        if (id == 3) return "-50% стоимости ОД на классовые умения";
        return "+10% к макс. HP";
    }
    if (id == 1) return "+10% МТК, +10% CRT, но -2 макс. ОД";
    if (id == 2) return "-20% МТК, +20% ОД, +20% брони (ARMOR)";
    if (id == 3) return "-5% МТК, +5% CRT, дальний выстрел стоит -50% ОД";
    return "+20% к уклонению (УКЛ)";
}
void chooseHeroPassives(Hero& player) {
    auto pickMenu = [&](const string& title, bool isGeneral) -> int {
        int sel = 0; // 0..3 = пассивки 1..4, 4 = пропустить
        clearScreen();
        while (true) {
            cout << "\033[H\033[?25l" << endl;
            printCentered(CYAN + BOLD + "╔══════════════════════════════════════════════════════════════════════════════╗" + RESET);
            int pad = std::max(0, 78 - getVisibleLength(title));
            int lp = pad / 2, rp = pad - lp;
            printCentered(CYAN + BOLD + "║" + string(lp, ' ') + YELLOW + title + CYAN + string(rp, ' ') + "║" + RESET);
            printCentered(CYAN + BOLD + "╚══════════════════════════════════════════════════════════════════════════════╝" + RESET);
            cout << endl;

            printCentered("┌──────────────────────────────────────────────────────────────────────────────┐");
            for (int i = 0; i < 5; i++) {
                int id = (i < 4) ? (i + 1) : 0;
                string name = (i == 4) ? "Пропустить" : (isGeneral ? getGeneralPassiveName(id) : getClassPassiveName(player.hClass, id));
                string desc = (i == 4) ? "Продолжить без выбора" : (isGeneral ? getGeneralPassiveDesc(id) : getClassPassiveDesc(player.hClass, id));
                string label = to_string(i + 1) + ". " + name + " — " + desc;
                string row = (i == sel) ? ("│ " + GREEN + BOLD + "► [ " + label + " ]" + RESET) : ("│     " + label);
                int rPad = std::max(0, 78 - getVisibleLength(row) - 1);
                printCentered(row + string(rPad, ' ') + "│");
            }
            printCentered("└──────────────────────────────────────────────────────────────────────────────┘");
            cout << endl;
            printCentered(YELLOW + "Управление: [↑/↓] или [1-5] — выбор, [Enter] — подтвердить" + RESET);

            MenuKey k = readMenuKey();
            if (k == MenuKey::Up)   sel = (sel + 4) % 5;
            else if (k == MenuKey::Down) sel = (sel + 1) % 5;
            else if (k == MenuKey::Key1) { sel = 0; k = MenuKey::Enter; }
            else if (k == MenuKey::Key2) { sel = 1; k = MenuKey::Enter; }
            else if (k == MenuKey::Key3) { sel = 2; k = MenuKey::Enter; }
            else if (k == MenuKey::Key4) { sel = 3; k = MenuKey::Enter; }
            else if (k == MenuKey::Key5) { sel = 4; k = MenuKey::Enter; }
            if (k == MenuKey::Enter) { cout << "\033[?25h"; return (sel < 4) ? (sel + 1) : 0; }
        }
    };

    player.generalPassive = pickMenu("ВЫБЕРИТЕ ОБЩЕЕ ПАССИВНОЕ УМЕНИЕ", true);
    player.classPassive   = pickMenu("ВЫБЕРИТЕ КЛАССОВОЕ ПАССИВНОЕ УМЕНИЕ", false);

    // 1. Применяем общие пассивные статы
    if (player.generalPassive == 1) player.maxHp = std::max(1.0f, std::round(player.maxHp * 1.10f));
    else if (player.generalPassive == 2) player.baseCrit += 5;
    else if (player.generalPassive == 4) player.maxAp += 2;

    // 2. Применяем классовые пассивные статы
    if (player.hClass == HeroClass::Warrior) {
        if (player.classPassive == 2) player.maxMana = std::max(2, (int)std::round(player.maxAp * 0.40f));
        else if (player.classPassive == 4) player.baseArmor += 0.10f;
    } else if (player.hClass == HeroClass::Rogue) {
        if (player.classPassive == 1) player.baseAccuracy += 5;
        else if (player.classPassive == 2) player.baseDodge += 10;
        else if (player.classPassive == 4) { player.maxAp = std::max(1, player.maxAp - 2); player.maxMana = std::max(2, (int)std::round(player.maxAp * 0.40f)); }
    } else if (player.hClass == HeroClass::Mage) {
        if (player.classPassive == 1) { player.maxAp += 4; player.maxMana = std::max(1, (int)std::round(player.maxMana * 0.80f)); }
        else if (player.classPassive == 3) { player.maxHp = std::max(1.0f, std::round(player.maxHp * 0.40f)); player.maxAp += 2; }
        else if (player.classPassive == 4) { player.maxMana = std::max(1, (int)std::round(player.maxMana * 0.20f)); player.maxAp += 4; player.maxHp = std::round(player.maxHp * 1.40f); }
    } else if (player.hClass == HeroClass::DarkKnight) {
        if (player.classPassive == 2) { player.maxAp += 2; player.maxMana = std::max(1, (int)std::round(player.maxMana * 0.50f)); }
        else if (player.classPassive == 3) { player.maxHp = std::round(player.maxHp * 1.10f); player.maxAp = std::max(1, (int)std::round(player.maxAp * 0.80f)); }
        else if (player.classPassive == 4) { player.maxMana = std::max(1, (int)std::round(player.maxMana * 1.10f)); player.maxAp = std::max(1, player.maxAp - 2); }
    } else if (player.hClass == HeroClass::Legionnaire) {
        if (player.classPassive == 1) { player.baseAccuracy += 5; player.baseCrit += 5; }
        else if (player.classPassive == 2) { player.maxAp += 2; }
        else if (player.classPassive == 4) { player.maxHp = std::round(player.maxHp * 1.10f); }
    } else if (player.hClass == HeroClass::Marksman) {
        if (player.classPassive == 1) { player.baseAccuracy += 10; player.baseCrit += 10; player.maxAp = std::max(1, player.maxAp - 2); }
        else if (player.classPassive == 2) { player.baseAccuracy -= 20; player.maxAp = std::max(1, (int)std::round(player.maxAp * 1.20f)); player.baseArmor += 0.20f; }
        else if (player.classPassive == 3) { player.baseAccuracy -= 5; player.baseCrit += 5; }
        else if (player.classPassive == 4) { player.baseDodge += 20; }
    }

    player.hp = player.maxHp;
    player.ap = player.maxAp;
    player.mana = player.maxMana;
}






/* Пример оружия, если всё-таки решу его добавить. Была попытка, но слишком меного пришлось переписывать и я запутался с кодом. Так же, по-моему мнению, а я могу ошибаться - усложняет игру.


    // 1. МОЛОТ КУЗНЕЦА (эталон двуручного оружия с разбросом урона и сильным ударом)
    if (id == 1) {
        return {
            1, "Молот Кузнеца", WeaponHand::TwoHanded,
            12, 14, // Урон: 12-14
            2,      // ОД: 2 (обычный удар)
            4,      // ОД: 4 (сильный удар)
            1.85f,  // Множитель сильного удара
            0.0f,   // Блок щитом (0% для оружия)
            30,     // Цена продажи: 30g
            {
                " .____. ",
                " |____| ",
                "   ||   ",
                "   ||   ",
                "   ||   ",
                "   ()   "
            }
        };
    }
*/