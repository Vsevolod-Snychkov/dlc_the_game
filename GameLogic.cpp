#include "GameLogic.h"
#include "UI.h"
#include "Localization.h"
#include <iostream>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <thread>
#include <chrono>
#include "classes/ClassManager.h"

using namespace std;

int getPotionPrice(const Hero& p) { return 8 + p.potionBuys * 4; }
int getArmorPrice(const Hero& p)  { return 15 + p.armorBuys * 10 + (p.armorBuys * p.armorBuys * 2); }
int getWeaponPrice(const Hero& p) { return 15 + p.weaponBuys * 12 + (p.weaponBuys * p.weaponBuys * 3); }

int openInventory(Hero& player, const vector<Room>& rooms, int currentRoomIndex, bool inBattle) {
    struct InvSlot {
        string name, desc, color;
        int count, code;
        vector<string> art;
    };
    int sel = 0;
    bool usedAnyPotion = false;
    string invMsg = CYAN + tr("inv_hint") + RESET;
    clearScreen();

    while (true) {
        int healVal = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));
        int manaVal = std::max(3, (player.maxMana + 1) / 2);
        int bombDmg = (int)std::max(14.0f, std::round(player.dmg * 2.5f));

        vector<InvSlot> slots;
        if (player.potions > 0)
            slots.push_back({tr("item_hp_name"), trFmt("item_hp_desc", {to_string(healVal)}), GREEN, player.potions, 1,
                {"    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   "}});
        if (player.manaPotions > 0)
            slots.push_back({tr("item_mp_name"), trFmt("item_mp_desc", {to_string(manaVal)}), BLUE, player.manaPotions, 2,
                {"    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   "}});
        if (player.tpScrolls > 0)
            slots.push_back({tr("item_tp_name"), tr("item_tp_desc"), MAGENTA, player.tpScrolls, 3,
                {"  .-----.  ", " (==[T]==) ", "  | ~ ~ |  ", "  '-----'  "}});
        if (player.bombs > 0)
            slots.push_back({tr("item_bomb_name"), trFmt("item_bomb_desc", {to_string(bombDmg)}), RED, player.bombs, 4,
                {"     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   "}});
        if (player.lockpicks > 0)
            slots.push_back({tr("item_lockpick_name"), tr("item_lockpick_desc"), YELLOW, player.lockpicks, 5,
                {"    _O     ", "   | |     ", "   |_L     ", "           "}});
        string emptyArt = tr("item_empty_art");
        int ePad = std::max(0, 11 - getVisibleLength(emptyArt));
        string emptyArtLine = string(ePad / 2, ' ') + emptyArt + string(ePad - ePad / 2, ' ');
        while (slots.size() < 6)
            slots.push_back({tr("item_empty_name"), tr("item_empty_desc"), "", 0, 0,
                {"           ", "     X     ", emptyArtLine, "           "}});

        cout << "\033[H\033[?25l";
        string invTitle = tr("inv_title");
        int tPad = std::max(0, 81 - getVisibleLength(invTitle));
        printCentered(CYAN + "//===============================================================================\\\\" + RESET);
        printCentered(CYAN + "||" + RESET + YELLOW + BOLD + string(tPad / 2, ' ') + invTitle + string(tPad - tPad / 2, ' ') + RESET + CYAN + "||" + RESET);
        for (int row = 0; row < 2; row++) {
            string tL = "      ", m0 = "      ", m1 = "      ", m2 = "      ", m3 = "      ", bL = "      ";
            for (int col = 0; col < 3; col++) {
                int idx = row * 3 + col;
                bool act = (idx == sel);
                string bc = act ? (CYAN + BOLD) : (slots[idx].code == 0 ? "" : slots[idx].color);
                string cnt = (slots[idx].count > 0) ? ("x" + to_string(slots[idx].count)) : "   ";
                int ld = (11 - (int)cnt.size()) / 2, rd = 11 - (int)cnt.size() - ld;
                string gap = (col < 2) ? "             " : "     ";
                tL += (act ? (CYAN + BOLD + " ____ ▼ ____ " + RESET) : (bc + " ____   ____ " + RESET)) + gap;
                m0 += bc + "|" + RESET + slots[idx].color + slots[idx].art[0] + RESET + bc + "|" + RESET + gap;
                m1 += bc + "|" + RESET + slots[idx].color + slots[idx].art[1] + RESET + bc + "|" + RESET + gap;
                m2 += bc + "|" + RESET + slots[idx].color + slots[idx].art[2] + RESET + bc + "|" + RESET + gap;
                m3 += bc + "|" + RESET + slots[idx].color + slots[idx].art[3] + RESET + bc + "|" + RESET + gap;
                bL += bc + "|" + string(ld, '_') + RESET + YELLOW + BOLD + cnt + RESET + bc + string(rd, '_') + "|" + RESET + gap;
            }
            printCentered(CYAN + "||                                                                               ||" + RESET);
            printCentered(CYAN + "||" + RESET + tL + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + m0 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + m1 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + m2 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + m3 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + bL + CYAN + "||" + RESET);
        }
        printCentered(CYAN + "||                                                                               ||" + RESET);
        printCentered(CYAN + "\\\\===============================================================================//" + RESET);
        cout << endl;
        printCentered(tr("inv_selected") + "[ " + slots[sel].color + BOLD + slots[sel].name + RESET + " ] — " + slots[sel].desc);
        printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
            + (player.maxMana > 0 ? (" | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET) : "")
            + " | " + tr("inv_dmg") + ": " + YELLOW + to_string((int)player.dmg) + RESET + " | " + tr("inv_gold") + ": " + YELLOW + to_string(player.gold) + "g" + RESET);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(invMsg);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(YELLOW + tr("inv_controls") + RESET);
        cout << "\033[J";
        MenuKey k = readMenuKey();
        if (k == MenuKey::Left)  { sel = (sel % 3 == 0) ? (sel + 2) : (sel - 1); continue; }
        if (k == MenuKey::Right) { sel = (sel % 3 == 2) ? (sel - 2) : (sel + 1); continue; }
        if (k == MenuKey::Up || k == MenuKey::Down) { sel = (sel + 3) % 6; continue; }
        if (k == MenuKey::Escape || k == MenuKey::KeyI) { cout << "\033[?25h"; return usedAnyPotion ? 1 : 0; }
        if (k == MenuKey::KeyM) {
            cout << "\033[?25h"; openMapWindow(rooms, currentRoomIndex); clearScreen();
            invMsg = BLUE + tr("inv_map_checked") + RESET; continue;
        }
        if (k == MenuKey::Key1) sel = 0; else if (k == MenuKey::Key2) sel = 1; else if (k == MenuKey::Key3) sel = 2;
        else if (k == MenuKey::Key4) sel = 3; else if (k == MenuKey::Key5) sel = 4; else if (k == MenuKey::Key6) sel = 5;
        else if (k != MenuKey::Enter) continue;

        int code = slots[sel].code;
        if (code == 0) { invMsg = YELLOW + tr("inv_empty_msg") + RESET; }
        else if (code == 1) {
            if (player.hp >= player.maxHp) invMsg = YELLOW + tr("inv_hp_full") + RESET;
            else {
                player.potions--;
                player.hp = std::min(player.maxHp, player.hp + healVal);
                usedAnyPotion = true;
                invMsg = GREEN + trFmt("inv_hp_used", {to_string(healVal)}) + RESET;
            }
        } else if (code == 2) {
            if (player.maxMana <= 0) invMsg = YELLOW + tr("inv_no_mana") + RESET;
            else if (player.mana >= player.maxMana) invMsg = BLUE + tr("inv_mp_full") + RESET;
            else {
                player.manaPotions--;
                player.mana = std::min(player.maxMana, player.mana + manaVal);
                usedAnyPotion = true;
                invMsg = BLUE + trFmt("inv_mp_used", {to_string(manaVal)}) + RESET;
            }
        } else if (code == 3) {
            if (inBattle) invMsg = RED + tr("inv_tp_in_battle") + RESET;
            else { player.tpScrolls--; cout << "\033[?25h"; return 3; }
        } else if (code == 4) {
            if (!inBattle) invMsg = YELLOW + tr("inv_bomb_out_battle") + RESET;
            else { player.bombs--; cout << "\033[?25h"; return 2; }
        } else if (code == 5) {
            invMsg = YELLOW + tr("inv_lockpick_info") + RESET;
        }
    }
}

int getApPrice(const Hero& p) { return 5; }

void openTrader(Hero& player) {
    struct ShopSlot {
        string name;
        string desc;
        int price;
        string color;
        vector<string> art;
        bool empty;
    };

    int sel = 0;
    string shopMessage = CYAN + tr("shop_welcome") + RESET;
    clearScreen();

    while (true) {
        int potPrice = getPotionPrice(player);
        int armPrice = getArmorPrice(player);
        int wpnPrice = getWeaponPrice(player);
        int apPrice  = getApPrice(player);
        int healVal  = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));
        int bombDmg  = (int)std::max(14.0f, std::round(player.dmg * 2.5f));

        vector<ShopSlot> slots = {
            { tr("item_hp_name"), trFmt("shop_hp_desc", {to_string(healVal), to_string(player.potions)}),
              potPrice, GREEN, { "    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   " }, false },
            { tr("item_mp_name"), trFmt("shop_mp_desc", {to_string(player.manaPotions)}),
              5, BLUE, { "    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   " }, false },
            { tr("item_tp_name"), trFmt("shop_tp_desc", {to_string(player.tpScrolls)}),
              1, MAGENTA, { "  .-----.  ", " (==[T]==) ", "  | ~ ~ |  ", "  '-----'  " }, false },
            { tr("shop_arm_name"), tr("shop_arm_desc"),
              armPrice, YELLOW, { "  .-----.  ", "  | [+] |  ", "  \\     /  ", "   '---'   " }, false },
            { tr("shop_wpn_name"), tr("shop_wpn_desc"),
              wpnPrice, RED, { "    /\\     ", "    ||     ", "   _||_    ", "    ()     " }, false },
            { tr("shop_ap_name"), tr("shop_ap_desc"),
              apPrice, CYAN, { "    .-.    ", "   / O \\   ", "   \\___/   ", "           " }, false },
            { tr("item_bomb_name"), trFmt("shop_bomb_desc", {to_string(bombDmg), to_string(player.bombs)}),
              6, RED, { "     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   " }, false },
            { tr("item_lockpick_name"), trFmt("shop_lockpick_desc", {to_string(player.lockpicks)}),
              7, YELLOW, { "    _O     ", "   | |     ", "   |_L     ", "           " }, false }
        };

        cout << "\033[H\033[?25l";
        string sTitle = tr("shop_title");
        int sPad = std::max(0, 103 - getVisibleLength(sTitle));
        printCentered(CYAN + "//=====================================================================================================\\\\" + RESET);
        printCentered(CYAN + "||" + RESET + YELLOW + BOLD + string(sPad / 2, ' ') + sTitle + string(sPad - sPad / 2, ' ') + RESET + CYAN + "||" + RESET);
        printCentered(CYAN + "||                                                                                                     ||" + RESET);
        for (int row = 0; row < 2; row++) {
            string topLine = "     ", mid0 = "     ", mid1 = "     ", mid2 = "     ", mid3 = "     ", botLine = "     ";
            for (int col = 0; col < 4; col++) {
                int idx = row * 4 + col;
                bool active = (idx == sel);
                string bCol = active ? (CYAN + BOLD) : (slots[idx].empty ? "" : slots[idx].color);
                string topMark = active ? (CYAN + BOLD + " ____ ▼ ____ " + RESET) : (bCol + " ____   ____ " + RESET);

                string priceStr = slots[idx].empty ? "   " : (to_string(slots[idx].price) + "g");
                int leftDash = (11 - (int)priceStr.size()) / 2;
                int rightDash = 11 - (int)priceStr.size() - leftDash;
                string botMark = bCol + "|" + string(leftDash, '_') + RESET + YELLOW + BOLD + priceStr + RESET
                               + bCol + string(rightDash, '_') + "|" + RESET;

                string gap = (col < 3) ? "             " : "     ";
                topLine += topMark + gap;
                mid0 += bCol + "|" + RESET + slots[idx].color + slots[idx].art[0] + RESET + bCol + "|" + RESET + gap;
                mid1 += bCol + "|" + RESET + slots[idx].color + slots[idx].art[1] + RESET + bCol + "|" + RESET + gap;
                mid2 += bCol + "|" + RESET + slots[idx].color + slots[idx].art[2] + RESET + bCol + "|" + RESET + gap;
                mid3 += bCol + "|" + RESET + slots[idx].color + slots[idx].art[3] + RESET + bCol + "|" + RESET + gap;
                botLine += botMark + gap;
            }
            printCentered(CYAN + "||" + RESET + topLine + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + mid0 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + mid1 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + mid2 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + mid3 + CYAN + "||" + RESET);
            printCentered(CYAN + "||" + RESET + botLine + CYAN + "||" + RESET);
            printCentered(CYAN + "||                                                                                                     ||" + RESET);
        }
        printCentered(CYAN + "\\\\=====================================================================================================//" + RESET);
        cout << endl;
        string priceTag = slots[sel].empty ? "—" : (to_string(slots[sel].price) + " gold");
        printCentered(tr("shop_selected") + "[ " + slots[sel].color + BOLD + slots[sel].name + RESET + " ] — " + tr("shop_price") + ": " + YELLOW + BOLD + priceTag + RESET
            + " | " + tr("shop_wallet") + ": " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET);
        printCentered(slots[sel].desc);
        printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
            + " | " + tr("inv_dmg") + ": " + YELLOW + to_string((int)player.dmg) + RESET
            + " | " + tr("shop_max_ap") + ": " + CYAN + to_string(player.maxAp) + RESET);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(shopMessage);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(YELLOW + tr("shop_controls") + RESET);
        cout << "\033[J";
        MenuKey k = readMenuKey();
        if (k == MenuKey::Left)  { sel = (sel % 4 == 0) ? (sel + 3) : (sel - 1); continue; }
        if (k == MenuKey::Right) { sel = (sel % 4 == 3) ? (sel - 3) : (sel + 1); continue; }
        if (k == MenuKey::Up || k == MenuKey::Down) { sel = (sel + 4) % 8; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }
        if (k != MenuKey::Enter) continue;

        if (slots[sel].empty) {
            shopMessage = YELLOW + tr("shop_empty_shelf") + RESET;
        } else if (player.gold < slots[sel].price) {
            shopMessage = RED + trFmt("shop_no_gold", {to_string(slots[sel].price)}) + RESET;
        } else {
            int p = slots[sel].price;
            player.gold -= p;
            player.goldSpent += p;
            if (sel == 0) { player.potions++; player.potionBuys++; shopMessage = GREEN + trFmt("shop_bought_hp", {to_string(p)}) + RESET; }
            else if (sel == 1) { player.manaPotions++; player.manaPotionBuys++; shopMessage = BLUE + trFmt("shop_bought_mp", {to_string(p)}) + RESET; }
            else if (sel == 2) { player.tpScrolls++; player.tpBuys++; shopMessage = MAGENTA + trFmt("shop_bought_tp", {to_string(p)}) + RESET; }
            else if (sel == 3) { player.maxHp += 12; player.hp = player.maxHp; player.armorBuys++; shopMessage = GREEN + tr("shop_bought_arm") + RESET; }
            else if (sel == 4) { player.dmg += 3; player.weaponBuys++; shopMessage = YELLOW + tr("shop_bought_wpn") + RESET; }
            else if (sel == 5) {
                player.maxAp++; player.ap = player.maxAp; player.apBuys++;
                if (classUsesMana(player.hClass)) { player.maxMana = player.maxAp * 2; player.mana = player.maxMana; }
                shopMessage = CYAN + BOLD + trFmt("shop_bought_ap", {to_string(player.maxAp)}) + RESET;
            }
            else if (sel == 6) { player.bombs++; shopMessage = RED + trFmt("shop_bought_bomb", {to_string(p)}) + RESET; }
            else if (sel == 7) { player.lockpicks++; shopMessage = YELLOW + trFmt("shop_bought_lockpick", {to_string(p)}) + RESET; }
        }
    }
}

bool isEnemyDodged(const Enemy& enemy) {
    return enemy.dodgeChance > 0 && (rand() % 100) < enemy.dodgeChance;
}

void handleBattleVictory(const vector<Room>& rooms, int currentRoomIndex, Hero& player, const Enemy& enemy) {
    clearScreen();
    drawMap(rooms, currentRoomIndex);
    cout << GREEN << BOLD << tr("btl_victory_hdr") << RESET << endl << endl;
    cout << trFmt("btl_victory_slain", {BOLD + enemy.name + RESET}) << endl << endl;
    if (enemy.goldReward > 0) {
        int goldGain = enemy.goldReward;
        if (player.hClass == HeroClass::Rogue && player.classPassive == 3)
            goldGain = std::max(goldGain + 1, (int)std::round(goldGain * 1.10f));
        player.gold += goldGain;
        cout << trFmt("btl_victory_gold", {YELLOW + BOLD + "+" + to_string(goldGain) + " gold" + RESET, YELLOW + to_string(player.gold) + " gold" + RESET}) << endl;
    }
    bool canRegenMana = (player.hClass == HeroClass::Mage)
                     || (player.hClass == HeroClass::DarkKnight && player.classPassive == 4)
                     || (player.maxMana > 0 && player.hClass != HeroClass::DarkKnight);
    if (canRegenMana && player.mana < player.maxMana) {
        player.mana = std::min(player.maxMana, player.mana + 1);
        cout << trFmt("btl_victory_mana", {BLUE + BOLD + "+1 MP" + RESET, BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET}) << endl;
    }
}

Enemy createAmbushEnemy(int roomIndex, const Room& room) {
    float ambushHp   = std::max(15.0f, std::round(room.enemy.maxHp * 0.75f));
    float ambushDmg  = std::max(4.0f,  std::round(room.enemy.dmg * 0.85f));
    int ambushGold   = std::max(3,     static_cast<int>(room.enemy.goldReward * 0.4f));
    return Enemy(room.enemy.name, ambushHp, ambushDmg, ambushGold, room.enemy.dodgeChance);
}

bool startBattle(const vector<Room>& rooms, int currentRoomIndex, Hero& player, Enemy enemy) {
    auto playHitAnim = [&](bool heroAttacks, const string& pop) {
        auto renderFrame = [&](int state, const string& text) {
            cout << "\033[H\033[?25l";
            drawBattleArena(player, enemy, state, text);
            printCentered(CYAN + "\\\\======================================================================================//" + RESET);
            cout << "\033[J" << flush;
        };
        renderFrame(heroAttacks ? 1 : 0, "");
        std::this_thread::sleep_for(std::chrono::milliseconds(220));
        renderFrame(heroAttacks ? 2 : 3, pop);
        std::this_thread::sleep_for(std::chrono::milliseconds(420));
        renderFrame(0, "");
        std::this_thread::sleep_for(std::chrono::milliseconds(180));
        clearScreen();
    };

    string battleLog = CYAN + tr("btl_start_log") + RESET;
    int activeTab = 2;
    int slotSel = 0;

    BattleContext ctx;
    while (enemy.hp > 0 && player.hp > 0) {
        player.ap = player.maxAp;
        clearScreen();

        while (player.ap > 0 && enemy.hp > 0) {
            cout << "\033[H\033[?25l";
            drawBattleArena(player, enemy, 0, "");

            vector<SkillCard> cards;
            if (activeTab == 0) {
                drawCompactMap(rooms, currentRoomIndex);
            } else if (activeTab == 1) {
                int hVal = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));
                int mVal = std::max(3, (player.maxMana + 1) / 2);
                int bVal = (int)std::max(14.0f, std::round(player.dmg * 2.5f));
                if (player.potions > 0) cards.push_back({tr("item_hp_name"), trFmt("btl_inv_hp_desc", {to_string(hVal)}), "x" + to_string(player.potions), GREEN, 11, {"    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   "}});
                if (player.manaPotions > 0) cards.push_back({tr("item_mp_name"), trFmt("btl_inv_mp_desc", {to_string(mVal)}), "x" + to_string(player.manaPotions), BLUE, 12, {"    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   "}});
                if (player.bombs > 0) cards.push_back({tr("item_bomb_name"), trFmt("btl_inv_bomb_desc", {to_string(bVal)}), "x" + to_string(player.bombs), RED, 13, {"     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   "}});
                string empArt = tr("item_empty_art");
                int ep = std::max(0, 11 - getVisibleLength(empArt));
                string empLine = string(ep / 2, ' ') + empArt + string(ep - ep / 2, ' ');
                while (cards.size() < 4) cards.push_back({tr("btl_inv_empty_name"), tr("btl_inv_empty_desc"), "   ", "", 0, {"           ", "     X     ", empLine, "           "}});
            } else if (activeTab == 2) {
                cards = getClassSkillCards(player, ctx);
            }
            if (activeTab != 0) {
                int cnt = (int)cards.size();
                if (slotSel >= cnt) slotSel = 0;
                string gap = (cnt >= 5) ? "   " : "        ";
                string tL = (cnt >= 5) ? " " : "   ";
                string m0 = tL, m1 = tL, m2 = tL, m3 = tL, bL = tL;
                for (int c = 0; c < cnt; c++) {
                    bool act = (c == slotSel);
                    string bc = act ? (CYAN + BOLD) : (cards[c].code == 0 ? "" : cards[c].color);
                    int ld = std::max(0, (11 - getVisibleLength(cards[c].tag)) / 2);
                    int rd = std::max(0, 11 - getVisibleLength(cards[c].tag) - ld);
                    string sp = (c + 1 < cnt) ? gap : "";
                    tL += (act ? (CYAN + BOLD + " ____ ▼ ____ " + RESET) : (bc + " ____   ____ " + RESET)) + sp;
                    m0 += bc + "|" + RESET + cards[c].color + cards[c].art[0] + RESET + bc + "|" + RESET + sp;
                    m1 += bc + "|" + RESET + cards[c].color + cards[c].art[1] + RESET + bc + "|" + RESET + sp;
                    m2 += bc + "|" + RESET + cards[c].color + cards[c].art[2] + RESET + bc + "|" + RESET + sp;
                    m3 += bc + "|" + RESET + cards[c].color + cards[c].art[3] + RESET + bc + "|" + RESET + sp;
                    bL += bc + "|" + string(ld, '_') + RESET + YELLOW + BOLD + cards[c].tag + RESET + bc + string(rd, '_') + "|" + RESET + sp;
                }
                auto padBox = [](const string& s) {
                    printCentered(CYAN + "||  " + RESET + s + string(std::max(0, 84 - getVisibleLength(s)), ' ') + CYAN + "||" + RESET);
                };
                padBox(tL); padBox(m0); padBox(m1); padBox(m2); padBox(m3); padBox(bL);
                padBox(tr("inv_selected") + "[ " + cards[slotSel].color + BOLD + cards[slotSel].name + RESET + " ] — " + cards[slotSel].desc);
            }
            printCentered(CYAN + "||  " + RESET + tr("btl_log_prefix") + battleLog + string(std::max(0, 79 - getVisibleLength(battleLog)), ' ') + CYAN + "||" + RESET);
            printCentered(CYAN + "\\\\======================================================================================//" + RESET);
            printCentered(YELLOW + tr("btl_controls") + RESET);
            cout << "\033[J" << flush;

            MenuKey bk = readMenuKey();
            if (bk == MenuKey::Tab) { activeTab = (activeTab + 1) % 3; slotSel = 0; clearScreen(); continue; }
            if (bk == MenuKey::Key1) { activeTab = 0; clearScreen(); continue; }
            if (bk == MenuKey::Key2) { activeTab = 1; slotSel = 0; clearScreen(); continue; }
            if (bk == MenuKey::Key3) { activeTab = 2; slotSel = 0; clearScreen(); continue; }
            if (activeTab == 0) {
                if (bk == MenuKey::Right) { activeTab = 1; slotSel = 0; clearScreen(); }
                else if (bk == MenuKey::Left) { activeTab = 2; slotSel = 0; clearScreen(); }
                continue;
            }
            int cnt = (int)cards.size();
            if (bk == MenuKey::Left)  { slotSel = (slotSel + cnt - 1) % cnt; continue; }
            if (bk == MenuKey::Right) { slotSel = (slotSel + 1) % cnt; continue; }
            if (bk != MenuKey::Enter) continue;
            int chosenAction = cards[slotSel].code;
            if (chosenAction == 0) { battleLog = YELLOW + tr("inv_empty_msg") + RESET; }
            else if (chosenAction == 11) {
                int hVal = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));
                if (player.hp >= player.maxHp) battleLog = YELLOW + tr("inv_hp_full") + RESET;
                else { player.potions--; player.ap--; player.hp = std::min(player.maxHp, player.hp + hVal); battleLog = GREEN + trFmt("btl_hp_used", {to_string(hVal)}) + RESET; }
            } else if (chosenAction == 12) {
                int mVal = std::max(3, (player.maxMana + 1) / 2);
                if (player.maxMana <= 0) battleLog = YELLOW + tr("btl_no_mana") + RESET;
                else if (player.mana >= player.maxMana) battleLog = BLUE + tr("inv_mp_full") + RESET;
                else { player.manaPotions--; player.ap--; player.mana = std::min(player.maxMana, player.mana + mVal); battleLog = BLUE + trFmt("btl_mp_used", {to_string(mVal)}) + RESET; }
            } else if (chosenAction == 13) {
                float bDmg = std::max(14.0f, std::round(player.dmg * 2.5f));
                player.bombs--; player.ap--; enemy.hp -= bDmg;
                playHitAnim(true, "BOOM -" + to_string((int)bDmg) + "!");
                battleLog = RED + BOLD + trFmt("btl_bomb_hit", {to_string((int)bDmg)}) + RESET;
            } else if (chosenAction >= 1 && chosenAction <= 5) {
                string popText = "";
                if (executeClassSkill(player, enemy, ctx, chosenAction, battleLog, popText)) playHitAnim(true, popText);
            } else if (chosenAction == 6) break;
        }
        cout << "\033[?25h";

        if (enemy.hp <= 0) { handleBattleVictory(rooms, currentRoomIndex, player, enemy); return true; }
        float rawDmg = enemy.dmg;
        if (player.hClass == HeroClass::DarkKnight && player.classPassive == 1) rawDmg *= 1.5f;
        float totalMitigation = std::min(0.85f, ctx.shieldReduction + player.baseArmor);
        float inc = (totalMitigation > 0.0f) ? std::max(1.0f, std::round(rawDmg * (1.0f - totalMitigation))) : std::round(rawDmg);

        if ((rand() % 100) < getHeroTotalDodge(player, ctx)) { playHitAnim(false, tr("dodge_pop")); battleLog = CYAN + tr("btl_hero_dodged") + RESET; }
        else { player.hp -= inc; playHitAnim(false, "-" + to_string((int)inc) + "!"); battleLog = trFmt("btl_enemy_hit", {enemy.name, RED + to_string((int)inc) + RESET}); }
        if (player.hp <= 0) { clearScreen(); drawMap(rooms, currentRoomIndex); cout << RED << BOLD << "      " + tr("btl_defeat") << RESET << endl; return false; }
        onHeroTurnEnd(player, ctx);
    }
    return true;
}

void chooseReward(Hero& player, float armorBonus, float armsBonus) {
    bool hasAmuletoffer = ((rand() % 100) < 35);
    cout << YELLOW << " ______                   /\\" << endl;
    cout << "|\\\\    |                 / /" << endl;
    cout << "|  \\\\  |                / /" << endl;
    cout << "|   \\\\ |               / /" << endl;
    cout << "\\    \\\\/             +===+" << endl;
    cout << " \\    /               //" << endl;
    cout << "  \\__/               (_)" << RESET << endl;

    if (hasAmuletoffer) cout << CYAN << BOLD << tr("rew_rare_amulet") << RESET << endl;
    cout << trFmt("rew_take_prompt", {YELLOW + "1" + RESET, CYAN + "2" + RESET});
    int act = getSafeInput();

    if (act == 1) {
        cout << endl;
        cout << trFmt("rew_opt_armor", {GREEN + "1" + RESET, GREEN + "+" + to_string((int)armorBonus) + RESET}) << endl;
        cout << trFmt("rew_opt_weapon", {RED + "2" + RESET, RED + "+" + to_string((int)armsBonus) + RESET}) << endl;
        if (hasAmuletoffer) cout << trFmt("rew_opt_relic", {CYAN + BOLD + "3" + RESET, CYAN + tr("rew_relic_bonus") + RESET}) << endl;
        cout << tr("rew_your_choice");
        act = getSafeInput();

        if (act == 1) {
            player.maxHp += armorBonus; player.hp = player.maxHp;
            cout << GREEN << "\n" + tr("rew_got_armor") << RESET << endl;
        } else if (act == 3 && hasAmuletoffer) {
            player.maxAp++; player.ap = player.maxAp;
            cout << CYAN << BOLD << "\n" + trFmt("rew_got_relic", {to_string(player.maxAp)}) << RESET << endl;
        } else {
            player.dmg += armsBonus;
            cout << YELLOW << "\n" + tr("rew_got_weapon") << RESET << endl;
        }
        cout << tr("rew_continue");
        getSafeInput();
    }
}
