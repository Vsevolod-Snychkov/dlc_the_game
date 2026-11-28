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
    return "Легионер";
}

string getClassColor(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return GREEN;
    if (hClass == HeroClass::Rogue)       return CYAN;
    if (hClass == HeroClass::Mage)        return MAGENTA;
    if (hClass == HeroClass::DarkKnight)  return RED;
    return YELLOW;
}

string getClassRelicName(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return "Клинок Берсерка (Навык: Вихрь стали)";
    if (hClass == HeroClass::Rogue)       return "Теневой кинжал (Навык: Танец теней)";
    if (hClass == HeroClass::Mage)        return "Древний гримуар (Навык: Метеоритный дождь)";
    if (hClass == HeroClass::DarkKnight)  return "Проклятый цвайхандер (Навык: Жатва душ)";
    return "Штандарт Легиона (Навык: Натиск когорты)";
}

bool classUsesMana(HeroClass hClass) {
    return hClass == HeroClass::Mage || hClass == HeroClass::DarkKnight;
}



void chooseHeroClass(Hero& player) {
    int selected = 0; // 0..4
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
            (selected == 4 ? YELLOW + BOLD + "► [ 5. ЛЕГИОНЕР ]      " : "    5. Легионер        ") + "15 HP | 3 урон | 3 ОД — Дротик и стена щитов" + RESET
        };

        printCentered("┌──────────────────────────────────────────────────────────────────────────────┐");
        for (const string& l : lines) printCentered(l);
        printCentered("└──────────────────────────────────────────────────────────────────────────────┘");
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-5] — выбор, [Enter] — подтвердить" + RESET);
        MenuKey key = readMenuKey();
        if (key == MenuKey::Up)        selected = (selected + 4) % 5;
        else if (key == MenuKey::Down) selected = (selected + 1) % 5;
        else if (key == MenuKey::Key1) { selected = 0; key = MenuKey::Enter; }
        else if (key == MenuKey::Key2) { selected = 1; key = MenuKey::Enter; }
        else if (key == MenuKey::Key3) { selected = 2; key = MenuKey::Enter; }
        else if (key == MenuKey::Key4) { selected = 3; key = MenuKey::Enter; }
        else if (key == MenuKey::Key5) { selected = 4; key = MenuKey::Enter; }

        if (key == MenuKey::Enter) {
            cout << "\033[?25h";
            if (selected == 0) {
                player.hClass = HeroClass::Warrior;
                player.maxHp = player.hp = 16; player.dmg = 4; player.maxAp = player.ap = 3;
            } else if (selected == 1) {
                player.hClass = HeroClass::Rogue;
                player.maxHp = player.hp = 12; player.dmg = 4; player.maxAp = player.ap = 4; player.lockpicks += 1;
            } else if (selected == 2) {
                player.hClass = HeroClass::Mage;
                player.maxHp = player.hp = 10; player.dmg = 3; player.maxAp = player.ap = 3;
                player.maxMana = player.mana = 6;
            } else if (selected == 3) {
                player.hClass = HeroClass::DarkKnight;
                player.maxHp = player.hp = 14; player.dmg = 4; player.maxAp = player.ap = 3;
                player.maxMana = player.mana = 4;
            } else {
                player.hClass = HeroClass::Legionnaire;
                player.maxHp = player.hp = 15; player.dmg = 3; player.maxAp = player.ap = 3;
            }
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
}
vector<SkillCard> getClassSkillCards(const Hero& player, const BattleContext& ctx) {
    vector<SkillCard> cards;
    int effDmg = (int)std::round(player.dmg * ctx.dmgBuffMult);

    if (player.hClass == HeroClass::Warrior) {
        cards.push_back({"Быстрый удар", "Наносит " + to_string(effDmg) + " физ. урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({"Глухая оборона", "Удар (" + to_string((int)std::round(effDmg * 0.8f)) + ") + блок щитом (-60% урона врага).", "2 ОД", CYAN, 2, {"  .-----.  ", "  | [+] |  ", "  \\     /  ", "   '---'   "}});
        if (player.hasUltimate) cards.push_back({"Вихрь стали", "Урон x3 + вампиризм 30% от нанесённого.", "3 ОД", YELLOW, 3, {"   \\ | /   ", "   - * -   ", "   / | \\   ", "  ( === )  "}});
    } else if (player.hClass == HeroClass::Rogue) {
        cards.push_back({"Быстрый удар", "Выпад клинком на " + to_string(effDmg) + " урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({"Удар в спину", "Критический удар x2 (" + to_string(effDmg * 2) + " урона).", "2 ОД", MAGENTA, 2, {"    /\\     ", "   /  \\    ", "   \\  /    ", "    \\/     "}});
        if (player.hasUltimate) cards.push_back({"Танец теней", "Шквал клинков x3.6 (" + to_string((int)std::round(effDmg * 3.6f)) + " урона).", "3 ОД", YELLOW, 3, {"  \\  |  /  ", "   --X--   ", "  /  |  \\  ", "  *  *  *  "}});
    } else if (player.hClass == HeroClass::Mage) {
        cards.push_back({"Удар посохом", "Базовая атака на " + to_string(effDmg) + " урона.", "1 ОД", RED, 1, {"    (*)    ", "    \\|/    ", "     |     ", "     |     "}});
        cards.push_back({"Огненный шар", "Магия x2.3 (" + to_string((int)std::round(effDmg * 2.3f)) + " урона).", "2ОД 2MP", RED, 2, {"    ( )    ", "   ( * )   ", "    `~'    ", "           "}});
        if (player.hasUltimate) cards.push_back({"Метеоритный дождь", "Мощная магия x4.2 (" + to_string((int)std::round(effDmg * 4.2f)) + " урона).", "3ОД 4MP", MAGENTA, 3, {"   * . *   ", "  . * * .  ", "   v v v   ", "           "}});
        if (player.hasHealSpell) cards.push_back({"Молитва жизни", "Восстанавливает +60% макс. HP.", "2ОД 2MP", GREEN, 4, {"    .+.    ", "   ( + )   ", "    '|'    ", "           "}});
    } else if (player.hClass == HeroClass::DarkKnight) {
        cards.push_back({"Тёмный выпад", "Удар (" + to_string(effDmg) + ") + вампиризм 10% от урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({"Тёмный щит", "Поглощает 50% урона врага на этот ход.", "1 ОД 1MP", MAGENTA, 2, {"  .-----.  ", "  | [#] |  ", "  \\     /  ", "   '---'   "}});
        cards.push_back({"Тёмный клинок", "+10% урона и +5% шанса крита до конца боя.", "2 ОД", RED, 5, {"    /\\     ", "   /++\\    ", "   _||_    ", "    ()     "}});
        if (player.hasUltimate) cards.push_back({"Жатва душ", "Мощный удар x3.2 + вампиризм 35%.", "3 ОД 2MP", YELLOW, 3, {"   \\ | /   ", "   - X -   ", "   / | \\   ", "  ( === )  "}});
    } else {
        cards.push_back({"Удар гладиусом", "Наносит " + to_string(effDmg) + " физ. урона.", "1 ОД", RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        string dartTag = ctx.dartUsed ? "ИСП." : "1 ОД";
        cards.push_back({"Бросок дротика", "Удар (" + to_string(effDmg) + ") и +20% уклонения на ход (1 раз за бой).", dartTag, CYAN, 5, {"     ^     ", "     |     ", "     |     ", "     v     "}});
        cards.push_back({"Стена щитов", "Блокирует 50% входящего урона врага на ход.", "1 ОД", YELLOW, 2, {"  .-----.  ", "  |[+++]|  ", "  \\     /  ", "   '---'   "}});
        if (player.hasUltimate) cards.push_back({"Натиск когорты", "Сокрушающий удар x3.2 + блок 50%.", "3 ОД", YELLOW, 3, {"   | | |   ", "  [=====]  ", "   | | |   ", "   v v v   "}});
    }
    cards.push_back({"Завершить ход", "Передать ход врагу (сохранить остаток ОД/маны).", "0 ОД", YELLOW, 6, {"    -->    ", "   [>>>]   ", "    -->    ", "           "}});
    return cards;
}
bool executeClassSkill(Hero& player, Enemy& enemy, BattleContext& ctx, int code, string& log, string& pop) {
    auto calcDmg = [&](float mult, bool& isCrit) {
        isCrit = (ctx.critChance > 0) && ((rand() % 100) < ctx.critChance);
        float d = std::round(player.dmg * ctx.dmgBuffMult * mult * (isCrit ? 1.5f : 1.0f));
        return std::max(1.0f, d);
    };
    auto checkDodge = [&]() {
        if (enemy.dodgeChance > 0 && (rand() % 100) < enemy.dodgeChance) {
            pop = "УКЛОНЕНИЕ!"; log = YELLOW + enemy.name + " ловко уклонился от удара!" + RESET;
            return true;
        }
        return false;
    };

    if (code == 1) {
        if (player.ap < 1) { log = RED + "Нужно 1 ОД!" + RESET; return false; }
        player.ap--;
        if (checkDodge()) return true;
        bool crit = false; float d = calcDmg(1.0f, crit); enemy.hp -= d;
        if (player.hClass == HeroClass::DarkKnight) player.hp = std::min(player.maxHp, player.hp + std::max(1.0f, std::round(d * 0.1f)));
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
        if (player.ap < 1) { log = RED + "Нужно 1 ОД!" + RESET; return false; }
        player.ap--; ctx.dartUsed = true; ctx.tempDodgeBonus += 20;
        if (checkDodge()) return true;
        bool crit = false; float d = calcDmg(1.0f, crit); enemy.hp -= d;
        pop = "БРОСОК -" + to_string((int)d) + "!";
        log = CYAN + BOLD + "Бросок дротика! Урон " + to_string((int)d) + " и +20% уклонения на ход!" + RESET;
        return true;
    }

        int reqAp = (code == 3) ? 3 : ((code == 2 && (player.hClass == HeroClass::DarkKnight || player.hClass == HeroClass::Legionnaire)) ? 1 : 2);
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
    float mult = (code == 2) ? (player.hClass == HeroClass::Warrior ? 0.8f : (player.hClass == HeroClass::Rogue ? 2.0f : 2.3f))
                             : (player.hClass == HeroClass::Warrior ? 3.0f : (player.hClass == HeroClass::Rogue ? 3.6f : (player.hClass == HeroClass::Mage ? 4.2f : 3.2f)));
    bool crit = false; float d = calcDmg(mult, crit); enemy.hp -= d;
    if (code == 2 && player.hClass == HeroClass::Warrior) ctx.shieldReduction = std::max(ctx.shieldReduction, 0.60f);
    if (code == 3 && player.hClass == HeroClass::Legionnaire) ctx.shieldReduction = std::max(ctx.shieldReduction, 0.50f);
    if (code == 3 && (player.hClass == HeroClass::Warrior || player.hClass == HeroClass::DarkKnight))
        player.hp = std::min(player.maxHp, player.hp + std::round(d * 0.35f));
    pop = (code == 3 || crit ? "CRIT -" : "-") + to_string((int)d) + "!";
    log = MAGENTA + BOLD + "Способность применена! Нанесено " + to_string((int)d) + " урона!" + RESET;
    return true;
}

int getHeroTotalDodge(const Hero& player, const BattleContext& ctx) {
    int base = (player.hClass == HeroClass::Rogue) ? 20 : 0;
    return base + ctx.tempDodgeBonus;
}

void onHeroTurnEnd(Hero& player, BattleContext& ctx) {
    ctx.shieldReduction = 0.0f;
    ctx.tempDodgeBonus = 0;
    if (classUsesMana(player.hClass) && player.mana < player.maxMana)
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
}
