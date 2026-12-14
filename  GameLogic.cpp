#include "GameLogic.h"
#include "UI.h"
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
    string invMsg = CYAN + "Выберите ячейку [↑/↓/←/→] или [1-6], [Enter] — применить." + RESET;
    clearScreen();

    while (true) {
        int healVal = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));
        int manaVal = std::max(3, (player.maxMana + 1) / 2);
        int bombDmg = (int)std::max(14.0f, std::round(player.dmg * 2.5f));

        vector<InvSlot> slots;
        if (player.potions > 0)
            slots.push_back({"Лечебное зелье", "Восстанавливает +" + to_string(healVal) + " HP.", GREEN, player.potions, 1,
                {"    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   "}});
        if (player.manaPotions > 0)
            slots.push_back({"Зелье маны", "Восстанавливает +" + to_string(manaVal) + " MP.", BLUE, player.manaPotions, 2,
                {"    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   "}});
        if (player.tpScrolls > 0)
            slots.push_back({"Свиток телепортации", "Мгновенный перенос в лагерь (вне боя).", MAGENTA, player.tpScrolls, 3,
                {"  .-----.  ", " (==[T]==) ", "  | ~ ~ |  ", "  '-----'  "}});
        if (player.bombs > 0)
            slots.push_back({"Бомба", "Наносит " + to_string(bombDmg) + " урона в бою (игнорирует уклонение!).", RED, player.bombs, 4,
                {"     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   "}});
        if (player.lockpicks > 0)
            slots.push_back({"Отмычка", "Вскрывает запертые замки и сундуки подземелья.", YELLOW, player.lockpicks, 5,
                {"    _O     ", "   | |     ", "   |_L     ", "           "}});
        while (slots.size() < 6)
            slots.push_back({"Пустая ячейка", "Свободное место в сумке.", "", 0, 0,
                {"           ", "     X     ", "   Пусто   ", "           "}});
        cout << "\033[H\033[?25l";
        printCentered(CYAN + "//===============================================================================\\\\" + RESET);
        printCentered(CYAN + "||" + RESET + YELLOW + BOLD + "                                [ СУМКА ГЕРОЯ (2x3) ]                            " + RESET + CYAN + "||" + RESET);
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
        printCentered("Выбрано: [ " + slots[sel].color + BOLD + slots[sel].name + RESET + " ] — " + slots[sel].desc);
        printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
            + (player.maxMana > 0 ? (" | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET) : "")
            + " | Урон: " + YELLOW + to_string((int)player.dmg) + RESET + " | Золото: " + YELLOW + to_string(player.gold) + "g" + RESET);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(invMsg);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(YELLOW + "[↑/↓/←/→] выбор | [Enter] применить | [M] карта подземелья | [Esc/I] закрыть" + RESET);
        cout << "\033[J";
        MenuKey k = readMenuKey();
        if (k == MenuKey::Left)  { sel = (sel % 3 == 0) ? (sel + 2) : (sel - 1); continue; }
        if (k == MenuKey::Right) { sel = (sel % 3 == 2) ? (sel - 2) : (sel + 1); continue; }
        if (k == MenuKey::Up || k == MenuKey::Down) { sel = (sel + 3) % 6; continue; }
        if (k == MenuKey::Escape || k == MenuKey::KeyI) { cout << "\033[?25h"; return usedAnyPotion ? 1 : 0; }
        if (k == MenuKey::KeyM) {
            cout << "\033[?25h"; openMapWindow(rooms, currentRoomIndex); clearScreen();
            invMsg = BLUE + "Вы сверились с картой подземелья." + RESET; continue;
        }
        if (k == MenuKey::Key1) sel = 0; else if (k == MenuKey::Key2) sel = 1; else if (k == MenuKey::Key3) sel = 2;
        else if (k == MenuKey::Key4) sel = 3; else if (k == MenuKey::Key5) sel = 4; else if (k == MenuKey::Key6) sel = 5;
        else if (k != MenuKey::Enter) continue;

        int code = slots[sel].code;
        if (code == 0) { invMsg = YELLOW + "Эта ячейка сумки пуста." + RESET; }
        else if (code == 1) {
            if (player.hp >= player.maxHp) invMsg = YELLOW + "Ваше здоровье уже на максимуме!" + RESET;
            else {
                player.potions--;
                player.hp = std::min(player.maxHp, player.hp + healVal);
                usedAnyPotion = true;
                invMsg = GREEN + "Вы выпили лечебное зелье (+" + to_string(healVal) + " HP)!" + RESET;
            }
                } else if (code == 2) {
            if (player.maxMana <= 0) invMsg = YELLOW + "У вас нет запаса маны! Это зелье пригодится для квестов." + RESET;
            else if (player.mana >= player.maxMana) invMsg = BLUE + "Ваша мана уже на максимуме!" + RESET;
            else {
                player.manaPotions--;
                player.mana = std::min(player.maxMana, player.mana + manaVal);
                usedAnyPotion = true;
                invMsg = BLUE + "Вы выпили зелье маны (+" + to_string(manaVal) + " MP)!" + RESET;
            }

        } else if (code == 3) {
            if (inBattle) invMsg = RED + "Нельзя читать свиток телепортации прямо в бою!" + RESET;
            else { player.tpScrolls--; cout << "\033[?25h"; return 3; }
        } else if (code == 4) {
            if (!inBattle) invMsg = YELLOW + "Бомбы можно бросать только во время боя!" + RESET;
            else { player.bombs--; cout << "\033[?25h"; return 2; }
        } else if (code == 5) {
            invMsg = YELLOW + "Отмычка применяется автоматически при встрече с запертым замком." + RESET;
        }
    }
}




    

int getApPrice(const Hero& p) { return 5; } // Для теста 5 gold (позже можно сделать 20 + p.apBuys * 20)


void openTrader(Hero& player) {
    struct ShopSlot {
        string name;
        string desc;
        int price;
        string color;
        vector<string> art; // 4 строки шириной 11 символов
        bool empty;
    };

    int sel = 0;
    string shopMessage = CYAN + "Добро пожаловать за прилавок! Выберите товар в ячейке." + RESET;
    clearScreen();

    while (true) {
        int potPrice = getPotionPrice(player);
        int armPrice = getArmorPrice(player);
        int wpnPrice = getWeaponPrice(player);
        int apPrice  = getApPrice(player);
        int healVal  = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));

        vector<ShopSlot> slots = {
            { "Лечебное зелье", "Восстанавливает +" + to_string(healVal) + " HP. В сумке: " + to_string(player.potions) + " шт.",
              potPrice, GREEN, { "    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   " }, false },
            { "Зелье маны", "Восстанавливает +50% MP. В сумке: " + to_string(player.manaPotions) + " шт.",
              5, BLUE, { "    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   " }, false },
            { "Свиток телепортации", "Мгновенный перенос в лагерь. В сумке: " + to_string(player.tpScrolls) + " шт.",
              1, MAGENTA, { "  .-----.  ", " (==[T]==) ", "  | ~ ~ |  ", "  '-----'  " }, false },
            { "Укрепление брони", "Навсегда +12 макс. HP и полное исцеление.",
              armPrice, YELLOW, { "  .-----.  ", "  | [+] |  ", "  \\     /  ", "   '---'   " }, false },
            { "Заточка оружия", "Навсегда увеличивает урон на +3 ед.",
              wpnPrice, RED, { "    /\\     ", "    ||     ", "   _||_    ", "    ()     " }, false },
            { "Амулет активности", "Навсегда увеличивает макс. ОД на +1.",
              apPrice, CYAN, { "    .-.    ", "   / O \\   ", "   \\___/   ", "           " }, false },
            { "Бомба", "Наносит в бою " + to_string((int)std::max(14.0f, std::round(player.dmg * 2.5f))) + " урона без промаха. В сумке: " + to_string(player.bombs) + " шт.",
              6, RED, { "     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   " }, false },
            { "Отмычка", "Вскрывает запертые двери и сундуки. В сумке: " + to_string(player.lockpicks) + " шт.",
              7, YELLOW, { "    _O     ", "   | |     ", "   |_L     ", "           " }, false }
        };

    

            cout << "\033[H\033[?25l";
        printCentered(CYAN + "//=====================================================================================================\\\\" + RESET);
        printCentered(CYAN + "||" + RESET + YELLOW + BOLD + "                                      [ ВИТРИНА ТОРГОВЦА (2x4) ]                                      " + RESET + CYAN + "||" + RESET);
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
        printCentered("Выбрано: [ " + slots[sel].color + BOLD + slots[sel].name + RESET + " ] — Цена: " + YELLOW + BOLD + priceTag + RESET
            + " | Кошелёк: " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET);
        printCentered(slots[sel].desc);
        printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
            + " | Урон: " + YELLOW + to_string((int)player.dmg) + RESET
            + " | Макс. ОД: " + CYAN + to_string(player.maxAp) + RESET);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(shopMessage);
        printCentered("──────────────────────────────────────────────────────────────────────────────────");
        printCentered(YELLOW + "Управление: [↑/↓/←/→] — выбор ячейки, [Enter] — купить, [Esc] — назад к прилавку" + RESET);
        cout << "\033[J";

        MenuKey k = readMenuKey();
        if (k == MenuKey::Left)  { sel = (sel % 4 == 0) ? (sel + 3) : (sel - 1); continue; }
        if (k == MenuKey::Right) { sel = (sel % 4 == 3) ? (sel - 3) : (sel + 1); continue; }
        if (k == MenuKey::Up || k == MenuKey::Down) { sel = (sel + 4) % 8; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }
        if (k != MenuKey::Enter) continue;

                if (slots[sel].empty) {
            shopMessage = YELLOW + "Эта полка пока пуста." + RESET;
        } else if (player.gold < slots[sel].price) {
            shopMessage = RED + "Недостаточно золота! Нужно " + to_string(slots[sel].price) + " gold." + RESET;
        } else {
            int p = slots[sel].price;
            player.gold -= p;
            player.goldSpent += p;
            if (sel == 0) {
                player.potions++;
                player.potionBuys++;
                shopMessage = GREEN + "Куплено: Лечебное зелье (-" + to_string(p) + "g)!" + RESET;
            } else if (sel == 1) {
                player.manaPotions++;
                player.manaPotionBuys++;
                shopMessage = BLUE + "Куплено: Зелье маны (-" + to_string(p) + "g)!" + RESET;
            } else if (sel == 2) {
                player.tpScrolls++;
                player.tpBuys++;
                shopMessage = MAGENTA + "Куплено: Свиток телепортации (-" + to_string(p) + "g)!" + RESET;
            } else if (sel == 3) {
                player.maxHp += 12;
                player.hp = player.maxHp;
                player.armorBuys++;
                shopMessage = GREEN + "Броня улучшена (+12 макс. HP), здоровье восстановлено!" + RESET;
            } else if (sel == 4) {
                player.dmg += 3;
                player.weaponBuys++;
                shopMessage = YELLOW + "Оружие заточено (+3 к урону)!" + RESET;
            } else if (sel == 5) {
                player.maxAp++;
                player.ap = player.maxAp;
                player.apBuys++;
                if (classUsesMana(player.hClass)) {
                    player.maxMana = player.maxAp * 2;
                    player.mana = player.maxMana;
                }
                shopMessage = CYAN + BOLD + "Амулет надет! Макс. ОД увеличены до " + to_string(player.maxAp) + "!" + RESET;
            } else if (sel == 6) {
                player.bombs++;
                shopMessage = RED + "Куплено: Бомба (-" + to_string(p) + "g)!" + RESET;
            } else if (sel == 7) {
                player.lockpicks++;
                shopMessage = YELLOW + "Куплено: Отмычка (-" + to_string(p) + "g)!" + RESET;
            }
        }
    }
}


// Вспомогательная функция проверки уклонения врага
bool isEnemyDodged(const Enemy& enemy) {
    return enemy.dodgeChance > 0 && (rand() % 100) < enemy.dodgeChance;
}

// Вспомогательная функция победы в бою
void handleBattleVictory(const vector<Room>& rooms, int currentRoomIndex, Hero& player, const Enemy& enemy) {
    clearScreen();
    drawMap(rooms, currentRoomIndex);
    cout << GREEN << BOLD << "=== ПОБЕДА В БОЮ ===" << RESET << endl << endl;
    cout << "Вы сокрушили врага: " << BOLD << enemy.name << RESET << "!" << endl << endl;
    if (enemy.goldReward > 0) {
        int goldGain = enemy.goldReward;
        if (player.hClass == HeroClass::Rogue && player.classPassive == 3) {
            goldGain = std::max(goldGain + 1, (int)std::round(goldGain * 1.10f));
        }
        player.gold += goldGain;
        cout << "Добыча: " << YELLOW << BOLD << "+" << goldGain << " gold" << RESET
             << " (Всего: " << YELLOW << player.gold << " gold" << RESET << ")" << endl;
    }
    bool canRegenMana = (player.hClass == HeroClass::Mage)
                     || (player.hClass == HeroClass::DarkKnight && player.classPassive == 4)
                     || (player.maxMana > 0 && player.hClass != HeroClass::DarkKnight);
    if (canRegenMana && player.mana < player.maxMana) {
        player.mana = std::min(player.maxMana, player.mana + 1);
        cout << "Восстановление маны: " << BLUE << BOLD << "+1 MP" << RESET
             << " (Текущая мана: " << BLUE << player.mana << "/" << player.maxMana << RESET << ")" << endl;
    }
}

    


    


// Создание врага для повторной засады в уже зачищенной комнате
Enemy createAmbushEnemy(int roomIndex, const Room& room) {
    // Базируемся на оригинальном враге комнаты, но ослабляем его (75% HP, 85% урона, 40% золота)
    float ambushHp   = std::max(15.0f, std::round(room.enemy.maxHp * 0.75f));
    float ambushDmg  = std::max(4.0f,  std::round(room.enemy.dmg * 0.85f));
    int ambushGold   = std::max(3,     static_cast<int>(room.enemy.goldReward * 0.4f));

    // Можно слегка разнообразить названия или оставить оригинальный тип врага с пометкой
    return Enemy(room.enemy.name, ambushHp, ambushDmg, ambushGold, room.enemy.dodgeChance);
}


// Функция проведения боя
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


    string battleLog = CYAN + "Бой начался! Переключайте вкладки [Tab] или [1-3], выбирайте ячейку [←/→]." + RESET;
    int activeTab = 2; // 0 = Карта, 1 = Инвентарь, 2 = Скиллы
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
                if (player.potions > 0) cards.push_back({"Лечебное зелье", "Восстанавливает +" + to_string(hVal) + " HP (1 ОД).", "x" + to_string(player.potions), GREEN, 11, {"    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   "}});
                if (player.manaPotions > 0) cards.push_back({"Зелье маны", "Восстанавливает +" + to_string(mVal) + " MP (1 ОД).", "x" + to_string(player.manaPotions), BLUE, 12, {"    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   "}});
                if (player.bombs > 0) cards.push_back({"Бомба", "Взрыв на " + to_string(bVal) + " урона без промаха (1 ОД).", "x" + to_string(player.bombs), RED, 13, {"     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   "}});
                while (cards.size() < 4) cards.push_back({"Пусто", "Нет доступного расходуемого предмета.", "   ", "", 0, {"           ", "     X     ", "   Пусто   ", "           "}});
            }else if (activeTab == 2) {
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
                padBox("Выбрано: [ " + cards[slotSel].color + BOLD + cards[slotSel].name + RESET + " ] — " + cards[slotSel].desc);
            }
            printCentered(CYAN + "||  " + RESET + "Лог: " + battleLog + string(std::max(0, 79 - getVisibleLength(battleLog)), ' ') + CYAN + "||" + RESET);
            printCentered(CYAN + "\\\\======================================================================================//" + RESET);
            printCentered(YELLOW + "[Tab] или [1/2/3] — вкладки | [←/→] — выбор ячейки | [Enter] — применить" + RESET);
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
                        if (chosenAction == 0) { battleLog = YELLOW + "Эта ячейка сумки пуста." + RESET; }
            else if (chosenAction == 11) {
                int hVal = (int)std::max(player.heal, std::round(player.maxHp * 0.35f));
                if (player.hp >= player.maxHp) battleLog = YELLOW + "Здоровье уже на максимуме!" + RESET;
                else { player.potions--; player.ap--; player.hp = std::min(player.maxHp, player.hp + hVal); battleLog = GREEN + "Выпито зелье здоровья (+" + to_string(hVal) + " HP)!" + RESET; }
            
                } else if (chosenAction == 12) {
                int mVal = std::max(3, (player.maxMana + 1) / 2);
                if (player.maxMana <= 0) battleLog = YELLOW + "У вас нет запаса маны!" + RESET;
                else if (player.mana >= player.maxMana) battleLog = BLUE + "Мана уже на максимуме!" + RESET;
                else { player.manaPotions--; player.ap--; player.mana = std::min(player.maxMana, player.mana + mVal); battleLog = BLUE + "Выпито зелье маны (+" + to_string(mVal) + " MP)!" + RESET; }
                
            } else if (chosenAction == 13) {
                float bDmg = std::max(14.0f, std::round(player.dmg * 2.5f));
                player.bombs--; player.ap--; enemy.hp -= bDmg;
                playHitAnim(true, "BOOM -" + to_string((int)bDmg) + "!");
                battleLog = RED + BOLD + "ВЗРЫВ БОМБЫ! Нанесено " + to_string((int)bDmg) + " урона без промаха!" + RESET;
                        } else if (chosenAction >= 1 && chosenAction <= 5) {
                string popText = "";
                if (executeClassSkill(player, enemy, ctx, chosenAction, battleLog, popText)) {
                    playHitAnim(true, popText);
                }
            } else if (chosenAction == 6) break;

            
        }
        cout << "\033[?25h";

        
                if (enemy.hp <= 0) { handleBattleVictory(rooms, currentRoomIndex, player, enemy); return true; }
        float rawDmg = enemy.dmg;
        if (player.hClass == HeroClass::DarkKnight && player.classPassive == 1) rawDmg *= 1.5f;
        float totalMitigation = std::min(0.85f, ctx.shieldReduction + player.baseArmor);
        float inc = (totalMitigation > 0.0f) ? std::max(1.0f, std::round(rawDmg * (1.0f - totalMitigation))) : std::round(rawDmg);

        if ((rand() % 100) < getHeroTotalDodge(player, ctx)) { playHitAnim(false, "УКЛОНЕНИЕ!"); battleLog = CYAN + "Вы уклонились от атаки врага!" + RESET; }
        else { player.hp -= inc; playHitAnim(false, "-" + to_string((int)inc) + "!"); battleLog = enemy.name + " наносит вам " + RED + to_string((int)inc) + RESET + " урона!"; }
        if (player.hp <= 0) { clearScreen(); drawMap(rooms, currentRoomIndex); cout << RED << BOLD << "      ВЫ ПОГИБЛИ В БОЮ!" << RESET << endl; return false; }
        onHeroTurnEnd(player, ctx);
    }
    return true;
}


     




// Функция выбора награды после победы
void chooseReward(Hero& player, float armorBonus, float armsBonus) {
    bool hasAmuletoffer = ((rand() % 100) < 35); // 35% шанс на редкий амулет в сундуке

    cout << YELLOW << " ______                   /\\" << endl;
    cout << "|\\\\    |                 / /" << endl;
    cout << "|  \\\\  |                / /" << endl;
    cout << "|   \\\\ |               / /" << endl;
    cout << "\\    \\\\/             +===+" << endl;
    cout << " \\    /               //" << endl;
    cout << "  \\__/               (_)" << RESET << endl;

    if (hasAmuletoffer) {
        cout << CYAN << BOLD << "✨ РЕДКАЯ НАХОДКА! Среди трофеев блестит Амулет активности!" << RESET << endl;
    }

    cout << "Вы можете взять награду (" << YELLOW << "1" << RESET << ") или оставить её (" << CYAN << "2" << RESET << "): ";
    int act = getSafeInput();

    if (act == 1) {
        cout << endl;
        cout << "Взять броню (" << GREEN << "1" << RESET << "): " << GREEN << "+" << armorBonus << RESET << " к макс. здоровью" << endl;
        cout << "Взять оружие (" << RED << "2" << RESET << "): " << RED << "+" << armsBonus << RESET << " к урону" << endl;
        if (hasAmuletoffer) {
            cout << "Взять реликвию (" << CYAN << BOLD << "3" << RESET << "): " << CYAN << "+1 к макс. ОД (Амулет активности)" << RESET << endl;
        }
        cout << "Ваш выбор: ";
        act = getSafeInput();

        if (act == 1) {
            player.maxHp += armorBonus;
            player.hp = player.maxHp;
            cout << GREEN << "\nВы надели новую броню! Здоровье полностью восстановлено." << RESET << endl;
        } else if (act == 3 && hasAmuletoffer) {
            player.maxAp++;
            player.ap = player.maxAp;
            cout << CYAN << BOLD << "\nВы надели Амулет активности! Теперь у вас " << player.maxAp << " ОД за ход!" << RESET << endl;
        } else {
            player.dmg += armsBonus;
            cout << YELLOW << "\nВы вооружились новым клинком! Урон увеличен." << RESET << endl;
        }
        cout << "Нажмите 1, чтобы продолжить: ";
        getSafeInput();
    }
}


                                   
                                          
                                          
                                      
                                            
                                            
                                           
                       