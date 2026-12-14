#include "ClassManager.h"
#include "../UI.h"
#include "../Localization.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <cstdlib>

using namespace std;

string getClassName(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return tr("class_warrior");
    if (hClass == HeroClass::Rogue)       return tr("class_rogue");
    if (hClass == HeroClass::Mage)        return tr("class_mage");
    if (hClass == HeroClass::DarkKnight)  return tr("class_darkknight");
    if (hClass == HeroClass::Legionnaire) return tr("class_legionnaire");
    return tr("class_marksman");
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
    if (hClass == HeroClass::Warrior)     return tr("relic_warrior");
    if (hClass == HeroClass::Rogue)       return tr("relic_rogue");
    if (hClass == HeroClass::Mage)        return tr("relic_mage");
    if (hClass == HeroClass::DarkKnight)  return tr("relic_darkknight");
    if (hClass == HeroClass::Legionnaire) return tr("relic_legionnaire");
    return tr("relic_marksman");
}

bool classUsesMana(HeroClass hClass) {
    return hClass == HeroClass::Mage || hClass == HeroClass::DarkKnight;
}

void chooseHeroClass(Hero& player) {
    int selected = 0; // 0..5
    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l" << endl;
        string cHdr = tr("class_choose_header");
        int cPad = std::max(0, 78 - getVisibleLength(cHdr));
        printCentered(CYAN + BOLD + "╔══════════════════════════════════════════════════════════════════════════════╗" + RESET);
        printCentered(CYAN + BOLD + "║" + string(cPad / 2, ' ') + cHdr + string(cPad - cPad / 2, ' ') + "║" + RESET);
        printCentered(CYAN + BOLD + "╚══════════════════════════════════════════════════════════════════════════════╝" + RESET);
        cout << endl;

        vector<string> colors = { GREEN, CYAN, MAGENTA, RED, YELLOW, BLUE };
        printCentered("┌──────────────────────────────────────────────────────────────────────────────┐");
        for (int i = 0; i < 6; i++) {
            string idxStr = to_string(i + 1);
            string left = (selected == i)
                ? (colors[i] + BOLD + tr("class_row_" + idxStr + "_act"))
                : tr("class_row_" + idxStr + "_idle");
            printCentered(left + tr("class_row_" + idxStr + "_desc") + RESET);
        }
        printCentered("└──────────────────────────────────────────────────────────────────────────────┘");
        cout << endl;
        printCentered(YELLOW + tr("class_choose_controls") + RESET);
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
    if (hClass == HeroClass::Legionnaire) return {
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
    string apLbl = tr("ap_short");

    if (player.hClass == HeroClass::Warrior) {
        int shldBonus = (player.classPassive == 3) ? 65 : 60;
        cards.push_back({tr("sk_war_1_name"), trFmt("sk_war_1_desc", {to_string(atc1Dmg)}), "1 " + apLbl, RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({tr("sk_war_2_name"), trFmt("sk_war_2_desc", {to_string((int)std::round(effDmg * 0.8f)), to_string(shldBonus)}), "2 " + apLbl, CYAN, 2, {"  .-----.  ", "  | [+] |  ", "  \\     /  ", "   '---'   "}});
        if (player.hasUltimate) cards.push_back({tr("sk_war_3_name"), tr("sk_war_3_desc"), "3 " + apLbl, YELLOW, 3, {"   \\ | /   ", "   - * -   ", "   / | \\   ", "  ( === )  "}});
    } else if (player.hClass == HeroClass::Rogue) {
        cards.push_back({tr("sk_rog_1_name"), trFmt("sk_rog_1_desc", {to_string(atc1Dmg)}), "1 " + apLbl, RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({tr("sk_rog_2_name"), trFmt("sk_rog_2_desc", {to_string(effDmg * 2)}), "2 " + apLbl, MAGENTA, 2, {"    /\\     ", "   /  \\    ", "   \\  /    ", "    \\/     "}});
        if (player.hasUltimate) cards.push_back({tr("sk_rog_3_name"), trFmt("sk_rog_3_desc", {to_string((int)std::round(effDmg * 3.6f))}), "3 " + apLbl, YELLOW, 3, {"  \\  |  /  ", "   --X--   ", "  /  |  \\  ", "  *  *  *  "}});
    } else if (player.hClass == HeroClass::Mage) {
        float mApMult  = (player.classPassive == 2) ? 0.80f : 1.0f;
        float mDmgMult = (player.classPassive == 2) ? 0.80f : ((player.classPassive == 3) ? 1.20f : 1.0f);
        int fbAp = apCost(2, mApMult), metAp = apCost(3, mApMult), healAp = apCost(2, mApMult);
        cards.push_back({tr("sk_mag_1_name"), trFmt("sk_mag_1_desc", {to_string(atc1Dmg)}), "1 " + apLbl, RED, 1, {"    (*)    ", "    \\|/    ", "     |     ", "     |     "}});
        cards.push_back({tr("sk_mag_2_name"), trFmt("sk_mag_2_desc", {to_string((int)std::round(effDmg * 2.3f * mDmgMult))}), to_string(fbAp) + apLbl + " 2MP", RED, 2, {"    ( )    ", "   ( * )   ", "    `~'    ", "           "}});
        if (player.hasUltimate) cards.push_back({tr("sk_mag_3_name"), trFmt("sk_mag_3_desc", {to_string((int)std::round(effDmg * 4.2f * mDmgMult))}), to_string(metAp) + apLbl + " 4MP", MAGENTA, 3, {"   * . *   ", "  . * * .  ", "   v v v   ", "           "}});
        if (player.hasHealSpell) cards.push_back({tr("sk_mag_4_name"), tr("sk_mag_4_desc"), to_string(healAp) + apLbl + " 2MP", GREEN, 4, {"    .+.    ", "   ( + )   ", "    '|'    ", "           "}});
    } else if (player.hClass == HeroClass::DarkKnight) {
        cards.push_back({tr("sk_dk_1_name"), trFmt("sk_dk_1_desc", {to_string(atc1Dmg)}), "1 " + apLbl, RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        cards.push_back({tr("sk_dk_2_name"), tr("sk_dk_2_desc"), "1 " + apLbl + " 1MP", MAGENTA, 2, {"  .-----.  ", "  | [#] |  ", "  \\     /  ", "   '---'   "}});
        cards.push_back({tr("sk_dk_5_name"), tr("sk_dk_5_desc"), "2 " + apLbl, RED, 5, {"    /\\     ", "   /++\\    ", "   _||_    ", "    ()     "}});
        if (player.hasUltimate) cards.push_back({tr("sk_dk_3_name"), tr("sk_dk_3_desc"), "3 " + apLbl + " 2MP", YELLOW, 3, {"   \\ | /   ", "   - X -   ", "   / | \\   ", "  ( === )  "}});
    } else if (player.hClass == HeroClass::Legionnaire) {
        float lApMult = (player.classPassive == 3) ? 0.50f : 1.0f;
        cards.push_back({tr("sk_leg_1_name"), trFmt("sk_leg_1_desc", {to_string(atc1Dmg)}), "1 " + apLbl, RED, 1, {"     /     ", "    /      ", "   /       ", "  +        "}});
        string dartTag = ctx.dartUsed ? tr("used_tag") : (to_string(apCost(1, lApMult)) + " " + apLbl);
        cards.push_back({tr("sk_leg_5_name"), trFmt("sk_leg_5_desc", {to_string(effDmg)}), dartTag, CYAN, 5, {"     ^     ", "     |     ", "     |     ", "     v     "}});
        cards.push_back({tr("sk_leg_2_name"), tr("sk_leg_2_desc"), to_string(apCost(1, lApMult)) + " " + apLbl, YELLOW, 2, {"  .-----.  ", "  |[+++]|  ", "  \\     /  ", "   '---'   "}});
        if (player.hasUltimate) cards.push_back({tr("sk_leg_3_name"), tr("sk_leg_3_desc"), to_string(apCost(3, lApMult)) + " " + apLbl, YELLOW, 3, {"   | | |   ", "  [=====]  ", "   | | |   ", "   v v v   "}});
    } else {
        int distAp = (player.classPassive == 3) ? 1 : 2;
        cards.push_back({tr("sk_mrk_1_name"), trFmt("sk_mrk_1_desc", {to_string(atc1Dmg)}), "1 " + apLbl, RED, 1, {"     |     ", "    -+-    ", "     |     ", "     v     "}});
        cards.push_back({tr("sk_mrk_2_name"), trFmt("sk_mrk_2_desc", {to_string((int)std::round(effDmg * 1.9f))}), to_string(distAp) + " " + apLbl, CYAN, 2, {"    .-.    ", "   ( + )   ", "    '-'    ", "     |     "}});
        if (player.hasUltimate) cards.push_back({tr("sk_mrk_3_name"), trFmt("sk_mrk_3_desc", {to_string((int)std::round(effDmg * 3.5f))}), "3 " + apLbl, YELLOW, 3, {"   | | |   ", "   | | |   ", "   v v v   ", "   * * *   "}});
    }
    cards.push_back({tr("sk_end_turn_name"), tr("sk_end_turn_desc"), "0 " + apLbl, YELLOW, 6, {"    -->    ", "   [>>>]   ", "    -->    ", "           "}});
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
        if (isMagicSpell && player.hClass == HeroClass::Mage) return false;
        int effDodge = std::max(0, enemy.dodgeChance - player.baseAccuracy);
        if (effDodge > 0 && (rand() % 100) < effDodge) {
            pop = tr("dodge_pop");
            log = YELLOW + trFmt("log_enemy_dodged", {enemy.name}) + RESET;
            return true;
        }
        return false;
    };
    auto apCost = [&](int base, float mult) {
        return std::max(1, (int)std::round(base * mult));
    };

    if (code == 1) {
        if (player.ap < 1) { log = RED + tr("log_need_1_ap") + RESET; return false; }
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
        log = trFmt("log_attack_hit", {YELLOW + to_string((int)d) + RESET});
        return true;
    }

    if (code == 5 && player.hClass == HeroClass::DarkKnight) {
        if (player.ap < 2) { log = RED + tr("log_need_2_ap") + RESET; return false; }
        player.ap -= 2; ctx.dmgBuffMult += 0.10f; ctx.critChance += 5;
        log = RED + BOLD + tr("log_dark_blade") + RESET;
        return false;
    }
    if (code == 5 && player.hClass == HeroClass::Legionnaire) {
        if (ctx.dartUsed) { log = YELLOW + tr("log_dart_used") + RESET; return false; }
        int reqAp = (player.classPassive == 3) ? apCost(1, 0.50f) : 1;
        if (player.ap < reqAp) { log = RED + trFmt("log_need_n_ap", {to_string(reqAp)}) + RESET; return false; }
        player.ap -= reqAp; ctx.dartUsed = true; ctx.tempDodgeBonus += 20;
        if (checkDodge(false)) return true;
        bool crit = false; float d = calcDmg(1.0f, 0, crit); enemy.hp -= d;
        pop = tr("throw_pop") + to_string((int)d) + "!";
        log = CYAN + BOLD + trFmt("log_dart_hit", {to_string((int)d)}) + RESET;
        return true;
    }

    int baseAp = (code == 3) ? 3 : ((code == 2 && (player.hClass == HeroClass::DarkKnight || player.hClass == HeroClass::Legionnaire)) ? 1 : 2);
    float apMult = 1.0f;
    if (player.hClass == HeroClass::Mage && player.classPassive == 2) apMult = 0.80f;
    if (player.hClass == HeroClass::Legionnaire && player.classPassive == 3) apMult = 0.50f;
    if (player.hClass == HeroClass::Marksman && player.classPassive == 3 && code == 2) apMult = 0.50f;

    int reqAp = apCost(baseAp, apMult);
    int reqMp = (player.hClass == HeroClass::Mage) ? (code == 3 ? 4 : 2) : ((player.hClass == HeroClass::DarkKnight && code != 2) ? 2 : (player.hClass == HeroClass::DarkKnight ? 1 : 0));
    if (player.ap < reqAp) { log = RED + trFmt("log_need_n_ap", {to_string(reqAp)}) + RESET; return false; }
    if (player.mana < reqMp) { log = BLUE + trFmt("log_need_n_mp", {to_string(reqMp)}) + RESET; return false; }
    player.ap -= reqAp; player.mana -= reqMp;

    if (code == 4) {
        float hAmt = std::round(player.maxHp * 0.6f); player.hp = std::min(player.maxHp, player.hp + hAmt);
        log = GREEN + BOLD + trFmt("log_life_prayer", {to_string((int)hAmt)}) + RESET;
        return false;
    }
    if (code == 2 && (player.hClass == HeroClass::DarkKnight || player.hClass == HeroClass::Legionnaire)) {
        ctx.shieldReduction = std::max(ctx.shieldReduction, 0.50f);
        log = CYAN + BOLD + tr("log_def_stance") + RESET;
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
    log = MAGENTA + BOLD + trFmt("log_skill_hit", {to_string((int)d)}) + RESET;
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
    if (hClass == HeroClass::Legionnaire) return {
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
    if (id >= 1 && id <= 4) return tr("gen_pas_" + to_string(id) + "_name");
    return tr("passive_none_name");
}

string getGeneralPassiveDesc(int id) {
    if (id >= 1 && id <= 4) return tr("gen_pas_" + to_string(id) + "_desc");
    return tr("passive_gen_none_desc");
}

static string getClassPrefix(HeroClass hClass) {
    if (hClass == HeroClass::Warrior)     return "war";
    if (hClass == HeroClass::Rogue)       return "rog";
    if (hClass == HeroClass::Mage)        return "mag";
    if (hClass == HeroClass::DarkKnight)  return "dk";
    if (hClass == HeroClass::Legionnaire) return "leg";
    return "mrk";
}

string getClassPassiveName(HeroClass hClass, int id) {
    if (id < 1 || id > 4) return tr("passive_none_name");
    return tr(getClassPrefix(hClass) + "_pas_" + to_string(id) + "_name");
}

string getClassPassiveDesc(HeroClass hClass, int id) {
    if (id < 1 || id > 4) return tr("passive_cls_none_desc");
    return tr(getClassPrefix(hClass) + "_pas_" + to_string(id) + "_desc");
}

void chooseHeroPassives(Hero& player) {
    auto pickMenu = [&](const string& title, bool isGeneral) -> int {
        int sel = 0;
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
                string name = (i == 4) ? tr("passive_skip_name") : (isGeneral ? getGeneralPassiveName(id) : getClassPassiveName(player.hClass, id));
                string desc = (i == 4) ? tr("passive_skip_desc") : (isGeneral ? getGeneralPassiveDesc(id) : getClassPassiveDesc(player.hClass, id));
                string label = to_string(i + 1) + ". " + name + " — " + desc;
                string row = (i == sel) ? ("│ " + GREEN + BOLD + "► [ " + label + " ]" + RESET) : ("│     " + label);
                int rPad = std::max(0, 78 - getVisibleLength(row) - 1);
                printCentered(row + string(rPad, ' ') + "│");
            }
            printCentered("└──────────────────────────────────────────────────────────────────────────────┘");
            cout << endl;
            printCentered(YELLOW + tr("passive_controls") + RESET);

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

    player.generalPassive = pickMenu(tr("passive_gen_header"), true);
    player.classPassive   = pickMenu(tr("passive_cls_header"), false);

    if (player.generalPassive == 1) player.maxHp = std::max(1.0f, std::round(player.maxHp * 1.10f));
    else if (player.generalPassive == 2) player.baseCrit += 5;
    else if (player.generalPassive == 4) player.maxAp += 2;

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
