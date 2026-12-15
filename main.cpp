// g++ -std=c++17 -Wall *.cpp classes/*.cpp -o game

#include "Entities.h"
#include "SaveSystem.h"
#include "UI.h"
#include "GameLogic.h"
#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <chrono>
#include "Quests.h"
#include "classes/ClassManager.h"
#include "Localization.h"

using namespace std;

void populateRoomFeatures(vector<Room>& dungeon) {
    int n = static_cast<int>(dungeon.size());
    for (int i = 0; i < n; i++) {
        Room& r = dungeon[i];
        if (r.hasTrader) continue;

        for (int target : r.exits) {
            int dx = dungeon[target].gridX - r.gridX;
            int dy = dungeon[target].gridY - r.gridY;
            int slot = 4;
            string arrow = "->";
            if (dx < 0)      { slot = 0; arrow = "<-"; }
            else if (dx > 0) { slot = 4; arrow = "->"; }
            else if (dy < 0) { slot = 1; arrow = "/\\"; }
            else if (dy > 0) { slot = 3; arrow = "\\/"; }
            if (r.features[slot].type == FeatureType::Empty)
                r.features[slot] = {FeatureType::Door, target, arrow, false, false, 0, 0};
        }
        if (i == 2) r.features[2] = {FeatureType::Npc, -1, "", false, false, 4, 0};
        for (int s = 1; s <= 3; s++) {
            if (r.features[s].type != FeatureType::Empty) continue;
            int roll = rand() % 100;
            if (roll < 35) {
                bool isLocked = (rand() % 100) < 40;
                int loot = isLocked ? (2 + rand() % 2) : (rand() % 3);
                r.features[s] = {FeatureType::Chest, -1, "", isLocked, false, loot, 0};
            } else if (roll < 55) r.features[s] = {FeatureType::Altar, -1, "", false, false, 0, 0};
        }
    }
}

vector<Room> generateDungeon(Hero& player) {
    vector<Room> dungeon;
    auto addLink = [&](int a, int b) { dungeon[a].exits.push_back(b); dungeon[b].exits.push_back(a); };
    auto makeRoom = [&](string title, string desc, bool boss, bool cleared, bool trader, bool disc,
                        Enemy en, int arm, int arms, vector<int> exits, int fl, int gx, int gy) {
        Room r;
        r.title = title; r.description = desc; r.isBossRoom = boss; r.cleared = cleared;
        r.hasTrader = trader; r.discovered = disc; r.enemy = en;
        r.armorReward = arm; r.armsReward = arms; r.exits = exits;
        r.floor = fl; r.gridX = gx; r.gridY = gy;
        return r;
    };

    vector<string> names, descs;
    for (int i = 0; i < 12; i++) names.push_back(tr("rnd_room_" + to_string(i)));
    for (int i = 0; i < 4; i++)  descs.push_back(tr("rnd_desc_" + to_string(i)));

    dungeon.push_back(makeRoom(tr("rm_hub_t"), tr("rm_hub_d"), false, false, true, true, Enemy(tr("en_goblin"), 18, 4, 12, 10), 12, 3, {}, 1, 0, 2));
    dungeon.push_back(makeRoom(names[rand() % names.size()], descs[rand() % descs.size()], false, false, false, false, Enemy(tr("en_goblin"), 26, 6, 15, 15), 12, 3, {}, 1, 1, 2));
    dungeon.push_back(makeRoom(names[rand() % names.size()], descs[rand() % descs.size()], false, false, false, false, Enemy(tr("en_orc"), 38, 8, 20, 5), 12, 3, {}, 1, 2, 2));
    dungeon.push_back(makeRoom(tr("rm_cross_t"), tr("rm_cross_d"), false, false, false, false, Enemy(tr("en_ghost"), 34, 9, 24, 35), 13, 3, {}, 1, 3, 2));
    addLink(0, 1); addLink(1, 2); addLink(2, 3);

    int up1 = (int)dungeon.size();
    dungeon.push_back(makeRoom(tr("rm_up1_t"), tr("rm_up1_d"), false, false, false, false, Enemy(tr("en_skeleton"), 58, 13, 28, 10), 14, 4, {}, 1, 4, 1));
    dungeon.push_back(makeRoom(tr("rm_up2_t"), tr("rm_up2_d"), false, false, false, false, Enemy(tr("en_ghost"), 52, 14, 30, 40), 14, 4, {}, 1, 5, 1));
    dungeon.push_back(makeRoom(tr("rm_up3_t"), tr("rm_up3_d"), false, false, false, false, Enemy(tr("en_dk"), 95, 20, 42, 10), 15, 4, {}, 1, 6, 1));
    addLink(3, up1); addLink(up1, up1 + 1); addLink(up1 + 1, up1 + 2);

    int dn1 = (int)dungeon.size();
    dungeon.push_back(makeRoom(tr("rm_dn1_t"), tr("rm_dn1_d"), false, false, false, false, Enemy(tr("en_alch"), 56, 17, 32, 15), 14, 4, {}, 1, 4, 3));
    dungeon.push_back(makeRoom(tr("rm_dn2_t"), tr("rm_dn2_d"), false, false, false, false, Enemy(tr("en_skeleton"), 65, 15, 34, 10), 14, 4, {}, 1, 5, 3));
    dungeon.push_back(makeRoom(tr("rm_dn3_t"), tr("rm_dn3_d"), false, false, false, false, Enemy(tr("en_blood"), 115, 22, 48, 5), 15, 4, {}, 1, 6, 3));
    addLink(3, dn1); addLink(dn1, dn1 + 1); addLink(dn1 + 1, dn1 + 2);

    int gateIdx = (int)dungeon.size();
    dungeon.push_back(makeRoom(tr("rm_gate_t"), tr("rm_gate_d"), false, false, false, false, Enemy(tr("en_dk"), 105, 21, 45, 10), 15, 5, {}, 1, 7, 2));
    addLink(up1 + 2, gateIdx); addLink(dn1 + 2, gateIdx);

    int bossIdx = (int)dungeon.size();
    dungeon.push_back(makeRoom(tr("rm_boss_t"), tr("rm_boss_d"), true, false, false, false, Enemy(tr("en_boss"), 260, 30, 0, 15), 16, 5, {}, 1, 8, 2));
    addLink(gateIdx, bossIdx);

    int deepIdx = (int)dungeon.size();
    dungeon.push_back(makeRoom(tr("rm_deep_t"), tr("rm_deep_d"), false, false, false, false, Enemy(tr("en_blood"), 125, 23, 60, 10), 16, 5, {}, 1, 5, 4));
    addLink(dn1 + 1, deepIdx);

    int secretIdx = (int)dungeon.size();
    player.relicRoomIndex = secretIdx;
    dungeon.push_back(makeRoom(tr("rm_rel_t"), tr("rm_rel_d"), false, false, false, false, Enemy(tr("en_blood"), 115, 22, 55, 10), 15, 5, {1}, 1, 1, 1));

    int qStart = (int)dungeon.size();
    player.galleryStartIndex = qStart;
    dungeon.push_back(makeRoom(tr("rm_q0_t"), tr("rm_q0_d"), false, false, false, false, Enemy(tr("en_skeleton"), 46, 11, 24, 10), 14, 4, {2, qStart + 1}, 1, 2, 1));
    dungeon.push_back(makeRoom(tr("rm_q1_t"), tr("rm_q1_d"), false, false, false, false, Enemy(tr("en_ghost"), 55, 14, 30, 35), 14, 4, {qStart, qStart + 2}, 1, 2, 0));
    dungeon.push_back(makeRoom(tr("rm_q2_t"), tr("rm_q2_d"), false, false, false, false, Enemy(tr("en_alch"), 75, 19, 40, 15), 15, 4, {qStart + 1, qStart + 3}, 1, 3, 0));
    dungeon.push_back(makeRoom(tr("rm_q3_t"), tr("rm_q3_d"), false, false, false, false, Enemy(tr("en_blood"), 115, 22, 55, 5), 16, 5, {qStart + 2}, 1, 4, 0));

    populateRoomFeatures(dungeon);
    dungeon[2].features[1] = {FeatureType::Door, qStart, "/\\", true, false, 0, 0};
    return dungeon;
}

string getFeatureDesc(const RoomFeature& f, const vector<Room>& rooms, const Hero& player) {
    if (f.type == FeatureType::Door && f.targetRoom >= 0) {
        if (f.locked) return RED + BOLD + tr("feat_door_lock") + RESET;
        string st = rooms[f.targetRoom].cleared ? (GREEN + tr("feat_door_clr") + RESET) : "";
        return trFmt("feat_door_to", {f.dirLabel, to_string(f.targetRoom + 1), rooms[f.targetRoom].title, st});
    }
    if (f.type == FeatureType::Chest) {
        if (f.used) return tr("feat_chest_used");
        return f.locked ? (RED + tr("feat_chest_lock") + RESET) : (YELLOW + tr("feat_chest_open") + RESET);
    }
    if (f.type == FeatureType::Altar) {
        if (f.altarMode == 1) return MAGENTA + tr("feat_altar_1") + RESET;
        if (f.altarMode == 2) return RED + tr("feat_altar_2") + RESET;
        if (f.altarMode == 3) return GREEN + tr("feat_altar_3") + RESET;
        return CYAN + tr("feat_altar_0") + RESET;
    }
    if (f.type == FeatureType::Remains) return f.used ? tr("feat_rem_used") : (RED + tr("feat_rem_open") + RESET);
    if (f.type == FeatureType::Npc)     return GREEN + tr("feat_npc") + RESET;
    if (player.portableAltars > 0)      return CYAN + tr("feat_empty_altar") + RESET;
    return tr("feat_empty_wall");
}

void interactWithRoomFeature(Room& room, int slot, Hero& player, string& msg) {
    RoomFeature& f = room.features[slot];
    if (f.type == FeatureType::Empty) {
        if (player.portableAltars > 0) {
            player.portableAltars--;
            f = {FeatureType::Altar, -1, "", false, false, 0, 0};
            msg = MAGENTA + BOLD + tr("int_altar_placed") + RESET;
        } else msg = CYAN + tr("int_cold_wall") + RESET;
        return;
    }
    if (f.type == FeatureType::Npc) {
        if (!f.used) { f.used = true; player.portableAltars++; msg = GREEN + BOLD + tr("int_npc_gift") + RESET; }
        else msg = CYAN + tr("int_npc_idle") + RESET;
        return;
    }
    if (f.type == FeatureType::Chest || f.type == FeatureType::Remains) {
        if (f.used) { msg = YELLOW + tr("int_nothing_left") + RESET; return; }
        if (f.type == FeatureType::Chest && f.locked) {
            if (player.lockpicks <= 0) { msg = RED + tr("int_chest_locked") + RESET; return; }
            player.lockpicks--;
            f.locked = false;
        }
        f.used = true;
        if (f.lootType == 0) { int g = 15 + rand() % 16; player.gold += g; msg = YELLOW + BOLD + trFmt("int_found_gold", {to_string(g)}) + RESET; }
        else if (f.lootType == 1) { player.potions++; msg = GREEN + BOLD + tr("int_found_hp") + RESET; }
        else if (f.lootType == 2) { player.bombs += 2; msg = RED + BOLD + tr("int_found_bombs") + RESET; }
        else if (f.lootType == 5) {
            int cnt = 1 + (rand() % 2);
            player.stolenGoods += cnt;
            msg = MAGENTA + BOLD + trFmt("int_found_loot", {to_string(cnt)}) + RESET;
        } else { chooseReward(player, room.armorReward, room.armsReward); msg = CYAN + BOLD + tr("int_found_gear") + RESET; }

        if (f.type == FeatureType::Chest && player.hClass == HeroClass::Rogue && player.classPassive == 3) {
            int extra = 5 + rand() % 8;
            player.gold += extra;
            msg += YELLOW + trFmt("int_pickpocket", {to_string(extra)}) + RESET;
        }
        return;
    }
    if (f.type == FeatureType::Altar) {
        if (f.altarMode == 1) { msg = MAGENTA + tr("alt_already_tp") + RESET; return; }
        if (f.used) { msg = YELLOW + tr("alt_exhausted") + RESET; return; }

        clearScreen();
        string aTitle = tr("alt_title");
        int aPad = std::max(0, 54 - getVisibleLength(aTitle));
        cout << MAGENTA << BOLD << "======================================================" << endl;
        cout << string(aPad / 2, ' ') << aTitle << endl;
        cout << "======================================================" << RESET << endl << endl;
        cout << tr("alt_prompt") << endl;
        cout << MAGENTA << tr("alt_opt_1_n") << RESET << tr("alt_opt_1_d") << endl;
        cout << RED     << tr("alt_opt_2_n") << RESET << tr("alt_opt_2_d") << endl;
        cout << GREEN   << tr("alt_opt_3_n") << RESET << tr("alt_opt_3_d") << endl << endl;
        cout << tr("alt_choice");
        int ch = getSafeInput();
        if (ch == 1) { f.altarMode = 1; msg = MAGENTA + BOLD + tr("alt_done_1") + RESET; }
        else if (ch == 2) { f.altarMode = 2; f.used = true; player.dmg += 2; msg = RED + BOLD + tr("alt_done_2") + RESET; }
        else { f.altarMode = 3; f.used = true; player.maxHp += 4; player.hp = player.maxHp; player.mana = player.maxMana; msg = GREEN + BOLD + tr("alt_done_3") + RESET; }
    }
}

int main() {
    setlocale(LC_ALL, "Ru");
    srand(static_cast<unsigned int>(time(0)));
    initLocalization();

    while (true) {
        Hero player;
        vector<Room> rooms;
        int currentRoom = 0, activeSlot = 0, menuSelection = 0;
        clearScreen();
        while (true) {
            cout << "\033[H\033[?25l" << endl;
            printCentered(CYAN + BOLD + "╔════════════════════════════════════════════════════════╗" + RESET);
            printCentered(CYAN + BOLD + "║   ████   ███  ████  █   █    █      ███  ████  ████    ║" + RESET);
            printCentered(CYAN + BOLD + "║   █   █ █   █ █   █ █  █     █     █   █ █   █ █   █   ║" + RESET);
            printCentered(CYAN + BOLD + "║   █   █ █████ ████  ███      █     █   █ ████  █   █   ║" + RESET);
            printCentered(CYAN + BOLD + "║   █   █ █   █ █  █  █  █     █     █   █ █  █  █   █   ║" + RESET);
            printCentered(CYAN + BOLD + "║   ████  █   █ █   █ █   █    █████  ███  █   █ ████    ║" + RESET);
            printCentered(CYAN + BOLD + "║                                                        ║" + RESET);
            printCentered(CYAN + BOLD + "║            ███   ███   ████ █████ █     █████          ║" + RESET);
            printCentered(CYAN + BOLD + "║           █     █   █ █       █   █     █              ║" + RESET);
            printCentered(CYAN + BOLD + "║           █     █████  ███    █   █     ████           ║" + RESET);
            printCentered(CYAN + BOLD + "║           █     █   █     █   █   █     █              ║" + RESET);
            printCentered(CYAN + BOLD + "║            ███  █   █ ████    █   █████ █████          ║" + RESET);
            printCentered(CYAN + BOLD + "╠════════════════════════════════════════════════════════╣" + RESET);
            string sub = tr("game_subtitle");
            int subPad = std::max(0, 56 - getVisibleLength(sub));
            printCentered(CYAN + BOLD + "║" + string(subPad / 2, ' ') + YELLOW + sub + CYAN + string(subPad - subPad / 2, ' ') + "║" + RESET);
            printCentered(CYAN + BOLD + "╚════════════════════════════════════════════════════════╝" + RESET);
            cout << endl << endl;
            auto formatMenuBtn = [&](int idx, const string& text, const string& color) {
                string inner = (menuSelection == idx) ? ("► [ " + text + " ]") : ("  " + text);
                int pad = std::max(0, 28 - getVisibleLength(inner));
                return (menuSelection == idx) ? ("│ " + CYAN + BOLD + inner + string(pad, ' ') + RESET + " │")
                                              : ("│ " + color + inner + string(pad, ' ') + RESET + " │");
            };
            printCentered("┌──────────────────────────────┐");
            printCentered(formatMenuBtn(0, tr("menu_play"), GREEN));
            printCentered(formatMenuBtn(1, tr("menu_lang"), YELLOW));
            printCentered(formatMenuBtn(2, tr("menu_exit"), RED));
            printCentered("└──────────────────────────────┘");
            cout << endl;
            printCentered(YELLOW + tr("menu_controls") + RESET);

            MenuKey key = readMenuKey();
            if (key == MenuKey::Up) { menuSelection = (menuSelection + 2) % 3; continue; }
            if (key == MenuKey::Down) { menuSelection = (menuSelection + 1) % 3; continue; }
            if (key == MenuKey::Key1) menuSelection = 0;
            else if (key == MenuKey::Key2) menuSelection = 1;
            else if (key == MenuKey::Key3) menuSelection = 2;
            else if (key != MenuKey::Enter) continue;

            if (menuSelection == 1) { toggleLanguage(); clearScreen(); continue; }
            cout << "\033[?25h";
            if (menuSelection == 2) { clearScreen(); cout << tr("msg_exit_game") << endl; return 0; }
            bool isNewGame = true;
            activeSlot = selectProfileMenu(player, rooms, currentRoom, isNewGame);
            if (activeSlot != 0) {
                if (isNewGame || rooms.empty()) { rooms = generateDungeon(player); currentRoom = 0; saveGame(activeSlot, player, rooms, currentRoom); }
                break;
            }
        }

        string roomMessage = CYAN + trFmt("mn_welcome", {BOLD + player.name + RESET + CYAN, to_string(activeSlot)}) + RESET;
        bool backToMenu = false;
        auto sessionStart = std::chrono::steady_clock::now();
        auto flushPlayTime = [&]() {
            auto now = std::chrono::steady_clock::now();
            player.playTimeSeconds += std::chrono::duration_cast<std::chrono::seconds>(now - sessionStart).count();
            sessionStart = now;
        };

        while (!backToMenu) {
            rooms[currentRoom].discovered = true;
            for (int exitIdx : rooms[currentRoom].exits) rooms[exitIdx].discovered = true;

            if (!rooms[currentRoom].cleared) {
                if (!startBattle(rooms, currentRoom, player, rooms[currentRoom].enemy)) {
                    cout << endl << trFmt("mn_defeat_menu", {RED + "1" + RESET});
                    getSafeInput(); backToMenu = true; continue;
                }
                rooms[currentRoom].cleared = true;
                string eName = rooms[currentRoom].enemy.name;
                if (eName == "Темный алхимик" || eName == "Темный рыцарь" || eName == "Кровавый рыцарь" || eName == "Темный Властелин (БОСС)"
                 || eName == "Dark Alchemist" || eName == "Dark Knight" || eName == "Blood Knight" || eName == "Dark Lord (BOSS)") {
                    player.metDeepEnemies = true;
                }

                if (rooms[currentRoom].isBossRoom) {
                    flushPlayTime();
                    long long sec = player.playTimeSeconds;
                    clearScreen();
                    string wHdr = tr("mn_win_hdr");
                    int wPad = std::max(0, 74 - getVisibleLength(wHdr));
                    cout << YELLOW << BOLD << "==========================================================================" << endl;
                    cout << string(wPad / 2, ' ') << wHdr << endl;
                    cout << "==========================================================================" << RESET << endl << endl;
                    cout << YELLOW << BOLD << "        ===========" << endl;
                    cout << "       |" << tr("mn_cup_1") << "|" << endl;
                    cout << "       |" << tr("mn_cup_2") << "|" << endl;
                    cout << "        \\         /\n         '.     .'\n           |   |\n          _|___|_\n        [=========]" << RESET << endl << endl;
                    cout << GREEN << BOLD << trFmt("mn_congrats", {player.name}) << RESET << endl << endl;
                    cout << CYAN << tr("mn_playtime") << BOLD << (sec / 3600) << tr("time_h") << " " << ((sec % 3600) / 60) << tr("time_m") << " " << (sec % 60) << tr("time_s") << RESET << endl << endl;
                    cout << trFmt("mn_defeat_menu", {GREEN + "1" + RESET});
                    getSafeInput(); backToMenu = true; continue;
                }
                if (rooms[currentRoom].hasTrader) {
                    chooseReward(player, rooms[currentRoom].armorReward, rooms[currentRoom].armsReward);
                    roomMessage = YELLOW + tr("mn_goblin_loot") + RESET;
                } else {
                    for (int s = 1; s <= 3; s++) {
                        if (rooms[currentRoom].features[s].type == FeatureType::Empty) {
                            int lootRoll = (rand() % 100 < 55) ? 5 : (rand() % 4);
                            rooms[currentRoom].features[s] = {FeatureType::Remains, -1, "", false, false, lootRoll, 0};
                            roomMessage = YELLOW + tr("mn_remains_drop") + RESET;
                            break;
                        }
                    }
                }
            }

            checkRelicRoomEvent(rooms, currentRoom, player, roomMessage);
            handleBlacksmithDungeonEvent(rooms, currentRoom, player, roomMessage);


            if (rooms[currentRoom].hasTrader) {
                int hubSlot = 0;
                clearScreen();
                while (true) {
                    cout << "\033[H\033[?25l";
                    printCentered(YELLOW + BOLD + "=== [" + to_string(currentRoom + 1) + "] " + rooms[currentRoom].title + " ===" + RESET);
                    printCentered(rooms[currentRoom].description);
                    cout << endl;
                    drawHubScene(player, hubSlot);

                    vector<string> titles = {
                        tr("hub_t0"), player.healerSaved ? tr("hub_t1_ok") : tr("hub_t1_no"),
                        ((player.blacksmithState == 1 || player.blacksmithState == 2) ? tr("hub_t2_ok") : tr("hub_t2")), tr("hub_t3"), tr("hub_t4"), tr("hub_t5"),
                        trFmt("hub_t6", {to_string(rooms[currentRoom].exits[0] + 1), rooms[rooms[currentRoom].exits[0]].title})
                    };
                    bool hasQuest = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate)
                                 || (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);
                    string questTag = (hubSlot == 0 && hasQuest) ? (YELLOW + BOLD + tr("hub_q_tag") + RESET) : "";

                    cout << endl;
                    printCentered(CYAN + BOLD + tr("hub_sel_lbl") + RESET + YELLOW + BOLD + titles[hubSlot] + RESET + questTag);
                    printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
                        + (player.maxMana > 0 ? (" | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET) : "")
                        + " | " + tr("inv_dmg") + ": " + YELLOW + to_string((int)player.dmg) + RESET
                        + " | " + tr("inv_gold") + ": " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET);
                    drawHubMap(rooms, currentRoom);
                    cout << "\033[J";
                    printCentered("──────────────────────────────────────────────────────────────────────────────────");
                    printCentered(roomMessage);
                    printCentered("──────────────────────────────────────────────────────────────────────────────────");
                    printCentered(trFmt("hub_ctrl", {CYAN + "[←/→]" + RESET, GREEN + "[Enter]" + RESET, YELLOW + "[1-7]" + RESET, MAGENTA + "[I]" + RESET, RED + "[Esc]" + RESET}));
                    MenuKey hk = readMenuKey();
                    if (hk == MenuKey::Left || hk == MenuKey::Up)    { hubSlot = (hubSlot + 6) % 7; continue; }
                    if (hk == MenuKey::Right || hk == MenuKey::Down) { hubSlot = (hubSlot + 1) % 7; continue; }
                    if (hk == MenuKey::Key1) hubSlot = 0; else if (hk == MenuKey::Key2) hubSlot = 1;
                    else if (hk == MenuKey::Key3) hubSlot = 2; else if (hk == MenuKey::Key4) hubSlot = 3;
                    else if (hk == MenuKey::Key5) hubSlot = 4; else if (hk == MenuKey::Key6) hubSlot = 5;
                    else if (hk == MenuKey::KeyI) {
                        cout << "\033[?25h";
                        int invRes = openInventory(player, rooms, currentRoom, false);
                        if (invRes == 3) {
                            int dest = selectTeleportDestination(rooms, currentRoom);
                            if (dest >= 0 && dest != currentRoom) { currentRoom = dest; roomMessage = MAGENTA + BOLD + trFmt("hub_tp_ok", {rooms[currentRoom].title}) + RESET; break; }
                            else { player.tpScrolls++; roomMessage = YELLOW + tr("hub_tp_cancel") + RESET; }
                        } else roomMessage = (invRes == 1) ? (GREEN + tr("hub_pot_used") + RESET) : (CYAN + tr("hub_inv_closed") + RESET);
                        clearScreen(); continue;
                    } else if (hk == MenuKey::Escape) {
                        cout << "\033[?25h"; flushPlayTime();
                        if (openPauseMenu(player, rooms, currentRoom, activeSlot, roomMessage) == 1) { backToMenu = true; break; }
                        continue;
                    } else if (hk != MenuKey::Enter) continue;

                    cout << "\033[?25h";
                                        if (hubSlot == 0) {
                        if (handleTraderBlacksmithMurder(player, rooms, currentRoom, roomMessage)) {
                            interactWithTrader(player, rooms);
                            roomMessage = YELLOW + tr("hub_left_trd") + RESET;
                        }
                        clearScreen();
                    } else if (hubSlot == 1) {
                        interactWithCampHealer(player, rooms, currentRoom, roomMessage);
                        clearScreen();
                    } else if (hubSlot == 2) {
                        interactWithBlacksmith(player, rooms, currentRoom, roomMessage);
                        clearScreen();
                    }
                    else if (hubSlot == 3) roomMessage = MAGENTA + tr("hub_obelisk_msg") + RESET;
                    else if (hubSlot == 4) {
                        if (player.fenceMurderState == 2) { roomMessage = RED + tr("fnc_dead_msg") + RESET; }
                        else {
                            if (player.blacksmithState >= 3 && player.fenceMurderState == 0) {
                                int fa = showDialog(tr("fnc_title"), GREEN, { ".-----.", "/ /   \\ \\", "| | o o | |", "\\ \\_-_/ /", ".-'-----'-.", "/ |  [V]  | \\" }, { tr("trd_bs_ask_1") }, { tr("fnc_bs_confess"), tr("fnc_bs_lie"), RED + tr("fnc_bs_kill") + RESET });
                                if (fa == 2) { if (startBattle(rooms, currentRoom, player, Enemy(tr("fnc_title"), 80, 15, 60, 25))) { player.fenceMurderState = 2; roomMessage = RED + BOLD + tr("fnc_bs_killed") + RESET; } clearScreen(); continue; }
                                player.fenceMurderState = 1;
                            }
                            interactWithFence(player); roomMessage = GREEN + tr("hub_left_fence") + RESET;
                        }
                        clearScreen();
                    }
                    else if (hubSlot == 5) roomMessage = CYAN + tr("hub_niche_msg") + RESET;
                    else if (hubSlot == 6) { currentRoom = rooms[currentRoom].exits[0]; roomMessage = CYAN + trFmt("hub_go_dung", {rooms[currentRoom].title}) + RESET; break; }
                }
                continue;
            }

            if (rooms[currentRoom].cleared && currentRoom == player.galleryStartIndex + 3 && !player.healerSaved) {
                handleHealerRoomEvent(rooms, currentRoom, player);
                if (player.healerSaved) roomMessage = GREEN + BOLD + tr("mn_healer_saved_msg") + RESET;
            }

            int roomSel = 2;
            clearScreen();
            while (true) {
                cout << "\033[H\033[?25l";
                printCentered(YELLOW + BOLD + "=== [" + to_string(currentRoom + 1) + "] " + rooms[currentRoom].title + " ===" + RESET);
                printCentered(rooms[currentRoom].description);
                cout << endl;
                drawExplorableRoomScene(rooms[currentRoom], player, roomSel);

                string hpLine = "HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET;
                if (player.maxMana > 0) hpLine += " | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET;
                hpLine += " | " + tr("inv_dmg") + ": " + YELLOW + to_string((int)player.dmg) + RESET
                        + " | " + tr("rm_lockpicks") + ": " + YELLOW + to_string(player.lockpicks) + RESET
                        + " | " + tr("rm_altars") + ": " + MAGENTA + to_string(player.portableAltars) + RESET
                        + " | " + tr("inv_gold") + ": " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET;

                cout << endl;
                printCentered(CYAN + BOLD + trFmt("rm_sec_lbl", {to_string(roomSel + 1)}) + RESET + getFeatureDesc(rooms[currentRoom].features[roomSel], rooms, player));
                printCentered(hpLine);
                int sepW = std::min(114, std::max(60, getTerminalWidth() - 4));
                string sepLine(sepW, '-');
                printCentered(sepLine);
                printCentered(roomMessage);
                printCentered(sepLine);
                string tpHint = (player.hClass == HeroClass::Mage) ? tr("rm_tp_mage") : tr("rm_tp_scroll");
                printCentered(trFmt("rm_ctrl", {CYAN + "[←/→]" + RESET, GREEN + "[Enter]" + RESET, YELLOW + "[1-5]" + RESET, MAGENTA + "[I]" + RESET, BLUE + "[M]" + RESET, RED + "[Esc]" + RESET}) + " | " + MAGENTA + tpHint + RESET);
                cout << "\033[J";
                MenuKey rk = readMenuKey();
                if (rk == MenuKey::Left || rk == MenuKey::Up)    { roomSel = (roomSel + 4) % 5; continue; }
                if (rk == MenuKey::Right || rk == MenuKey::Down) { roomSel = (roomSel + 1) % 5; continue; }
                if (rk == MenuKey::Key1) roomSel = 0; else if (rk == MenuKey::Key2) roomSel = 1;
                else if (rk == MenuKey::Key3) roomSel = 2; else if (rk == MenuKey::Key4) roomSel = 3;
                else if (rk == MenuKey::Key5) roomSel = 4;
                else if (rk == MenuKey::KeyI) {
                    cout << "\033[?25h";
                    int invRes = openInventory(player, rooms, currentRoom, false);
                    if (invRes == 3) {
                        int dest = selectTeleportDestination(rooms, currentRoom);
                        if (dest >= 0) { currentRoom = dest; roomMessage = MAGENTA + BOLD + trFmt("hub_tp_ok", {rooms[currentRoom].title}) + RESET; break; }
                        else { player.tpScrolls++; roomMessage = YELLOW + tr("hub_tp_cancel") + RESET; }
                    } else roomMessage = (invRes == 1) ? (GREEN + tr("hub_pot_used") + RESET) : (CYAN + tr("hub_inv_closed") + RESET);
                    clearScreen(); continue;
                } else if (rk == MenuKey::KeyM) { cout << "\033[?25h"; openMapWindow(rooms, currentRoom); clearScreen(); continue; }
                else if (rk == MenuKey::Escape) {
                    cout << "\033[?25h"; flushPlayTime();
                    if (openPauseMenu(player, rooms, currentRoom, activeSlot, roomMessage) == 1) { backToMenu = true; break; }
                    clearScreen(); continue;
                } else if (rk != MenuKey::Enter) continue;

                cout << "\033[?25h";
                RoomFeature& chosen = rooms[currentRoom].features[roomSel];
                if (chosen.type == FeatureType::Door && chosen.targetRoom >= 0) {
                    if (chosen.locked) {
                        vector<string> doorArt = { ".------------.", "/   |      |   \\", "|    |      |    |", "| ===[######]=== |", "|    |  ()  |    |", "|    |      |    |", "_|____|______|____|_" };
                        while (chosen.locked) {
                            vector<string> speech = player.galleryDoorInspected
                                ? vector<string>{ tr("door_sp_ins_1"), tr("door_sp_ins_2"), tr("door_sp_ins_3") }
                                : vector<string>{ tr("door_sp_1"), tr("door_sp_2") };
                            vector<string> opts = { tr("door_opt_0"), tr("door_opt_1") };
                            vector<int> codes = { 0, 1 };
                            if (player.galleryDoorInspected && player.bombs > 0) { opts.push_back(RED + trFmt("door_opt_2", {to_string(player.bombs)}) + RESET); codes.push_back(2); }
                            if (player.hClass == HeroClass::Mage && player.galleryDoorInspected) { opts.push_back(MAGENTA + tr("door_opt_3") + RESET); codes.push_back(3); }

                            int dAct = showDialog(tr("door_title"), YELLOW, doorArt, speech, opts);
                            if (dAct <= 0) { roomMessage = CYAN + tr("door_left") + RESET; break; }
                            if (codes[dAct] == 1) { player.galleryDoorInspected = true; continue; }
                            if (codes[dAct] == 2) {
                                player.bombs--; chosen.locked = false; rooms[currentRoom].exits.push_back(chosen.targetRoom);
                                for (int k = 0; k < 4; k++) rooms[chosen.targetRoom + k].discovered = true;
                                if (!player.healerQuestAccepted) player.galleryDoorBlasted = true;
                                roomMessage = RED + BOLD + tr("door_bomb_msg") + RESET;
                            } else if (codes[dAct] == 3) {
                                if (player.mana < 2) { showDialog(tr("door_no_mp_t"), BLUE, doorArt, { tr("door_no_mp_s") }, { tr("door_no_mp_o") }); continue; }
                                player.mana -= 2; chosen.locked = false; rooms[currentRoom].exits.push_back(chosen.targetRoom);
                                for (int k = 0; k < 4; k++) rooms[chosen.targetRoom + k].discovered = true;
                                if (!player.healerQuestAccepted) player.galleryDoorBlasted = true;
                                roomMessage = MAGENTA + BOLD + tr("door_mag_msg") + RESET;
                            }
                        }
                        clearScreen(); continue;
                    }
                    currentRoom = chosen.targetRoom;
                    roomMessage = CYAN + trFmt("rm_entered", {rooms[currentRoom].title}) + RESET;
                    bool isSpecial = rooms[currentRoom].hasTrader || rooms[currentRoom].isBossRoom
                                  || currentRoom == player.relicRoomIndex || currentRoom == player.galleryStartIndex + 3;
                    if (rooms[currentRoom].cleared && !isSpecial && (rand() % 100) < 35) {
                        Enemy ambushEnemy = createAmbushEnemy(currentRoom, rooms[currentRoom]);
                        clearScreen(); drawMap(rooms, currentRoom);
                        cout << RED << BOLD << "\n  " + trFmt("amb_warn", {ambushEnemy.name}) + "\n\n" << RESET;
                        cout << tr("amb_start");
                        while (readMenuKey() != MenuKey::Enter) {}
                        if (!startBattle(rooms, currentRoom, player, ambushEnemy)) {
                            cout << "\n" + tr("amb_ret");
                            while (readMenuKey() != MenuKey::Enter) {}
                            backToMenu = true;
                        } else roomMessage = YELLOW + trFmt("amb_won", {rooms[currentRoom].title}) + RESET;
                    }
                    break;
                } else { interactWithRoomFeature(rooms[currentRoom], roomSel, player, roomMessage); clearScreen(); }
            }
        }
    }
    return 0;
}
