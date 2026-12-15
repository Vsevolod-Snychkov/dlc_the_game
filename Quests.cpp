#include "Quests.h"
#include "GameLogic.h"
#include "UI.h"
#include "Localization.h"
#include <iostream>
#include <algorithm>
#include <cmath>
#include "classes/ClassManager.h"

using namespace std;

static const vector<string> PORTRAIT_TRADER = {
    ".-------.", "/  _   _  \\", "|  (o) (o)  |",
    "\\    ^    /", ".-'-------'-.", "/  |  [T]  |  \\"
};
static const vector<string> PORTRAIT_HEALER = {
    ".---.", "/ o o \\", "|   v   |", ".-'-----'-.", "/  | [+] |  \\"
};
static const vector<string> PORTRAIT_FENCE = {
    ".-----.", "/ /   \\ \\", "| | o o | |",
    "\\ \\_-_/ /", ".-'-----'-.", "/ |  [V]  | \\"
};
static const vector<string> PORTRAIT_RELIC = {
    "/\\", "__/  \\__", "\\  ()  /", "/__  __\\", "\\/"
};

void openTraderMonstersMenu(const Hero& player) {
    vector<string> speech = { tr("trd_mon_intro_1"), tr("trd_mon_intro_2"), tr("trd_mon_intro_3") };
    while (true) {
        vector<string> options = { tr("trd_mon_opt_1"), tr("trd_mon_opt_2"), tr("trd_mon_opt_3"), tr("trd_mon_opt_4") };
        if (player.metDeepEnemies) options.push_back(tr("trd_mon_opt_deep"));
        options.push_back(tr("trd_back"));

        int total = static_cast<int>(options.size());
        int sel = showDialog(tr("trd_mon_title"), YELLOW, PORTRAIT_TRADER, speech, options);
        if (sel == -1 || sel == total - 1) return;

        if (sel == 0) speech = { tr("trd_gob_1"), tr("trd_gob_2"), tr("trd_gob_3") };
        else if (sel == 1) speech = { tr("trd_orc_1"), tr("trd_orc_2"), tr("trd_orc_3") };
        else if (sel == 2) speech = { tr("trd_skl_1"), tr("trd_skl_2"), tr("trd_skl_3") };
        else if (sel == 3) speech = { tr("trd_ghs_1"), tr("trd_ghs_2"), tr("trd_ghs_3") };
        else if (sel == 4 && player.metDeepEnemies) speech = { tr("trd_deep_1"), tr("trd_deep_2"), tr("trd_deep_3") };
    }
}

void openTraderTalkMenu(Hero& player, vector<Room>& rooms) {
    while (true) {
        bool q1 = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate);
        bool q2 = (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);

        vector<string> topics = { tr("trd_talk_q0") };
        vector<int> codes = { 1 };
        if (q1) { topics.push_back(YELLOW + BOLD + tr("trd_talk_q1") + RESET); codes.push_back(2); }
        if (q2) { topics.push_back(YELLOW + BOLD + tr("trd_talk_q2") + RESET); codes.push_back(3); }
        topics.push_back(tr("trd_back"));
        codes.push_back(0);

        int sel = showDialog(tr("trd_talk_title"), YELLOW, PORTRAIT_TRADER, { tr("trd_talk_greet") }, topics);
        if (sel == -1 || codes[sel] == 0) return;
        if (codes[sel] == 1) openTraderMonstersMenu(player);
        else if (codes[sel] == 2) talkToTraderQuest(player, rooms);
        else if (codes[sel] == 3) talkToTraderHealerQuest(player, rooms);
    }
}

void openTraderStash(Hero& player) {
    int sel = 0, mode = 0;
    string msg = CYAN + tr("stash_hint") + RESET;
    clearScreen();

    while (true) {
        struct StashRow { string name, color; int* bag; int* box; };
        vector<StashRow> items = {
            { tr("item_hp_name"), GREEN, &player.potions, &player.stashPotions },
            { tr("item_mp_name"), BLUE, &player.manaPotions, &player.stashManaPotions },
            { tr("item_tp_name"), MAGENTA, &player.tpScrolls, &player.stashTpScrolls },
            { tr("item_bomb_name"), RED, &player.bombs, &player.stashBombs },
            { tr("item_lockpick_name"), YELLOW, &player.lockpicks, &player.stashLockpicks },
            { tr("stash_loot_name"), MAGENTA, &player.stolenGoods, &player.stashStolenGoods }
        };

        cout << "\033[H\033[?25l";
        string sTitle = tr("stash_title");
        int sPad = std::max(0, 81 - getVisibleLength(sTitle));
        printCentered(YELLOW + "//===============================================================================\\\\" + RESET);
        printCentered(YELLOW + "||" + RESET + BOLD + string(sPad / 2, ' ') + sTitle + string(sPad - sPad / 2, ' ') + RESET + YELLOW + "||" + RESET);
        printCentered(YELLOW + "\\\\===============================================================================//" + RESET);
        cout << endl;
        printCentered((mode == 0) ? (GREEN + BOLD + tr("stash_put_act") + RESET + tr("stash_take_idle"))
                                  : (tr("stash_put_idle") + CYAN + BOLD + tr("stash_take_act") + RESET));
        cout << endl;
        printCentered("┌────────────────────────────────────────────────────────────────────────┐");
        for (int i = 0; i < 6; i++) {
            string label = to_string(i + 1) + ". " + items[i].name;
            string counts = tr("stash_bag") + ": " + to_string(*items[i].bag) + " | " + tr("stash_box") + ": " + to_string(*items[i].box);
            string leftPart = (sel == i) ? ("│ " + CYAN + BOLD + "► [ " + items[i].color + label + RESET + CYAN + BOLD + " ]" + RESET)
                                         : ("│     " + items[i].color + label + RESET);
            int pad = std::max(1, 72 - getVisibleLength(leftPart) - getVisibleLength(counts) - 2);
            printCentered(leftPart + string(pad, ' ') + counts + "  │");
        }
        string backRow = (sel == 6) ? ("│ " + RED + BOLD + "► [ " + tr("stash_close") + " ]" + RESET) : ("│     " + tr("stash_close"));
        printCentered(backRow + string(std::max(0, 72 - getVisibleLength(backRow)), ' ') + "│");
        printCentered("└────────────────────────────────────────────────────────────────────────┘");
        cout << endl << "\033[J";
        printCentered(msg);
        printCentered(YELLOW + tr("stash_controls") + RESET);
        MenuKey k = readMenuKey();
        if (k == MenuKey::Up)   { sel = (sel + 6) % 7; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % 7; continue; }
        if (k == MenuKey::Left || k == MenuKey::Right) { mode ^= 1; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }
        if (k >= MenuKey::Key1 && k <= MenuKey::Key6) sel = static_cast<int>(k) - static_cast<int>(MenuKey::Key1);
        else if (k != MenuKey::Enter) continue;
        if (sel == 6) { cout << "\033[?25h"; return; }

        if (mode == 0) {
            if (*items[sel].bag <= 0) msg = RED + tr("stash_no_bag") + RESET;
            else { (*items[sel].bag)--; (*items[sel].box)++; msg = GREEN + trFmt("stash_put_ok", {items[sel].name}) + RESET; }
        } else {
            if (*items[sel].box <= 0) msg = RED + tr("stash_no_box") + RESET;
            else { (*items[sel].box)--; (*items[sel].bag)++; msg = CYAN + trFmt("stash_take_ok", {items[sel].name}) + RESET; }
        }
    }
}

void interactWithTrader(Hero& player, vector<Room>& rooms) {
    while (true) {
        bool hasQuest = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate)
                     || (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);
        string talkLabel = hasQuest ? (YELLOW + BOLD + tr("trd_opt_talk_q") + RESET) : tr("trd_opt_talk");
        int sel = showDialog(
            tr("trd_shop_title"), YELLOW, PORTRAIT_TRADER,
            { tr("trd_shop_greet_1"), tr("trd_shop_greet_2") },
            { GREEN + tr("trd_opt_trade") + RESET, talkLabel, CYAN + tr("trd_opt_stash") + RESET, RED + tr("trd_opt_leave") + RESET }
        );
        if (sel == -1 || sel == 3) return;
        if (sel == 0) openTrader(player);
        else if (sel == 1) openTraderTalkMenu(player, rooms);
        else if (sel == 2) openTraderStash(player);
    }
}

void talkToTraderQuest(Hero& player, vector<Room>& rooms) {
    string relicName = getClassRelicName(player.hClass);
    int rIdx = player.relicRoomIndex;
    if (rIdx < 0 || rIdx >= static_cast<int>(rooms.size())) rIdx = static_cast<int>(rooms.size()) - 1;

    int act = showDialog(
        tr("q_rel_title"), YELLOW, PORTRAIT_TRADER,
        { tr("q_rel_1"), trFmt("q_rel_2", {rooms[1].title}), tr("q_rel_3"), trFmt("q_rel_4", {MAGENTA + BOLD + relicName + RESET}) },
        { GREEN + tr("q_rel_opt_yes") + RESET, tr("q_rel_opt_no") }
    );
    if (act == 0) {
        player.relicQuestAccepted = true;
        rooms[1].exits.push_back(rIdx);
        rooms[1].features[2] = {FeatureType::Door, rIdx, "/\\", false, false, 0, 0};
        rooms[rIdx].discovered = true;
        showDialog(tr("q_rel_spk"), GREEN, PORTRAIT_TRADER, { tr("q_rel_done_1"), tr("q_rel_done_2") }, { tr("q_rel_done_opt") });
    }
}

void talkToTraderHealerQuest(Hero& player, vector<Room>& rooms) {
    vector<string> lines = player.galleryDoorBlasted
        ? vector<string>{ tr("q_hl_blast_1"), tr("q_hl_blast_2"), tr("q_hl_blast_3"), tr("q_hl_blast_4") }
        : vector<string>{ tr("q_hl_norm_1"), tr("q_hl_norm_2"), trFmt("q_hl_norm_3", {rooms[2].title}), tr("q_hl_norm_4") };
    vector<string> opts = player.galleryDoorBlasted
        ? vector<string>{ GREEN + tr("q_hl_opt_blast") + RESET, tr("q_hl_opt_no") }
        : vector<string>{ GREEN + tr("q_hl_opt_norm") + RESET, tr("q_hl_opt_no") };

    int act = showDialog(tr("q_hl_title"), YELLOW, PORTRAIT_TRADER, lines, opts);
    if (act == 0 && player.galleryStartIndex >= 0) {
        player.healerQuestAccepted = true;
        int qStart = player.galleryStartIndex;
        if (!player.galleryDoorBlasted) {
            rooms[2].exits.push_back(qStart);
            rooms[2].features[1] = {FeatureType::Door, qStart, "/\\", false, false, 0, 0};
            for (int k = 0; k < 4; k++) rooms[qStart + k].discovered = true;
            showDialog(tr("q_rel_spk"), GREEN, PORTRAIT_TRADER, { tr("q_hl_open_1"), tr("q_hl_open_2") }, { tr("q_hl_go_opt") });
        } else {
            showDialog(tr("q_rel_spk"), GREEN, PORTRAIT_TRADER, { tr("q_hl_blast_go") }, { tr("q_hl_go_opt") });
        }
    }
}

void handleHealerRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player) {
    if (player.tpScrolls <= 0) {
        showDialog(tr("hl_title"), CYAN, PORTRAIT_HEALER, { tr("hl_no_tp_1"), tr("hl_no_tp_2"), RED + tr("hl_no_tp_3") + RESET }, { tr("hl_no_tp_opt") });
        return;
    }
    int act = showDialog(tr("hl_title"), CYAN, PORTRAIT_HEALER, { tr("hl_no_tp_1"), tr("hl_no_tp_2"), tr("hl_ask_3") }, { GREEN + tr("hl_give_opt") + RESET, tr("q_hl_opt_no") });
    if (act != 0) return;

    player.tpScrolls--;
    player.healerSaved = true;

    if (player.hClass == HeroClass::Mage) {
        showDialog(tr("hl_spk"), GREEN, PORTRAIT_HEALER, { tr("hl_mage_1"), tr("hl_mage_2"), tr("hl_mage_3") }, { RED + BOLD + tr("hl_mage_opt") + RESET });
        Enemy miniBoss(tr("hl_boss_name"), 145, 24, 65, 15);
        if (startBattle(rooms, currentRoom, player, miniBoss)) {
            player.hasHealSpell = true;
            showDialog(tr("hl_spell_title"), GREEN, PORTRAIT_HEALER, { YELLOW + BOLD + tr("hl_spell_1") + RESET, tr("hl_spell_2") }, { tr("hl_cont") });
        }
    } else {
        showDialog(tr("hl_spk"), GREEN, PORTRAIT_HEALER, { tr("hl_norm_1"), tr("hl_norm_2") }, { tr("hl_cont") });
    }
}

void checkRelicRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player, string& roomMessage) {
    if (rooms[currentRoom].cleared && currentRoom == player.relicRoomIndex && !player.hasUltimate) {
        player.hasUltimate = true;
        string relicName = getClassRelicName(player.hClass);
        showDialog(tr("rel_awake_title"), MAGENTA, PORTRAIT_RELIC,
            { YELLOW + BOLD + tr("rel_awake_1") + RESET, trFmt("rel_awake_2", {MAGENTA + BOLD + relicName + RESET}), tr("rel_awake_3") },
            { tr("rel_awake_opt") });
        roomMessage = MAGENTA + BOLD + trFmt("rel_awake_msg", {relicName}) + RESET;
    }
}

void interactWithFence(Hero& player) {
    string statusMsg = CYAN + tr("fnc_status") + RESET;
    while (true) {
        int unitPrice = 18;
        int bulkBonus = (player.stolenGoods >= 3) ? (player.stolenGoods * 2) : 0;
        int totalBulk = player.stolenGoods * unitPrice + bulkBonus;
        string bonusStr = (bulkBonus > 0) ? trFmt("fnc_bonus", {to_string(bulkBonus)}) : "";

        string infoLine = tr("fnc_loot") + ": " + MAGENTA + BOLD + to_string(player.stolenGoods) + " " + tr("fnc_pcs") + RESET
                        + " | " + tr("fnc_wallet") + ": " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET + " | " + statusMsg;

        int sel = showDialog(
            tr("fnc_title"), GREEN, PORTRAIT_FENCE,
            { tr("fnc_greet_1"), tr("fnc_greet_2") },
            {
                trFmt("fnc_opt_1", {to_string(unitPrice)}),
                trFmt("fnc_opt_all", {to_string(totalBulk), bonusStr}),
                trFmt("fnc_opt_lock", {to_string(player.lockpicks)}),
                trFmt("fnc_opt_bomb", {to_string(player.bombs)}),
                RED + tr("fnc_opt_leave") + RESET
            },
            infoLine
        );
        if (sel == -1 || sel == 4) return;
        if (sel == 0) {
            if (player.stolenGoods <= 0) statusMsg = RED + tr("fnc_no_loot") + RESET;
            else { player.stolenGoods--; player.gold += unitPrice; statusMsg = YELLOW + BOLD + trFmt("fnc_sold_1", {to_string(unitPrice)}) + RESET; }
        } else if (sel == 1) {
            if (player.stolenGoods <= 0) statusMsg = RED + tr("fnc_empty_bag") + RESET;
            else { int sold = player.stolenGoods; player.stolenGoods = 0; player.gold += totalBulk; statusMsg = YELLOW + BOLD + trFmt("fnc_sold_all", {to_string(sold), to_string(totalBulk)}) + RESET; }
        } else if (sel == 2) {
            if (player.gold < 5) statusMsg = RED + tr("fnc_no_gold") + RESET;
            else { player.gold -= 5; player.lockpicks++; statusMsg = GREEN + tr("fnc_bought_lock") + RESET; }
        } else if (sel == 3) {
            if (player.gold < 5) statusMsg = RED + tr("fnc_no_gold") + RESET;
            else { player.gold -= 5; player.bombs++; statusMsg = RED + tr("fnc_bought_bomb") + RESET; }
        }
    }
}

static const vector<string> PORTRAIT_BLACKSMITH = {
    "  .-------.  ",
    " /  _   _  \\ ",
    "|  (o) (o)  |",
    " \\  [===]  / ",
    ".-'-------'-.",
    "/ |  [K]  | \\"
};

void handleBlacksmithDungeonEvent(const vector<Room>& rooms, int currentRoom, Hero& player, string& roomMessage) {
    if (player.blacksmithState != 0 || currentRoom != player.galleryStartIndex) return;
    int act = showDialog(tr("bs_title"), YELLOW, PORTRAIT_BLACKSMITH, { tr("bs_intro_1"), tr("bs_intro_2") }, { tr("bs_opt_ignore"), GREEN + tr("bs_opt_help") + RESET });
    if (act <= 0) {
        player.blacksmithRelation = -1;
        int sub = showDialog(tr("bs_title"), RED, PORTRAIT_BLACKSMITH, { tr("bs_ign_1"), tr("bs_ign_2") }, { RED + tr("bs_opt_1_1") + RESET, YELLOW + tr("bs_opt_1_2") + RESET });
        if (sub == 0) {
            player.blacksmithState = 3; player.gold += 50; player.blacksmithHammerRelic = true;
            roomMessage = RED + BOLD + tr("bs_1_1_msg") + RESET;
            showDialog(tr("bs_title"), RED, PORTRAIT_BLACKSMITH, { tr("bs_1_1_msg") }, { tr("bs_cont") });
        } else {
            player.blacksmithState = 2; roomMessage = YELLOW + tr("bs_2_1_msg") + RESET;
            showDialog(tr("bs_title"), YELLOW, PORTRAIT_BLACKSMITH, { tr("bs_1_2_1"), tr("bs_1_2_2") }, { tr("bs_cont") });
        }
        return;
    }
    if (!startBattle(rooms, currentRoom, player, Enemy(tr("bs_help_en"), 52, 12, 20, 10))) return;
    int sub = showDialog(tr("bs_title"), GREEN, PORTRAIT_BLACKSMITH, { tr("bs_hlp_1"), tr("bs_hlp_2") }, { GREEN + tr("bs_opt_2_1") + RESET, RED + tr("bs_opt_2_2") + RESET });
    if (sub == 0) {
        player.blacksmithState = 1; player.blacksmithRelation = 1; player.gold += 50;
        roomMessage = GREEN + BOLD + tr("bs_2_1_msg") + RESET;
        showDialog(tr("bs_title"), GREEN, PORTRAIT_BLACKSMITH, { tr("bs_2_1_msg") }, { tr("bs_cont") });
    } else {
        if (startBattle(rooms, currentRoom, player, Enemy(tr("bs_boss_en"), 85, 16, 50, 5))) {
            player.blacksmithState = 3; player.blacksmithRelation = -1; player.blacksmithHammerRelic = true;
            roomMessage = RED + BOLD + tr("bs_2_2_msg") + RESET;
            showDialog(tr("bs_title"), RED, PORTRAIT_BLACKSMITH, { tr("bs_2_2_msg") }, { tr("bs_cont") });
        }
    }
}

void interactWithBlacksmith(Hero& player, const vector<Room>& rooms, int currentRoom, string& roomMessage) {
    if (player.blacksmithState == 0) { roomMessage = RED + tr("hub_forge_msg") + RESET; return; }
    if (player.blacksmithState >= 3) { roomMessage = RED + tr("bs_camp_dead_1") + RESET; return; }
    string status = "";
    while (true) {
        float mult = (player.blacksmithRelation > 0) ? 0.90f : ((player.blacksmithRelation < 0) ? 1.10f : 1.0f);
        int wPrice = std::max(1, (int)std::round((15 + player.weaponBuys * 12) * mult));
        int aPrice = std::max(1, (int)std::round((15 + player.armorBuys * 10) * mult));
        vector<string> sp = (player.blacksmithRelation >= 0) ? vector<string>{tr("bs_camp_good_1"), tr("bs_camp_good_2")}
                                                            : vector<string>{tr("bs_camp_bad_1"), tr("bs_camp_bad_2")};
        vector<string> opts = { trFmt("bs_opt_sharpen", {to_string(wPrice)}), trFmt("bs_opt_armor", {to_string(aPrice)}) };
        vector<int> codes = { 1, 2 };
        if (player.blacksmithRelation < 0) { opts.push_back(YELLOW + tr("bs_opt_apologize") + RESET); codes.push_back(3); }
        else if (!player.blacksmithQuestDone) { opts.push_back(CYAN + tr("bs_opt_quest") + RESET); codes.push_back(4); }
        opts.push_back(RED + tr("bs_opt_kill_camp") + RESET); codes.push_back(5);
        opts.push_back(tr("bs_opt_leave")); codes.push_back(0);
        int sel = showDialog(tr("bs_camp_title"), YELLOW, PORTRAIT_BLACKSMITH, sp, opts, status);
        if (sel <= -1 || codes[sel] == 0) { roomMessage = YELLOW + tr("bs_opt_leave") + RESET; return; }
        int c = codes[sel];
        if (c == 1) {
            if (player.gold < wPrice) status = RED + trFmt("bs_no_gold", {to_string(wPrice)}) + RESET;
            else { player.gold -= wPrice; player.weaponBuys++; player.dmg += 3; status = GREEN + trFmt("bs_sharpen_ok", {to_string(wPrice)}) + RESET; }
        } else if (c == 2) {
            if (player.gold < aPrice) status = RED + trFmt("bs_no_gold", {to_string(aPrice)}) + RESET;
            else { player.gold -= aPrice; player.armorBuys++; player.maxHp += 12; player.hp = player.maxHp; status = GREEN + trFmt("bs_armor_ok", {to_string(aPrice)}) + RESET; }
        } else if (c == 3) { player.blacksmithRelation = 0; player.blacksmithState = 1; status = GREEN + tr("bs_apologize_ok") + RESET; }
        else if (c == 4) {
            if (rooms.size() > 10 && rooms[10].cleared) { player.blacksmithQuestDone = true; player.dmg += 4; player.maxHp += 15; player.hp = player.maxHp; status = GREEN + BOLD + tr("bs_quest_done") + RESET; }
            else { player.blacksmithQuestAccepted = true; status = CYAN + tr("bs_quest_txt") + RESET; }
        } else if (c == 5) {
            if (startBattle(rooms, currentRoom, player, Enemy(tr("bs_boss_en"), 85, 16, 50, 5))) {
                player.blacksmithState = 4; player.blacksmithHammerRelic = true;
                roomMessage = RED + BOLD + tr("bs_camp_killed") + RESET;
            }
            return;
        }
    }
}


bool handleTraderBlacksmithMurder(Hero& player, const vector<Room>& rooms, int currentRoom, string& roomMessage) {
    if (player.traderMurderState >= 2) { roomMessage = RED + tr("trd_dead_msg") + RESET; return false; }
    if (player.blacksmithState < 3 || player.traderMurderState == 1) return true;
    int act = showDialog(tr("trd_shop_title"), YELLOW, PORTRAIT_TRADER, { tr("trd_bs_ask_1"), tr("trd_bs_ask_2") }, { RED + tr("trd_bs_confess") + RESET, tr("trd_bs_lie") });
    if (act == 1) { player.traderMurderState = 1; return true; }
    int sub = showDialog(tr("trd_shop_title"), RED, PORTRAIT_TRADER, { tr("trd_bs_c_1") }, { RED + tr("trd_bs_c_opt1") + RESET, YELLOW + tr("trd_bs_c_opt2") + RESET });
    if (sub == 0) {
        if (startBattle(rooms, currentRoom, player, Enemy(tr("trd_trd_boss"), 95, 17, 100, 15))) { player.traderMurderState = 3; roomMessage = RED + BOLD + tr("trd_killed_msg") + RESET; }
    } else {
        player.traderMurderState = 2; player.gold += 50; player.potions += 2; player.bombs += 2; player.lockpicks += 2;
        roomMessage = YELLOW + BOLD + tr("trd_threat_msg") + RESET;
    }
    return false;
}

void interactWithCampHealer(Hero& player, const vector<Room>& rooms, int currentRoom, string& roomMessage) {
    if (player.healerMurderState == 3) { roomMessage = RED + tr("hl_dead_msg") + RESET; return; }
    if (!player.healerSaved) { roomMessage = YELLOW + tr("hub_heal_no") + RESET; return; }
    if (player.blacksmithState >= 3 && player.healerMurderState == 0) {
        int act = showDialog(tr("hl_title"), CYAN, PORTRAIT_HEALER, { tr("hl_bs_ask_1") }, { YELLOW + tr("hl_bs_threat") + RESET, RED + tr("hl_bs_kill") + RESET });
        if (act == 0) {
            player.healerMurderState = 2; player.hp = player.maxHp; player.maxHp += 3; player.hp += 3;
            if (player.maxMana > 0) { player.maxMana += 3; player.mana = player.maxMana; }
            roomMessage = GREEN + BOLD + tr("hl_bs_threat_ok") + RESET;
        } else if (startBattle(rooms, currentRoom, player, Enemy(tr("hl_spk"), 70, 14, 40, 20))) {
            player.healerMurderState = 3; roomMessage = RED + BOLD + tr("hl_bs_killed") + RESET;
        }
        return;
    }
    player.hp = player.maxHp; player.mana = player.maxMana;
    roomMessage = GREEN + BOLD + tr("hub_heal_ok") + RESET;
}


