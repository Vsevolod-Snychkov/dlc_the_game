#include "SaveSystem.h"
#include "UI.h"
#include <iostream>
#include <fstream>
#include <cstdio>
#include <cmath>
#include "classes/ClassManager.h"


using namespace std;

// Вспомогательная функция формирования имени файла для слота (1..4)
string getSlotFileName(int slotIndex) {
    return "save_slot_" + to_string(slotIndex) + ".txt";
}

// Сохранение полного состояния героя и замка в файл
bool saveGame(int slotIndex, const Hero& player, const vector<Room>& rooms, int currentRoom) {
    ofstream file(getSlotFileName(slotIndex));
    if (!file.is_open()) return false;

        // 1. Записываем данные героя
        file << player.name << "\n";
    file << static_cast<int>(player.hClass) << " " << player.maxAp << "\n";
    file << player.maxHp << " " << player.hp << " " << player.dmg << " "
         << player.heal << " " << player.potions << " " << player.tpScrolls << " "
         << player.gold << " " << player.goldSpent << " " << player.potionBuys << " "
         << player.armorBuys << " " << player.weaponBuys << " "
         << player.apBuys << " " << player.hasUltimate << " "
         << player.relicQuestAccepted << " " << player.relicRoomIndex << " "
         << player.tpBuys << " " << player.healerQuestAccepted << " "
         << player.healerSaved << " " << player.hasHealSpell << " "
         << player.maxMana << " " << player.mana << " " << player.manaPotions << " " << player.manaPotionBuys << "\n"
         << player.galleryStartIndex << " " << player.metDeepEnemies << " " << player.playTimeSeconds << "\n"
         << player.lockpicks << " " << player.bombs << " " << player.portableAltars << "\n";
         file << player.galleryDoorBlasted << " " << player.galleryDoorInspected << "\n";
         file << player.stolenGoods << " " << player.fenceUnlocked << "\n";
         file << player.stashPotions << " " << player.stashManaPotions << " " << player.stashTpScrolls << " "
         << player.stashBombs << " " << player.stashLockpicks << " " << player.stashStolenGoods << "\n";
         file << player.generalPassive << " " << player.classPassive << " "
         << player.baseCrit << " " << player.baseAccuracy << " "
         << player.baseDodge << " " << player.baseArmor << "\n";
    











    // 2. Записываем текущую комнату и общее количество комнат
    file << currentRoom << " " << rooms.size() << "\n";

    // 3. Записываем каждую комнату графа
    for (const Room& r : rooms) {
        file << r.title << "\n";
        file << r.description << "\n";
        file << r.isBossRoom << " " << r.cleared << " " << r.hasTrader << " " << r.discovered << "\n";
        file << r.floor << " " << r.gridX << " " << r.gridY << "\n";
        file << r.armorReward << " " << r.armsReward << "\n";

                // Данные врага в комнате (добавлен dodgeChance)
        file << r.enemy.name << "\n";
        file << r.enemy.hp << " " << r.enemy.maxHp << " " << r.enemy.dmg << " "
             << r.enemy.goldReward << " " << r.enemy.dodgeChance << "\n";


        // Список выходов (соседних комнат)
        file << r.exits.size();
        for (int exitIdx : r.exits) {
            file << " " << exitIdx;
        }
        file << "\n";
                for (int f = 0; f < 5; f++) {
            const RoomFeature& feat = r.features[f];
            file << static_cast<int>(feat.type) << " " << feat.targetRoom << " "
                 << (feat.dirLabel.empty() ? "-" : feat.dirLabel) << " "
                 << feat.locked << " " << feat.used << " " << feat.lootType << " " << feat.altarMode << "\n";
        }

    }

    file.close();
    return true;
}

// Загрузка полного состояния игры из файла
bool loadGame(int slotIndex, Hero& player, vector<Room>& rooms, int& currentRoom) {
    ifstream file(getSlotFileName(slotIndex));
    if (!file.is_open()) return false;

        // 1. Читаем данные героя
    if (!getline(file, player.name)) return false;
        int classInt = 1;
    file >> classInt >> player.maxAp;
    player.hClass = static_cast<HeroClass>(classInt);
    player.ap = player.maxAp;

    
     
    

    
        file >> player.maxHp >> player.hp >> player.dmg >> player.heal
         >> player.potions >> player.tpScrolls >> player.gold >> player.goldSpent
         >> player.potionBuys >> player.armorBuys >> player.weaponBuys
         >> player.apBuys >> player.hasUltimate
         >> player.relicQuestAccepted >> player.relicRoomIndex
         >> player.tpBuys >> player.healerQuestAccepted
         >> player.healerSaved >> player.hasHealSpell
         >> player.maxMana >> player.mana >> player.manaPotions >> player.manaPotionBuys
         >> player.galleryStartIndex >> player.metDeepEnemies >> player.playTimeSeconds
         >> player.lockpicks >> player.bombs >> player.portableAltars;
         file >> player.galleryDoorBlasted >> player.galleryDoorInspected;
         file >> player.stolenGoods >> player.fenceUnlocked;
         file >> player.stashPotions >> player.stashManaPotions >> player.stashTpScrolls
         >> player.stashBombs >> player.stashLockpicks >> player.stashStolenGoods;
         file >> player.generalPassive >> player.classPassive
         >> player.baseCrit >> player.baseAccuracy
         >> player.baseDodge >> player.baseArmor;



    // 2. Читаем позицию и размер замка
    size_t totalRooms = 0;
    file >> currentRoom >> totalRooms;
    file.ignore(); // Очищаем перевод строки перед чтением названий комнат

    rooms.clear();
    for (size_t i = 0; i < totalRooms; i++) {
        Room r;
        getline(file, r.title);
        getline(file, r.description);
        file >> r.isBossRoom >> r.cleared >> r.hasTrader >> r.discovered;
        file >> r.floor >> r.gridX >> r.gridY;
        file >> r.armorReward >> r.armsReward;
        file.ignore();

            getline(file, r.enemy.name);
             file >> r.enemy.hp >> r.enemy.maxHp >> r.enemy.dmg
             >> r.enemy.goldReward >> r.enemy.dodgeChance;


        size_t exitsCount = 0;
        file >> exitsCount;
        r.exits.resize(exitsCount);
        for (size_t j = 0; j < exitsCount; j++) {
            file >> r.exits[j];
        }
        file.ignore();

            for (int f = 0; f < 5; f++) {
            int fType = 0;
            string dLbl;
            file >> fType >> r.features[f].targetRoom >> dLbl
                 >> r.features[f].locked >> r.features[f].used >> r.features[f].lootType >> r.features[f].altarMode;
            r.features[f].type = static_cast<FeatureType>(fType);
            r.features[f].dirLabel = (dLbl == "-") ? "" : dLbl;
        }
        file.ignore();
                bool hasDoor = false;
        for (int f = 0; f < 5; f++) if (r.features[f].type == FeatureType::Door) hasDoor = true;
        if (!hasDoor && !r.hasTrader) {
            for (size_t e = 0; e < r.exits.size(); e++) {
                int slot = (e == 0) ? 0 : ((e == 1) ? 4 : (e == 2 ? 2 : 3));
                r.features[slot] = {FeatureType::Door, r.exits[e], (r.exits[e] < (int)i ? "<-" : "->"), false, false, 0, 0};
            }
        }



        rooms.push_back(r);
    }

    file.close();
    return true;
}

// Удаление файла сохранения
void deleteSave(int slotIndex) {
    remove(getSlotFileName(slotIndex).c_str());
}
// Получение краткой сводки по слоту для меню выбора
SaveSlotInfo getSlotInfo(int slotIndex) {
    SaveSlotInfo info;
    Hero tempPlayer;
    vector<Room> tempRooms;
    int tempRoomIdx = 0;

    if (loadGame(slotIndex, tempPlayer, tempRooms, tempRoomIdx)) {
        info.exists = true;
        info.heroName = tempPlayer.name;
        info.hClass = tempPlayer.hClass;
        info.hp = tempPlayer.hp;
        info.maxHp = tempPlayer.maxHp;
        info.dmg = tempPlayer.dmg;
        info.gold = tempPlayer.gold;
        info.playTimeSeconds = tempPlayer.playTimeSeconds;
        info.totalRooms = static_cast<int>(tempRooms.size());
        for (const Room& r : tempRooms) {
            if (r.cleared) info.clearedRooms++;
        }
    }
    return info;
}

/// Вспомогательная функция ввода имени профиля
string askHeroName() {
    string name;
    clearScreen();
    cout << "\033[?25h" << endl << endl;
    printCentered(CYAN + BOLD + "╔════════════════════════════════════════════════════╗" + RESET);
    printCentered(CYAN + BOLD + "║              СОЗДАНИЕ НОВОГО ГЕРОЯ                 ║" + RESET);
    printCentered(CYAN + BOLD + "╚════════════════════════════════════════════════════╝" + RESET);
    cout << endl;

    while (true) {
        int pad = (getTerminalWidth() - 34) / 2;
        if (pad > 0) cout << string(pad, ' ');
        cout << YELLOW << "Введите имя героя: " << RESET;
        getline(cin, name);
        size_t first = name.find_first_not_of(" \t\r\n");
        if (first != string::npos) {
            return name.substr(first);
        }
        printCentered(RED + "Имя не может быть пустым!" + RESET);
    }
}

   





void chooseStartingGift(Hero& player) {
    struct GiftSlot {
        string name;
        string desc;
        string color;
        vector<string> art; // 4 строки шириной 11 символов
    };

    vector<GiftSlot> gifts = {
        { "1. Кольцо жизни", "Увеличивает максимальное здоровье (+5% HP, минимум +1 HP).",
          GREEN, { "    .-.    ", "   /   \\   ", "   \\___/   ", "           " } },
        { "2. Зелья здоровья", "Добавляет в сумку +5 лечебных зелий.",
          GREEN, { "    .-.    ", "   ( + )   ", "   |HP |   ", "   '---'   " } },
        { "3. Зелья маны", "Добавляет в сумку +5 зелий маны (для магии или квестов).",
          BLUE, { "    .-.    ", "   ( * )   ", "   |MP |   ", "   '---'   " } },
        { "4. Амулет активности", "Навсегда увеличивает макс. Очки Действия (+1 макс. ОД).",
          CYAN, { "    / \\    ", "   ( * )   ", "    \\_/    ", "           " } },
        { "5. Отмычка", "Позволяет вскрывать запертые сундуки и двери замка.",
          YELLOW, { "    _O     ", "   | |     ", "   |_L     ", "           " } },
        { "6. Бомба (5 шт.)", "Даёт 5 метательных бомб для мощного урона в бою.",
          RED, { "     ,     ", "   .---.   ", "  (  *  )  ", "   '---'   " } }
    };

    int sel = 0; // 0..5 в сетке 3x2
    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l";
        printCentered(CYAN + "//===============================================================\\\\" + RESET);
        printCentered(CYAN + "||                                                               ||" + RESET);
        printCentered(CYAN + "||" + RESET + YELLOW + BOLD + "                    ВЫБОР СТАРТОВОГО ДАРА                      " + RESET + CYAN + "||" + RESET);
        printCentered(CYAN + "||                                                               ||" + RESET);

        for (int row = 0; row < 3; row++) {
            int l = row * 2, r = row * 2 + 1;
            string lc = (sel == l) ? (CYAN + BOLD) : gifts[l].color;
            string rc = (sel == r) ? (CYAN + BOLD) : gifts[r].color;
            string lt = (sel == l) ? (CYAN + BOLD + " ____ ▼ ____ " + RESET) : (lc + " ____   ____ " + RESET);
            string rt = (sel == r) ? (CYAN + BOLD + " ____ ▼ ____ " + RESET) : (rc + " ____   ____ " + RESET);

            printCentered(CYAN + "||" + RESET + "          " + lt + "                     " + rt + "          " + CYAN + "||" + RESET);
            for (int a = 0; a < 4; a++) {
                printCentered(CYAN + "||" + RESET + "         " + lc + "|" + RESET + gifts[l].color + gifts[l].art[a] + RESET + lc + "|" + RESET
                    + "                   " + rc + "|" + RESET + gifts[r].color + gifts[r].art[a] + RESET + rc + "|" + RESET + "         " + CYAN + "||" + RESET);
            }
            printCentered(CYAN + "||" + RESET + "         " + lc + "|____   ____|" + RESET + "                   " + rc + "|____   ____|" + RESET + "         " + CYAN + "||" + RESET);
            printCentered(CYAN + "||                                                               ||" + RESET);
        }
        printCentered(CYAN + "\\\\===============================================================//" + RESET);
        cout << endl;
        printCentered("Выбрано: [ " + gifts[sel].color + BOLD + gifts[sel].name + RESET + " ] — " + gifts[sel].desc);
        printCentered(YELLOW + "Управление: [↑/↓/←/→] или [1-6] — выбор, [Enter] — подтвердить дар" + RESET);
        cout << "\033[J";

        MenuKey k = readMenuKey();
        if (k == MenuKey::Left || k == MenuKey::Right) { sel ^= 1; continue; }
        if (k == MenuKey::Up)   { sel = (sel + 4) % 6; continue; }
        if (k == MenuKey::Down) { sel = (sel + 2) % 6; continue; }
        if (k == MenuKey::Key1) { sel = 0; k = MenuKey::Enter; }
        else if (k == MenuKey::Key2) { sel = 1; k = MenuKey::Enter; }
        else if (k == MenuKey::Key3) { sel = 2; k = MenuKey::Enter; }
        else if (k == MenuKey::Key4) { sel = 3; k = MenuKey::Enter; }
        else if (k == MenuKey::Key5) { sel = 4; k = MenuKey::Enter; }
        else if (k == MenuKey::Key6) { sel = 5; k = MenuKey::Enter; }
        if (k != MenuKey::Enter) continue;

        cout << "\033[?25h";
        if (sel == 0) { float b = std::max(1.0f, std::round(player.maxHp * 0.05f)); player.maxHp += b; player.hp = player.maxHp; }
        else if (sel == 1) player.potions += 5;
        else if (sel == 2) player.manaPotions += 5;
        else if (sel == 3) { player.maxAp += 1; player.ap = player.maxAp; if (classUsesMana(player.hClass)) { player.maxMana = player.maxAp * 2; player.mana = player.maxMana; } }
        else if (sel == 4) player.lockpicks += 1;
        else if (sel == 5) player.bombs += 5;
        return;
    }
}


// Меню выбора и создания профиля (1..4). Возвращает номер слота (1..4) или 0 при выходе назад
int selectProfileMenu(Hero& player, vector<Room>& rooms, int& currentRoom, bool& isNewGame) {
    string statusMsg = CYAN + "Выберите слот сохранения [↑/↓] или нажмите [Esc] для выхода" + RESET;
    int selected = 0; // 0..3 = слоты 1..4, 4 = назад в меню
    clearScreen();

    while (true) {
        cout << "\033[H\033[?25l" << endl;
        printCentered(CYAN + BOLD + "╔══════════════════════════════════════════════════════════════════════╗" + RESET);
        printCentered(CYAN + BOLD + "║                  ВЫБОР ПРОФИЛЯ ИГРОКА (СЛОТЫ 1-4)                    ║" + RESET);
        printCentered(CYAN + BOLD + "╚══════════════════════════════════════════════════════════════════════╝" + RESET);
        cout << endl;

        for (int i = 1; i <= 4; i++) {
            SaveSlotInfo info = getSlotInfo(i);
            bool active = (selected == i - 1);
            string pointer = active ? (CYAN + BOLD + "► " + RESET) : "  ";
            string numTag  = active ? (CYAN + BOLD + "[" + to_string(i) + "] " + RESET)
                                    : (GREEN + "[" + to_string(i) + "] " + RESET);

            string line;
                        if (info.exists) {
                long long s = info.playTimeSeconds;
                string timeStr = to_string(s / 3600) + "ч " + to_string((s % 3600) / 60) + "м " + to_string(s % 60) + "с";
                line = pointer + numTag + BOLD + info.heroName + RESET

                     + " [" + MAGENTA + getClassName(info.hClass) + RESET + "]"
                     + " | HP: " + GREEN + to_string((int)info.hp) + "/" + to_string((int)info.maxHp) + RESET
                     + " | Урон: " + YELLOW + to_string((int)info.dmg) + RESET
                     + " | Золото: " + YELLOW + to_string(info.gold) + "g" + RESET
                     + " | Комнат: " + CYAN + to_string(info.clearedRooms) + "/" + to_string(info.totalRooms) + RESET
                     + " | Время: " + BLUE + timeStr + RESET;

            } else {
                line = pointer + numTag + (active ? (BOLD + "[ Пустой слот — создать героя ]" + RESET) : "[ Пустой слот ]");
            }
            printCentered(line);
            cout << endl;
        }

        string backBtn = (selected == 4)
            ? (RED + BOLD + "► [ 5. Вернуться в главное меню ]" + RESET)
            : (RED + "    5. Вернуться в главное меню  " + RESET);
        printCentered("────────────────────────────────────────────────────────────────────────");
        printCentered(backBtn);
        printCentered("────────────────────────────────────────────────────────────────────────");
        printCentered(statusMsg);

                MenuKey key = readMenuKey();
        if (key == MenuKey::Up) {
            selected = (selected + 4) % 5;
            continue;
        } else if (key == MenuKey::Down) {
            selected = (selected + 1) % 5;
            continue;
        } else if (key == MenuKey::Escape || key == MenuKey::Key5) {
            cout << "\033[?25h";
            return 0;
        } else if (key == MenuKey::Key1) {
            selected = 0;
        } else if (key == MenuKey::Key2) {
            selected = 1;
        } else if (key == MenuKey::Key3) {
            selected = 2;
        } else if (key == MenuKey::Key4) {
            selected = 3;
        } else if (key != MenuKey::Enter) {
            continue;
        }

        if (selected == 4) {
            cout << "\033[?25h";
            return 0;
        }

        int choice = selected + 1;
        SaveSlotInfo info = getSlotInfo(choice);

        if (!info.exists) {
            player = Hero();
            player.name = askHeroName();
            chooseHeroClass(player);
            chooseHeroPassives(player);
            chooseStartingGift(player);
            isNewGame = true;
            cout << "\033[?25h";
            return choice;
        }

                // Интерактивное подменю для существующего профиля
        int subSel = 0; // 0 = Загрузить, 1 = Начать заново, 2 = Удалить, 3 = Отмена
        clearScreen();
        while (true) {
            cout << "\033[H\033[?25l" << endl;
            printCentered(CYAN + BOLD + "╔════════════════════════════════════════════════════╗" + RESET);
            printCentered(CYAN + BOLD + "║  ПРОФИЛЬ: " + YELLOW + info.heroName + CYAN + " [" + getClassName(info.hClass) + "]  " + RESET);
            printCentered(CYAN + BOLD + "╚════════════════════════════════════════════════════╝" + RESET);
            cout << endl;

            string o1 = (subSel == 0) ? (GREEN + BOLD + "► [ 1. Загрузить игру ]" + RESET)                  : ("    1. Загрузить игру");
            string o2 = (subSel == 1) ? (CYAN + BOLD + "► [ 2. Начать заново (перезаписать слот) ]" + RESET) : ("    2. Начать заново (перезаписать слот)");
            string o3 = (subSel == 2) ? (RED + BOLD + "► [ 3. Удалить профиль ]" + RESET)                   : ("    3. Удалить профиль");
            string o4 = (subSel == 3) ? (YELLOW + BOLD + "► [ 4. Отмена ]" + RESET)                         : ("    4. Отмена");

            printCentered("┌────────────────────────────────────────────────────┐");
            printCentered(o1);
            printCentered(o2);
            printCentered(o3);
            printCentered(o4);
            printCentered("└────────────────────────────────────────────────────┘");
            cout << endl;
            printCentered(YELLOW + "Управление: [↑/↓] или [1-4] — выбор, [Enter] — подтвердить, [Esc] — назад" + RESET);

            MenuKey sk = readMenuKey();
            if (sk == MenuKey::Up) { subSel = (subSel + 3) % 4; continue; }
            if (sk == MenuKey::Down) { subSel = (subSel + 1) % 4; continue; }
            if (sk == MenuKey::Escape || sk == MenuKey::Key4) { clearScreen(); break; }
            if (sk == MenuKey::Key1) subSel = 0;
            else if (sk == MenuKey::Key2) subSel = 1;
            else if (sk == MenuKey::Key3) subSel = 2;
            else if (sk != MenuKey::Enter) continue;

            if (subSel == 0) {
                cout << "\033[?25h";
                if (loadGame(choice, player, rooms, currentRoom)) {
                    isNewGame = false;
                    return choice;
                }
                statusMsg = RED + "Ошибка чтения файла сохранения!" + RESET;
                clearScreen();
                break;
            } else if (subSel == 1) {
                player = Hero();
                player.name = askHeroName();
                chooseHeroClass(player);
                chooseHeroPassives(player);
                chooseStartingGift(player);
                isNewGame = true;
                cout << "\033[?25h";
                return choice;
                } else if (subSel == 2) {
                int confirmSel = 0; // 0 = Отмена (безопасно по умолчанию), 1 = Удалить
                clearScreen();
                while (true) {
                    cout << "\033[H\033[?25l" << endl << endl;
                    printCentered(RED + BOLD + "╔════════════════════════════════════════════════════╗" + RESET);
                    printCentered(RED + BOLD + "║         ПОДТВЕРЖДЕНИЕ УДАЛЕНИЯ ПРОФИЛЯ             ║" + RESET);
                    printCentered(RED + BOLD + "╚════════════════════════════════════════════════════╝" + RESET);
                    cout << endl;
                    printCentered("Вы действительно хотите навсегда удалить героя " + YELLOW + BOLD + info.heroName + RESET + "?");
                    cout << endl;

                    string cNo  = (confirmSel == 0) ? (GREEN + BOLD + "► [ 1. Нет, оставить профиль ]" + RESET) : ("    1. Нет, оставить профиль");
                    string cYes = (confirmSel == 1) ? (RED + BOLD + "► [ 2. Да, удалить навсегда ]" + RESET)  : ("    2. Да, удалить навсегда");

                    printCentered("┌────────────────────────────────────────────────────┐");
                    printCentered(cNo);
                    printCentered(cYes);
                    printCentered("└────────────────────────────────────────────────────┘");
                    cout << endl;
                    printCentered(YELLOW + "Управление: [↑/↓] или [1-2] — выбор, [Enter] — подтвердить, [Esc] — отмена" + RESET);

                    MenuKey ck = readMenuKey();
                    if (ck == MenuKey::Up || ck == MenuKey::Down) { confirmSel ^= 1; continue; }
                    if (ck == MenuKey::Escape || ck == MenuKey::Key1) { confirmSel = 0; break; }
                    if (ck == MenuKey::Key2) { confirmSel = 1; break; }
                    if (ck == MenuKey::Enter) break;
                }

                if (confirmSel == 1) {
                    deleteSave(choice);
                    statusMsg = RED + "Профиль в слоте [" + to_string(choice) + "] удален." + RESET;
                } else {
                    statusMsg = GREEN + "Удаление профиля отменено." + RESET;
                }
                clearScreen();
                break;
            } else{ 

            clearScreen();
                break;
            }
        }   

    }
}

