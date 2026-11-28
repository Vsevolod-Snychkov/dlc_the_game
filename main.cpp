// run: UI.cpp GameLogic.cpp SaveSystem.cpp

// ЗАПУСК!!!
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



using namespace std;

void populateRoomFeatures(vector<Room>& dungeon) {
    int n = static_cast<int>(dungeon.size());
    for (int i = 0; i < n; i++) {
        Room& r = dungeon[i];
        if (r.hasTrader) continue; // В стартовом хабе своя отрисовка

        // 1. Расставляем двери (Секция 0 = назад, Секция 4 = вперёд, Секция 2 = ответвление)
        for (size_t e = 0; e < r.exits.size(); e++) {
            int target = r.exits[e];
            int slot = (e == 0) ? 0 : ((e == 1) ? 4 : (e == 2 ? 2 : 3));
            string arrow = (target < i) ? "<-" : "->";
            if (target >= 9) arrow = "/\\"; // Верхние тайники и ответвления
            if (i >= 9 && target < 9) arrow = "\\/";
            r.features[slot] = {FeatureType::Door, target, arrow, false, false, 0, 0};
        }
                // 2. Заполняем свободные секции (1, 2, 3) точками интереса
        if (i == 2) {
            // В 3-й комнате ставим странствующего кузнеца-рунолога (NPC)
            r.features[1] = {FeatureType::Npc, -1, "", false, false, 4, 0};
        }
        for (int s = 1; s <= 3; s++) {
            if (r.features[s].type != FeatureType::Empty) continue;
            int roll = rand() % 100;
            if (roll < 35) {
                bool isLocked = (rand() % 100) < 40;
                int loot = isLocked ? (2 + rand() % 2) : (rand() % 3); // 0=золото, 1=зелье, 2=бомбы, 3=снаряжение
                r.features[s] = {FeatureType::Chest, -1, "", isLocked, false, loot, 0};
            } else if (roll < 55) {
                r.features[s] = {FeatureType::Altar, -1, "", false, false, 0, 0};
            }
        }
    }
}

// Генерация ветвящегося подземелья с нарастающей сложностью врагов
vector<Room> generateDungeon(Hero& player) {
    vector<Room> dungeon;
    int totalRooms = 15 + (rand() % 3); // 15-17 комнат, чтобы хватило на главную ветку, ответвления и галерею
    int mainPathCount = 9;
    int branchCount = totalRooms - mainPathCount - 4; // -1 под тайник [R] и -3 под галерею [Q]---[Q]---[Q]


    vector<string> roomNames = {
        "Сырой коридор", "Оружейная стражи", "Заброшенный склеп",
        "Пыточная камера", "Грибной грот", "Разрушенная библиотека",
        "Подземный мост", "Алтарь теней", "Казармы орков", "Зал костей",
        "Тайник контрабандистов", "Затопленный переход"
    };

    vector<string> roomDescs = {
        "Сырой каменный зал. С потолка мерно капает вода.",
        "Вдоль стен стоят ржавые стойки для оружия и щитов.",
        "В воздухе витает запах древней пыли и сырости.",
        "На стенах видны следы старых сражений и копоть от факелов.",
        "Мрачное помещение, освещенное лишь тусклым светом кристаллов."
    };

    // 1. Главная ветка (0 .. 8)
    for (int i = 0; i < mainPathCount; i++) {
        bool isStart = (i == 0);
        bool isBoss = (i == mainPathCount - 1);
        string title, desc;
        Enemy roomEnemy;

        if (isStart) {
            title = "Вход и лагерь торговца";
            desc = "Безопасный каменный зал у входа. В углу разбил лагерь торговец.";
            roomEnemy = Enemy("Гоблин", 18, 4, 12, 10);
        } else if (isBoss) {
            title = "Тронный зал Тьмы";
            desc = "Огромный зал с черным троном. Воздух здесь пропитан темной магией.";
            roomEnemy = Enemy("Темный Властелин (БОСС)", 260, 30, 0, 15);
        } else {
            title = roomNames[rand() % roomNames.size()];
            desc = roomDescs[rand() % roomDescs.size()];

            if (i <= 2) {
                int roll = rand() % 3;
                if (roll == 0)      roomEnemy = Enemy("Гоблин", 24 + i * 4, 5 + i, 14, 15);
                else if (roll == 1) roomEnemy = Enemy("Орк-воин", 36 + i * 5, 8 + i, 20, 0);
                else                roomEnemy = Enemy("Призрак", 28 + i * 4, 7 + i, 22, 35);
            } else if (i <= 5) {
                int roll = rand() % 3;
                if (roll == 0)      roomEnemy = Enemy("Скелет-воин", 55 + i * 5, 12 + i, 26, 10);
                else if (roll == 1) roomEnemy = Enemy("Призрак", 48 + i * 5, 13 + i, 28, 40);
                else                roomEnemy = Enemy("Темный алхимик", 52 + i * 5, 17 + i, 32, 15);
            } else {
                if (rand() % 100 < 45) roomEnemy = Enemy("Темный рыцарь", 100, 21, 42, 10);
                else                   roomEnemy = Enemy("Кровавый рыцарь", 130, 23, 50, 5);
            }
        }

        vector<int> exits;
        if (i > 0) exits.push_back(i - 1);
        if (i < mainPathCount - 1) exits.push_back(i + 1);

        dungeon.push_back({title, desc, isBoss, false, isStart, isStart, roomEnemy, 12, 3, exits});
    }

    // 2. Обычные боковые ответвления (вниз)
    for (int b = 0; b < branchCount; b++) {
        int parentRoom = 1 + b;
        int newRoomIdx = static_cast<int>(dungeon.size());
        string title = roomNames[rand() % roomNames.size()] + " (Ответвление)";
        string desc = "Опасный боковой коридор. Здесь обитают элитные стражи замка.";

        Enemy branchEnemy = (b % 2 == 0)
            ? Enemy("Темный алхимик", 68 + b * 6, 19 + b * 2, 38, 15)
            : Enemy("Кровавый рыцарь", 105 + b * 8, 21 + b * 2, 45, 5);

        dungeon[parentRoom].exits.push_back(newRoomIdx);
        dungeon.push_back({title, desc, false, false, false, false, branchEnemy, 14, 4, {parentRoom}});
    }

    // 3. Тайная комната с реликвией (ответвление ВВЕРХ от комнаты 2 [индекс 1], закрыта до квеста!)
    int secretIdx = static_cast<int>(dungeon.size());
    player.relicRoomIndex = secretIdx;
    Enemy guardian("Кровавый рыцарь", 115, 22, 55, 10);
    // Выход из комнаты [1] в secretIdx НЕ добавляем сейчас — его откроет торговец по квесту!
    dungeon.push_back({
        "Запечатанное святилище",
        "Древний тайный зал, открытый по наводке торговца. В центре покоится реликвия.",
        false, false, false, false,
        guardian, 15, 5, {1} // Обратный выход ведет в комнату [2] (индекс 1)
    });
         // 4. Верхняя галерея [Q]---[Q]---[Q] (квест спасения целительницы, отходит ВВЕРХ от 3-й комнаты [индекс 2])
 int qStart = static_cast<int>(dungeon.size());
 player.galleryStartIndex = qStart;

 // Комната Q1 (вход в галерею, выход из rooms[2] добавится по квесту торговца)
 dungeon.push_back({
     "Западная галерея",
     "Узкий верхний переход с разбитыми витражами. Здесь видны следы недавней схватки.",
     false, false, false, false,
     Enemy("Призрак", 55, 14, 30, 35), 14, 4, {2, qStart + 1}
 });

 // Комната Q2 (середина галереи)
 dungeon.push_back({
     "Зал забытых статуй",
     "Вдоль стен застыли каменные изваяния. Впереди слышен слабый призыв о помощи.",
     false, false, false, false,
     Enemy("Темный алхимик", 75, 19, 40, 15), 15, 4, {qStart, qStart + 2}
 });

 // Комната Q3 (конец галереи — здесь находится целительница и мини-босс для Мага)
 dungeon.push_back({
     "Обитель снов",
     "Высокий купольный зал в глубине галереи. В углу укрылась раненая целительница.",
     false, false, false, false,
     Enemy("Кровавый рыцарь", 115, 22, 55, 5), 16, 5, {qStart + 1}
 });

    populateRoomFeatures(dungeon);
    

    return dungeon;
}

string getFeatureDesc(const RoomFeature& f, const vector<Room>& rooms, const Hero& player) {
    if (f.type == FeatureType::Door && f.targetRoom >= 0) {
        string st = rooms[f.targetRoom].cleared ? (GREEN + " [Зачищено]" + RESET) : "";
        return "Дверь [" + f.dirLabel + "] -> [" + to_string(f.targetRoom + 1) + "] " + rooms[f.targetRoom].title + st;
    }
    if (f.type == FeatureType::Chest) {
        if (f.used) return "Пустой открытый сундук";
        return f.locked ? (RED + "Запертый сундук (нужна Отмычка)" + RESET) : (YELLOW + "Закрытый сундук с добычей" + RESET);
    }
    if (f.type == FeatureType::Altar) {
        if (f.altarMode == 1) return MAGENTA + "Алтарь-маяк (активен для телепортации)" + RESET;
        if (f.altarMode == 2) return RED + "Алтарь силы (благословение получено)" + RESET;
        if (f.altarMode == 3) return GREEN + "Алтарь жизни (источник исцеления)" + RESET;
        return CYAN + "Древний алтарь (нажмите Enter, чтобы выбрать дар)" + RESET;
    }
    if (f.type == FeatureType::Remains) return f.used ? "Обысканные останки" : (RED + "Останки поверженного врага (осмотреть)" + RESET);
    if (f.type == FeatureType::Npc)     return GREEN + "Странствующий рунолог (поговорить)" + RESET;
    if (player.portableAltars > 0)      return CYAN + "Пустое место у стены ([Enter] — установить Переносной алтарь)" + RESET;
    return "Пустая каменная стена";
}

void interactWithRoomFeature(Room& room, int slot, Hero& player, string& msg) {
    RoomFeature& f = room.features[slot];
    if (f.type == FeatureType::Empty) {
        if (player.portableAltars > 0) {
            player.portableAltars--;
            f = {FeatureType::Altar, -1, "", false, false, 0, 0};
            msg = MAGENTA + BOLD + "Вы установили Переносной алтарь! Нажмите [Enter] ещё раз, чтобы настроить его." + RESET;
        } else {
            msg = CYAN + "Здесь только холодная каменная кладка." + RESET;
        }
        return;
    }
    if (f.type == FeatureType::Npc) {
        if (!f.used) {
            f.used = true;
            player.portableAltars++;
            msg = GREEN + BOLD + "Рунолог: «Возьми этот Переносной алтарь! Поставь его в любом зале как маяк ТП или источник силы.»" + RESET;
        } else {
            msg = CYAN + "Рунолог: «Удачи в глубинах замка, путник! Настрой алтарь под свои нужды.»" + RESET;
        }
        return;
    }
    if (f.type == FeatureType::Chest || f.type == FeatureType::Remains) {
        if (f.used) { msg = YELLOW + "Здесь больше ничего не осталось." + RESET; return; }
        if (f.type == FeatureType::Chest && f.locked) {
            if (player.lockpicks <= 0) { msg = RED + "Сундук заперт на сложный замок! Нужна Отмычка." + RESET; return; }
            player.lockpicks--;
            f.locked = false;
        }
        f.used = true;
        if (f.lootType == 0) { int g = 15 + rand() % 16; player.gold += g; msg = YELLOW + BOLD + "Найдено золото: +" + to_string(g) + "g!" + RESET; }
        else if (f.lootType == 1) { player.potions++; msg = GREEN + BOLD + "Найдено Лечебное зелье (+1 шт.)!" + RESET; }
        else if (f.lootType == 2) { player.bombs += 2; msg = RED + BOLD + "Найдены Бомбы (+2 шт.)!" + RESET; }
        else { chooseReward(player, room.armorReward, room.armsReward); msg = CYAN + BOLD + "Вы забрали ценное снаряжение!" + RESET; }
        return;
    }
        if (f.type == FeatureType::Altar) {
        if (f.altarMode == 1) { msg = MAGENTA + "Этот алтарь уже работает как Маяк телепортации." + RESET; return; }
        if (f.used) { msg = YELLOW + "Сила этого алтаря уже исчерпана." + RESET; return; }

        clearScreen();
        cout << MAGENTA << BOLD << "======================================================" << endl;
        cout << "               ДРЕВНИЙ РУННЫЙ АЛТАРЬ                  " << endl;
        cout << "======================================================" << RESET << endl << endl;
        cout << "Выберите, какую силу пробудить в этом алтаре:" << endl;
        cout << MAGENTA << "  1. Маяк телепортации" << RESET << " — навсегда открывает быстрый перенос в эту комнату по карте." << endl;
        cout << RED     << "  2. Благословение силы" << RESET << " — навсегда увеличивает ваш урон на +2 ед." << endl;
        cout << GREEN   << "  3. Источник жизни" << RESET << " — полностью восстанавливает HP, MP и +4 к макс. HP." << endl << endl;
        cout << "Ваш выбор (1-3): ";
        int ch = getSafeInput();
        if (ch == 1) { f.altarMode = 1; msg = MAGENTA + BOLD + "Алтарь стал Маяком телепортации! Теперь сюда можно прыгать по карте." + RESET; }
        else if (ch == 2) { f.altarMode = 2; f.used = true; player.dmg += 2; msg = RED + BOLD + "Благословение силы! Ваш урон увеличен на +2!" + RESET; }
        else { f.altarMode = 3; f.used = true; player.maxHp += 4; player.hp = player.maxHp; player.mana = player.maxMana; msg = GREEN + BOLD + "Источник жизни исцелил вас и дал +4 макс. HP!" + RESET; }
    }
}



int main() {
    setlocale(LC_ALL, "Ru");
    srand(static_cast<unsigned int>(time(0)));

    // Внешний цикл: позволяет возвращаться в главное меню после игры
    while (true) {
        Hero player;
        vector<Room> rooms;
        int currentRoom = 0;
        int activeSlot = 0;
        

                // ================= МЕНЮ И ВЫБОР ПРОФИЛЯ =================
        int menuSelection = 0; // 0 = Играть, 1 = Выйти
        clearScreen(); // Очищаем экран один раз перед входом в меню
        while (true) {
            cout << "\033[H\033[?25l" << endl; // Ставим курсор в начало экрана без мерцания и скрываем его

            printCentered(CYAN + BOLD + "╔════════════════════════════════════════════════════════╗" + RESET);
            printCentered(CYAN + BOLD + "║                                                        ║" + RESET);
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
            printCentered(CYAN + BOLD + "║                                                        ║" + RESET);
            printCentered(CYAN + BOLD + "╠════════════════════════════════════════════════════════╣" + RESET);
            printCentered(CYAN + BOLD + "║" + RESET + YELLOW + BOLD + "              [ ЗАМОК ТЁМНОГО ПОВЕЛИТЕЛЯ ]              " + RESET + CYAN + BOLD + "║" + RESET);
            printCentered(CYAN + BOLD + "╚════════════════════════════════════════════════════════╝" + RESET);
            cout << endl << endl;

            string btnPlay = (menuSelection == 0)
                ? ("│ " + CYAN + BOLD + "► [ Играть ]             " + RESET + "│")
                : ("│   " + GREEN + "Играть" + RESET + "                 │");
            string btnExit = (menuSelection == 1)
                ? ("│ " + RED + BOLD + "► [ Выйти из игры ]      " + RESET + "│")
                : ("│   " + RED + "Выйти из игры" + RESET + "          │");

            printCentered("┌──────────────────────────┐");
            printCentered(btnPlay);
            printCentered(btnExit);
            printCentered("└──────────────────────────┘");
            cout << endl;
            printCentered(YELLOW + "Управление: [↑/↓]  [Enter] — подтвердить" + RESET);

            MenuKey key = readMenuKey();
            if (key == MenuKey::Up) {
                menuSelection = (menuSelection == 0) ? 1 : 0;
                continue;
            } else if (key == MenuKey::Down) {
                menuSelection = (menuSelection == 1) ? 0 : 1;
                continue;
            } else if (key == MenuKey::Key1) {
                menuSelection = 0;
            } else if (key == MenuKey::Key2) {
                menuSelection = 1;
            } else if (key != MenuKey::Enter) {
                continue;
            }

            cout << "\033[?25h"; // Возвращаем курсор перед переходом дальше
            if (menuSelection == 1) {
                cout << "Вы вышли из игры." << endl;
                return 0;
            } else {
                bool isNewGame = true;
                activeSlot = selectProfileMenu(player, rooms, currentRoom, isNewGame);
                                if (activeSlot != 0) {
                    if (isNewGame || rooms.empty()) {
                        rooms = generateDungeon(player);
                        currentRoom = 0;
                        saveGame(activeSlot, player, rooms, currentRoom);
                    }
                    break;
                }

            }
        }



            string roomMessage = CYAN + "Добро пожаловать в замок, " + BOLD + player.name + RESET + CYAN + "! Активный слот: #" + to_string(activeSlot) + "." + RESET;
        bool backToMenu = false;
                auto sessionStart = std::chrono::steady_clock::now();
        auto flushPlayTime = [&]() {
            auto now = std::chrono::steady_clock::now();
            player.playTimeSeconds += std::chrono::duration_cast<std::chrono::seconds>(now - sessionStart).count();
            sessionStart = now;
        };


        // ================= ИССЛЕДОВАНИЕ ПОДЗЕМЕЛЬЯ =================
        while (!backToMenu) {
            // Помечаем текущую комнату и все соседние выходы как разведанные на карте
            rooms[currentRoom].discovered = true;
            for (int exitIdx : rooms[currentRoom].exits) {
                rooms[exitIdx].discovered = true;
            }

            // Если в комнате еще есть живой враг — начинается бой
            if (!rooms[currentRoom].cleared) {
                bool survived = startBattle(rooms, currentRoom, player, rooms[currentRoom].enemy);
                if (!survived) {
                    cout << endl << "Нажмите " << RED << "1" << RESET << ", чтобы вернуться в главное меню: ";
                    getSafeInput();
                    backToMenu = true;
                    continue;
                }

                rooms[currentRoom].cleared = true;
                string eName = rooms[currentRoom].enemy.name;
if (eName == "Темный алхимик" || eName == "Темный рыцарь" ||
    eName == "Кровавый рыцарь" || eName == "Темный Властелин (БОСС)") {
    player.metDeepEnemies = true;
}


                if (rooms[currentRoom].isBossRoom) {

                                    // Классовый квест: самая дальняя боковая комната содержит Древнюю Реликвию
                if (currentRoom == static_cast<int>(rooms.size()) - 1 && !player.hasUltimate) {
                    player.hasUltimate = true;
                    string relicName = "Клинок Берсерка (Навык: Вихрь стали)";
                    if (player.hClass == HeroClass::Rogue) relicName = "Теневой кинжал (Навык: Танец теней)";
                    if (player.hClass == HeroClass::Mage)  relicName = "Древний гримуар (Навык: Метеоритный дождь)";

                    cout << endl << MAGENTA << BOLD << "======================================================" << endl;
                    cout << "  ★ ПРОБУЖДЕНИЕ СИЛЫ! ВЫ НАШЛИ КЛАССОВУЮ РЕЛИКВИЮ! ★  " << endl;
                    cout << "======================================================" << RESET << endl;
                    cout << YELLOW << "Получен артефакт: " << BOLD << relicName << RESET << endl;
                    cout << CYAN << "В бою открыта новая ультимативная способность за 3 ОД!" << RESET << endl << endl;
                    cout << "Нажмите " << GREEN << "1" << RESET << ", чтобы продолжить: ";
                    getSafeInput();
                    roomMessage = MAGENTA + BOLD + "Сила реликвии пробудилась внутри вас!" + RESET;
                    continue;
                }

                flushPlayTime();
                long long sec = player.playTimeSeconds;

                    clearScreen();
                    cout << YELLOW << BOLD << "==========================================================================" << endl;
                    cout << "                    ЗАМОК ПОЛНОСТЬЮ ЗАЧИЩЕН!                              " << endl;
                    cout << "==========================================================================" << RESET << endl << endl;
                    cout << YELLOW << BOLD << "        ===========" << endl;
                    cout << "       |   КУБОК   |" << endl;
                    cout << "       |  ПОБЕДЫ!  |" << endl;
                    cout << "        \\         /" << endl;
                    cout << "         '.     .'" << endl;
                    cout << "           |   |" << endl;
                    cout << "          _|___|_" << endl;
                    cout << "        [=========]" << RESET << endl << endl;
                    cout << GREEN << BOLD << "ПОЗДРАВЛЯЕМ, " << player.name << "! Вы победили Темного Властелина!" << RESET << endl << endl;
                    cout << CYAN << "Время прохождения: " << BOLD << (sec / 3600) << "ч " << ((sec % 3600) / 60) << "м " << (sec % 60) << "с" << RESET << endl << endl;

                    cout << "Нажмите " << GREEN << "1" << RESET << ", чтобы вернуться в главное меню: ";
                    getSafeInput();
                                     backToMenu = true;
                    continue;
                }

                // Трофей: гарантированно в 1-й комнате или с шансом 25% в остальных
                    if (rooms[currentRoom].hasTrader) {
                    chooseReward(player, rooms[currentRoom].armorReward, rooms[currentRoom].armsReward);
                    roomMessage = YELLOW + "Вы забрали трофеи поверженного у входа гоблина!" + RESET;
                } else {
                    for (int s = 1; s <= 3; s++) {
                        if (rooms[currentRoom].features[s].type == FeatureType::Empty) {
                            int lootRoll = rand() % 4; // 0=золото, 1=зелье, 2=бомбы, 3=снаряжение
                            rooms[currentRoom].features[s] = {FeatureType::Remains, -1, "", false, false, lootRoll, 0};
                            roomMessage = YELLOW + "Враг повержен! В зале остались его останки — подойдите и осмотрите их." + RESET;
                            break;
                        }
                    }
                }
            } // Закрывает if (!rooms[currentRoom].cleared)





            // Гарантированная выдача реликвии в зачищенном Запечатанном святилище
            checkRelicRoomEvent(rooms, currentRoom, player, roomMessage);

            if (rooms[currentRoom].hasTrader) {
                int hubSlot = 0; // 0..5 = секции хаба, 6 = выход в замок
                clearScreen();
                while (true) {
                    cout << "\033[H\033[?25l";
                    printCentered(YELLOW + BOLD + "=== [" + to_string(currentRoom + 1) + "] " + rooms[currentRoom].title + " ===" + RESET);
                    printCentered(rooms[currentRoom].description);
                    cout << endl;

                    drawHubScene(player, hubSlot);

                

                    

                                        vector<string> titles = {
                        "1. Лавка торговца [T]",
                        player.healerSaved ? "2. Алтарь исцеления (Целительница на посту)" : "2. Погасший алтарь исцеления",
                        "3. Заброшенная кузница [K]",
                        "4. Рунный обелиск [M]",
                        "5. Теневая решётка [V]",
                        "6. Пустая ниша",
                        "7. Отправиться в подземелье -> [" + to_string(rooms[currentRoom].exits[0] + 1) + "] " + rooms[rooms[currentRoom].exits[0]].title
                    };


                    bool hasQuest = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate)
                                 || (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);
                    string questTag = (hubSlot == 0 && hasQuest) ? (YELLOW + BOLD + "  [! ДОСТУПЕН КВЕСТ !]" + RESET) : "";

                    cout << endl;
                    printCentered(CYAN + BOLD + "Выбрано: " + RESET + YELLOW + BOLD + titles[hubSlot] + RESET + questTag);
                    printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
                        + (player.hClass == HeroClass::Mage ? (" | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET) : "")
                        + " | Урон: " + YELLOW + to_string((int)player.dmg) + RESET
                        + " | Золото: " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET);
                    printCentered("──────────────────────────────────────────────────────────────────────────────────");
                    printCentered(roomMessage);
                    printCentered("──────────────────────────────────────────────────────────────────────────────────");
                    printCentered(CYAN + "[←/→]" + RESET + " выбор секции | " + GREEN + "[Enter]" + RESET + " взаимодействие | "
                        + YELLOW + "[1-7]" + RESET + " быстрый выбор | " + MAGENTA + "[I]" + RESET + " инвентарь | "
                        + RED + "[Esc]" + RESET + " меню паузы");

                        MenuKey hk = readMenuKey();

                    if (hk == MenuKey::Left || hk == MenuKey::Up) {
                        hubSlot = (hubSlot + 6) % 7;
                        continue;
                    } else if (hk == MenuKey::Right || hk == MenuKey::Down) {
                        hubSlot = (hubSlot + 1) % 7;
                        continue;
                    } else if (hk == MenuKey::Key1) { hubSlot = 0; }
                    else if (hk == MenuKey::Key2) { hubSlot = 1; }
                    else if (hk == MenuKey::Key3) { hubSlot = 2; }
                    else if (hk == MenuKey::Key4) { hubSlot = 3; }
                    else if (hk == MenuKey::Key5) { hubSlot = 4; }
                    else if (hk == MenuKey::Key6) { hubSlot = 5; }
                    
                    else if (hk == MenuKey::KeyI) {
                        cout << "\033[?25h";
                        int invRes = openInventory(player, rooms, currentRoom, false);
                        if (invRes == 3) {
                            int dest = selectTeleportDestination(rooms, currentRoom);
                            if (dest >= 0 && dest != currentRoom) {
                                currentRoom = dest;
                                roomMessage = MAGENTA + BOLD + "Свиток телепортации перенёс вас в: " + rooms[currentRoom].title + "!" + RESET;
                                break;
                            } else {
                                player.tpScrolls++;
                                roomMessage = YELLOW + "Телепортация отменена, свиток возвращён в сумку." + RESET;
                            }
                        } else {
                            roomMessage = (invRes == 1) ? (GREEN + "Вы использовали зелье из инвентаря." + RESET)
                                                        : (CYAN + "Вы закрыли инвентарь." + RESET);
                        }
                        clearScreen();
                        continue;

                     
                       

                    } else if (hk == MenuKey::Escape) {
                        cout << "\033[?25h";
                        flushPlayTime();
                        int pauseAct = openPauseMenu(player, rooms, currentRoom, activeSlot, roomMessage);
                        if (pauseAct == 1) {
                            backToMenu = true;
                            break;
                        }
                        continue;
                    } else if (hk != MenuKey::Enter) {
                        continue;
                    }

                    cout << "\033[?25h";
                    if (hubSlot == 0) {
    interactWithTrader(player, rooms);
    roomMessage = YELLOW + "Вы отошли от прилавка торговца." + RESET;
    clearScreen();
}
 else if (hubSlot == 1) {
                        if (player.healerSaved) {
                            player.hp = player.maxHp;
                            player.mana = player.maxMana;
                            roomMessage = GREEN + BOLD + "Целительница у алтаря полностью восстановила здоровье и ману!" + RESET;
                        } else {
                            roomMessage = YELLOW + "Алтарь холоден. Спасите целительницу в Обители снов, чтобы пробудить его." + RESET;
                        }
                    } else if (hubSlot == 2) {
                        roomMessage = RED + "Горн потух, а наковальня покрыта пылью. Здесь можно будет ковать оружие после квеста." + RESET;
                    } else if (hubSlot == 3) {
                        roomMessage = MAGENTA + "Древние руны на обелиске запечатаны. Магические улучшения откроются после квеста." + RESET;
                    } else if (hubSlot == 4) {
                        roomMessage = GREEN + "Тяжёлая решётка заперта. Тайник гильдии воров откроется позже." + RESET;
                    } else if (hubSlot == 5) {
                        roomMessage = CYAN + "Пустая каменная ниша. Место для будущих построек лагеря." + RESET;
                    } else if (hubSlot == 6) {
                        currentRoom = rooms[currentRoom].exits[0];

                        roomMessage = CYAN + "Вы отправились в подземелье: " + rooms[currentRoom].title + "." + RESET;
                        break;
                    }
                }
                continue;
            }



// Встреча с целительницей в зачищенной Обители снов
if (rooms[currentRoom].cleared && rooms[currentRoom].title == "Обитель снов" && !player.healerSaved) {
    handleHealerRoomEvent(rooms, currentRoom, player);
    if (player.healerSaved) {
        roomMessage = GREEN + BOLD + "Вы спасли целительницу! Она ждёт вас в лагере [T]." + RESET;
    }
}


            int roomSel = 2; // Начинаем по центру зала (секция 3 из 5)
            clearScreen();
            while (true) {
                cout << "\033[H\033[?25l";
                printCentered(YELLOW + BOLD + "=== [" + to_string(currentRoom + 1) + "] " + rooms[currentRoom].title + " ===" + RESET);
                printCentered(rooms[currentRoom].description);
                cout << endl;

                drawExplorableRoomScene(rooms[currentRoom], player, roomSel);

                string hpLine = "HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET;
                if (classUsesMana(player.hClass)) {
                    hpLine += " | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET;
                }
                hpLine += " | Урон: " + YELLOW + to_string((int)player.dmg) + RESET
                        + " | Отмычки: " + YELLOW + to_string(player.lockpicks) + RESET
                        + " | Алтари: " + MAGENTA + to_string(player.portableAltars) + RESET
                        + " | Золото: " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET;

                cout << endl;
                printCentered(CYAN + BOLD + "Секция " + to_string(roomSel + 1) + ": " + RESET + getFeatureDesc(rooms[currentRoom].features[roomSel], rooms, player));
                printCentered(hpLine);
                printCentered("──────────────────────────────────────────────────────────────────────────────────────────────────────────────────");
                printCentered(roomMessage);
                printCentered("──────────────────────────────────────────────────────────────────────────────────────────────────────────────────");
                string tpHint = (player.hClass == HeroClass::Mage) ? "[T] ТП (1MP)" : "[T] Свиток ТП";
                printCentered(CYAN + "[←/→] идти | [Enter] действие | [1-5] секция | [I] сумка | [M] карта | " + MAGENTA + tpHint + RESET + " | [Esc] пауза");
                cout << "\033[J";




                                MenuKey rk = readMenuKey();
                if (rk == MenuKey::Left || rk == MenuKey::Up)    { roomSel = (roomSel + 4) % 5; continue; }
                if (rk == MenuKey::Right || rk == MenuKey::Down) { roomSel = (roomSel + 1) % 5; continue; }
                if (rk == MenuKey::Key1) roomSel = 0;
                else if (rk == MenuKey::Key2) roomSel = 1;
                else if (rk == MenuKey::Key3) roomSel = 2;
                else if (rk == MenuKey::Key4) roomSel = 3;
                else if (rk == MenuKey::Key5) roomSel = 4;
                else if (rk == MenuKey::KeyI) {
                    cout << "\033[?25h";
                    int invRes = openInventory(player, rooms, currentRoom, false);
                    if (invRes == 3) {
                        int dest = selectTeleportDestination(rooms, currentRoom);
                        if (dest >= 0) { currentRoom = dest; roomMessage = MAGENTA + BOLD + "Свиток телепортации перенёс вас в: " + rooms[currentRoom].title + "!" + RESET; break; }
                        else { player.tpScrolls++; roomMessage = YELLOW + "Телепортация отменена, свиток возвращён в сумку." + RESET; }
                    } else {
                        roomMessage = (invRes == 1) ? (GREEN + "Вы использовали зелье из инвентаря." + RESET) : (CYAN + "Вы закрыли инвентарь." + RESET);
                    }
                    clearScreen(); continue;
                } else if (rk == MenuKey::KeyM) {
                    cout << "\033[?25h"; openMapWindow(rooms, currentRoom); clearScreen(); continue;
                } else if (rk == MenuKey::Escape) {
                    cout << "\033[?25h"; flushPlayTime();
                    if (openPauseMenu(player, rooms, currentRoom, activeSlot, roomMessage) == 1) { backToMenu = true; break; }
                    clearScreen(); continue;
                } else if (rk != MenuKey::Enter) continue;

                cout << "\033[?25h";
                RoomFeature& chosen = rooms[currentRoom].features[roomSel];
                if (chosen.type == FeatureType::Door && chosen.targetRoom >= 0) {
                    currentRoom = chosen.targetRoom;
                    roomMessage = CYAN + "Вы вошли в зал: " + rooms[currentRoom].title + "." + RESET;
                    bool isSpecial = rooms[currentRoom].hasTrader || rooms[currentRoom].isBossRoom
                                  || rooms[currentRoom].title == "Запечатанное святилище" || rooms[currentRoom].title == "Обитель снов";
                    if (rooms[currentRoom].cleared && !isSpecial && (rand() % 100) < 35) {
                        Enemy ambushEnemy = createAmbushEnemy(currentRoom, rooms[currentRoom]);
                        clearScreen(); drawMap(rooms, currentRoom);
                        cout << RED << BOLD << "\n  ⚠ ЗАСАДА В ЗАЧИЩЕННОЙ КОМНАТЕ! На пути встаёт: " << ambushEnemy.name << " ⚠\n\n" << RESET;
                        cout << "Нажмите [Enter] для начала боя...";
                        while (readMenuKey() != MenuKey::Enter) {}
                        if (!startBattle(rooms, currentRoom, player, ambushEnemy)) {
                            cout << "\nНажмите [Enter], чтобы вернуться в меню...";
                            while (readMenuKey() != MenuKey::Enter) {}
                            backToMenu = true;
                        } else {
                            roomMessage = YELLOW + "Вы отбили внезапную засаду в комнате «" + rooms[currentRoom].title + "»!" + RESET;
                        }
                    }
                    break;
                } else {
                    interactWithRoomFeature(rooms[currentRoom], roomSel, player, roomMessage);
                    clearScreen();
                }
            }
        }
    }
    return 0;
}


    