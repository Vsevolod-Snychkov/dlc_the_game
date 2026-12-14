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

            if (r.features[slot].type == FeatureType::Empty) {
                r.features[slot] = {FeatureType::Door, target, arrow, false, false, 0, 0};
            }
        }

        if (i == 2) {
            r.features[2] = {FeatureType::Npc, -1, "", false, false, 4, 0};
        }
        for (int s = 1; s <= 3; s++) {
            if (r.features[s].type != FeatureType::Empty) continue;
            int roll = rand() % 100;
            if (roll < 35) {
                bool isLocked = (rand() % 100) < 40;
                int loot = isLocked ? (2 + rand() % 2) : (rand() % 3);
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
    auto addLink = [&](int a, int b) {
        dungeon[a].exits.push_back(b);
        dungeon[b].exits.push_back(a);
    };

    auto makeRoom = [&](string title, string desc, bool boss, bool cleared, bool trader, bool disc,
                        Enemy en, int arm, int arms, vector<int> exits, int fl, int gx, int gy) {
        Room r;
        r.title = title; r.description = desc; r.isBossRoom = boss; r.cleared = cleared;
        r.hasTrader = trader; r.discovered = disc; r.enemy = en;
        r.armorReward = arm; r.armsReward = arms; r.exits = exits;
        r.floor = fl; r.gridX = gx; r.gridY = gy;
        return r;
    };


    vector<string> names = {
        "Сырой коридор", "Оружейная стражи", "Заброшенный склеп",
        "Пыточная камера", "Грибной грот", "Разрушенная библиотека",
        "Подземный мост", "Алтарь теней", "Казармы орков", "Зал костей",
        "Тайник контрабандистов", "Затопленный переход"
    };
    vector<string> descs = {
        "Сырой каменный зал. С потолка мерно капает вода.",
        "Вдоль стен стоят ржавые стойки для оружия и щитов.",
        "В воздухе витает запах древней пыли и сырости.",
        "На стенах видны следы старых сражений и копоть от факелов."
    };

        // Сдвигаем основную ветку вправо на 1 клетку (X = 0..9 -> ширина сетки W = 10)
    // Вход (0) на X=0, Y=2; Комната 2 (1) на X=1, Y=2; Комната 3 (2) на X=2, Y=2; Перекрёсток (3) на X=5, Y=2
        // Основная ветка: X = 0, 1, 2, 3 (без разрывов!)
    dungeon.push_back(makeRoom("Вход и лагерь торговца", "Безопасный каменный зал у входа.", false, false, true, true, Enemy("Гоблин", 18, 4, 12, 10), 12, 3, {}, 1, 0, 2));
    dungeon.push_back(makeRoom(names[rand() % names.size()], descs[rand() % descs.size()], false, false, false, false, Enemy("Гоблин", 26, 6, 15, 15), 12, 3, {}, 1, 1, 2));
    dungeon.push_back(makeRoom(names[rand() % names.size()], descs[rand() % descs.size()], false, false, false, false, Enemy("Орк-воин", 38, 8, 20, 5), 12, 3, {}, 1, 2, 2));
    dungeon.push_back(makeRoom("Перекрёсток теней", "Отсюда коридоры расходятся на север и юг замка.", false, false, false, false, Enemy("Призрак", 34, 9, 24, 35), 13, 3, {}, 1, 3, 2));
    addLink(0, 1); addLink(1, 2); addLink(2, 3);

    int up1 = (int)dungeon.size();
    dungeon.push_back(makeRoom("Верхний бастион", "Продуваемый сквозняками ярус у бойниц.", false, false, false, false, Enemy("Скелет-воин", 58, 13, 28, 10), 14, 4, {}, 1, 4, 1));
    dungeon.push_back(makeRoom("Зал забытых знамён", "Порванные штандарты свисают с балок.", false, false, false, false, Enemy("Призрак", 52, 14, 30, 40), 14, 4, {}, 1, 5, 1));
    dungeon.push_back(makeRoom("Северная караульня", "Укреплённый пост перед тронным крылом.", false, false, false, false, Enemy("Темный рыцарь", 95, 20, 42, 10), 15, 4, {}, 1, 6, 1));
    addLink(3, up1); addLink(up1, up1 + 1); addLink(up1 + 1, up1 + 2);

    int dn1 = (int)dungeon.size();
    dungeon.push_back(makeRoom("Нижние казематы", "Сырые камеры с ржавыми решётками.", false, false, false, false, Enemy("Темный алхимик", 56, 17, 32, 15), 14, 4, {}, 1, 4, 3));
    dungeon.push_back(makeRoom("Затопленный переход", "Вода доходит до щиколоток, впереди виден пролом.", false, false, false, false, Enemy("Скелет-воин", 65, 15, 34, 10), 14, 4, {}, 1, 5, 3));
    dungeon.push_back(makeRoom("Южная крипта", "Склеп древних стражей замка.", false, false, false, false, Enemy("Кровавый рыцарь", 115, 22, 48, 5), 15, 4, {}, 1, 6, 3));
    addLink(3, dn1); addLink(dn1, dn1 + 1); addLink(dn1 + 1, dn1 + 2);

    int gateIdx = (int)dungeon.size();
    dungeon.push_back(makeRoom("Преддверие Трона", "Массивные врата ведут в главный зал Властелина.", false, false, false, false, Enemy("Темный рыцарь", 105, 21, 45, 10), 15, 5, {}, 1, 7, 2));
    addLink(up1 + 2, gateIdx); addLink(dn1 + 2, gateIdx);

    int bossIdx = (int)dungeon.size();
    dungeon.push_back(makeRoom("Тронный зал Тьмы", "Огромный зал с черным троном.", true, false, false, false, Enemy("Темный Властелин (БОСС)", 260, 30, 0, 15), 16, 5, {}, 1, 8, 2));
    addLink(gateIdx, bossIdx);

    int deepIdx = (int)dungeon.size();
    dungeon.push_back(makeRoom("Сокровищница Бездны", "Потайной грот в самом низу яруса. Охраняется палачом.", false, false, false, false, Enemy("Кровавый рыцарь", 125, 23, 60, 10), 16, 5, {}, 1, 5, 4));
    addLink(dn1 + 1, deepIdx);

    // Тайник [R] ровно над 2-й комнатой (X=1, Y=1)
    int secretIdx = (int)dungeon.size();
    player.relicRoomIndex = secretIdx;
    dungeon.push_back(makeRoom("Запечатанное святилище", "Древний тайный зал, где покоится классовая реликвия.", false, false, false, false, Enemy("Кровавый рыцарь", 115, 22, 55, 10), 15, 5, {1}, 1, 1, 1));

    // Верхняя галерея: подъём на (X=2, Y=1) и три зала на Y=0 (X=2, 3, 4) — ни одна клетка не пересекается!
    int qStart = (int)dungeon.size();
    player.galleryStartIndex = qStart;
    dungeon.push_back(makeRoom("Подъём в галерею", "Винтовая каменная лестница, ведущая на верхний ярус.", false, false, false, false, Enemy("Скелет-воин", 46, 11, 24, 10), 14, 4, {2, qStart + 1}, 1, 2, 1));
    dungeon.push_back(makeRoom("Западная галерея", "Узкий верхний переход с разбитыми витражами.", false, false, false, false, Enemy("Призрак", 55, 14, 30, 35), 14, 4, {qStart, qStart + 2}, 1, 2, 0));
    dungeon.push_back(makeRoom("Зал забытых статуй", "Вдоль стен застыли каменные изваяния.", false, false, false, false, Enemy("Темный алхимик", 75, 19, 40, 15), 15, 4, {qStart + 1, qStart + 3}, 1, 3, 0));
    dungeon.push_back(makeRoom("Обитель снов", "Высокий купольный зал в глубине галереи.", false, false, false, false, Enemy("Кровавый рыцарь", 115, 22, 55, 5), 16, 5, {qStart + 2}, 1, 4, 0));

    populateRoomFeatures(dungeon);
    dungeon[2].features[1] = {FeatureType::Door, qStart, "/\\", true, false, 0, 0};
    return dungeon;

}
   

string getFeatureDesc(const RoomFeature& f, const vector<Room>& rooms, const Hero& player) {
        if (f.type == FeatureType::Door && f.targetRoom >= 0) {
        if (f.locked) {
            return RED + BOLD + "Массивная дверь с тяжёлым засовом [Enter — осмотреть]" + RESET;
        }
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
        else if (f.lootType == 5) {
            int cnt = 1 + (rand() % 2);
            player.stolenGoods += cnt;
            msg = MAGENTA + BOLD + "Найдены трофеи стражи (+" + to_string(cnt) + " шт.)! Скупщик [V] в лагере дорого их купит." + RESET;
        }
        else { chooseReward(player, room.armorReward, room.armsReward); msg = CYAN + BOLD + "Вы забрали ценное снаряжение!" + RESET; }

        if (f.type == FeatureType::Chest && player.hClass == HeroClass::Rogue && player.classPassive == 3) {
            int extra = 5 + rand() % 8;
            player.gold += extra;
            msg += YELLOW + " (Карманник: +" + to_string(extra) + "g)" + RESET;
        }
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
    initLocalization();


    // Внешний цикл: позволяет возвращаться в главное меню после игры
    while (true) {
        Hero player;
        vector<Room> rooms;
        int currentRoom = 0;
        int activeSlot = 0;
        

        // ================= МЕНЮ И ВЫБОР ПРОФИЛЯ =================
        int menuSelection = 0; // 0 = Играть, 1 = Язык, 2 = Выйти
        clearScreen();
        while (true) {
            cout << "\033[H\033[?25l" << endl;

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

            string sub = tr("game_subtitle");
            int subPad = std::max(0, 56 - getVisibleLength(sub));
            int subL = subPad / 2, subR = subPad - subL;
            printCentered(CYAN + BOLD + "║" + string(subL, ' ') + YELLOW + sub + CYAN + string(subR, ' ') + "║" + RESET);
            printCentered(CYAN + BOLD + "╚════════════════════════════════════════════════════════╝" + RESET);
            cout << endl << endl;

            auto formatMenuBtn = [&](int idx, const string& text, const string& color) {
                string inner = (menuSelection == idx)
                    ? ("► [ " + text + " ]")
                    : ("  " + text);
                int pad = std::max(0, 28 - getVisibleLength(inner));
                if (menuSelection == idx) {
                    return "│ " + CYAN + BOLD + inner + string(pad, ' ') + RESET + " │";
                }
                return "│ " + color + inner + string(pad, ' ') + RESET + " │";
            };

            printCentered("┌──────────────────────────────┐");
            printCentered(formatMenuBtn(0, tr("menu_play"), GREEN));
            printCentered(formatMenuBtn(1, tr("menu_lang"), YELLOW));
            printCentered(formatMenuBtn(2, tr("menu_exit"), RED));
            printCentered("└──────────────────────────────┘");

            cout << endl;
            printCentered(YELLOW + tr("menu_controls") + RESET);

            MenuKey key = readMenuKey();
            if (key == MenuKey::Up) {
                menuSelection = (menuSelection + 2) % 3;
                continue;
            } else if (key == MenuKey::Down) {
                menuSelection = (menuSelection + 1) % 3;
                continue;
            } else if (key == MenuKey::Key1) {
                menuSelection = 0;
            } else if (key == MenuKey::Key2) {
                menuSelection = 1;
            } else if (key == MenuKey::Key3) {
                menuSelection = 2;
            } else if (key != MenuKey::Enter) {
                continue;
            }

            if (menuSelection == 1) {
                toggleLanguage();
                clearScreen();
                continue;
            }

            cout << "\033[?25h";
            if (menuSelection == 2) {
                clearScreen();
                cout << tr("msg_exit_game") << endl;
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
                            int lootRoll = (rand() % 100 < 55) ? 5 : (rand() % 4); // 5 = трофеи для скупщика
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
                        "5. Теневая решётка [V] — Скупщик скраденного",
                        "6. Пустая ниша",
                        "7. Отправиться в подземелье -> [" + to_string(rooms[currentRoom].exits[0] + 1) + "] " + rooms[rooms[currentRoom].exits[0]].title
                    };


                    bool hasQuest = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate)
                                 || (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);
                    string questTag = (hubSlot == 0 && hasQuest) ? (YELLOW + BOLD + "  [! ДОСТУПЕН КВЕСТ !]" + RESET) : "";

                    cout << endl;
                    printCentered(CYAN + BOLD + "Выбрано: " + RESET + YELLOW + BOLD + titles[hubSlot] + RESET + questTag);
                    printCentered("HP: " + GREEN + to_string((int)player.hp) + "/" + to_string((int)player.maxHp) + RESET
                        + (player.maxMana > 0 ?  (" | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET) : "")
                        + " | Урон: " + YELLOW + to_string((int)player.dmg) + RESET
                        + " | Золото: " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET);

                        drawHubMap(rooms, currentRoom);
                    cout << "\033[J";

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
                        interactWithFence(player);
                        roomMessage = GREEN + "Вы отошли от Теневой решётки Скупщика." + RESET;
                        clearScreen();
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
                if (player.maxMana > 0) {
                    hpLine += " | MP: " + BLUE + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET;
                }

                hpLine += " | Урон: " + YELLOW + to_string((int)player.dmg) + RESET
                        + " | Отмычки: " + YELLOW + to_string(player.lockpicks) + RESET
                        + " | Алтари: " + MAGENTA + to_string(player.portableAltars) + RESET
                        + " | Золото: " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET;

                cout << endl;
                printCentered(CYAN + BOLD + "Секция " + to_string(roomSel + 1) + ": " + RESET + getFeatureDesc(rooms[currentRoom].features[roomSel], rooms, player));
                printCentered(hpLine);
                int sepW = std::min(114, std::max(60, getTerminalWidth() - 4));
                string sepLine = "";
                for (int s = 0; s < sepW; s++) sepLine += "─";
                printCentered(sepLine);
                printCentered(roomMessage);
                printCentered(sepLine);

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
                if (chosen.locked) {
                        vector<string> doorArt = {
                            ".------------.",
                            "/   |      |   \\",
                            "|    |      |    |",
                            "| ===[######]=== |",
                            "|    |  ()  |    |",
                            "|    |      |    |",
                            "_|____|______|____|_"
                        };
                        while (chosen.locked) {
                            vector<string> speech = player.galleryDoorInspected
                                ? vector<string>{
                                    "Тяжёлый железный засов намертво вмурован в старую кладку.",
                                    "Отмычкой здесь не справиться, но камни вокруг петель крошатся —",
                                    "направленный взрыв или мощное заклинание легко выбьют проход!"
                                  }
                                : vector<string>{
                                    "Путь наверх преграждает массивная окованная дверь.",
                                    "Створки стянуты толстым железным засовом без замочной скважины."
                                  };

                            vector<string> opts = { "Отойти", "Изучить дверь" };
                            vector<int> codes = { 0, 1 };
                            if (player.galleryDoorInspected && player.bombs > 0) {
                                opts.push_back(RED + "Кинуть бомбу (в сумке: " + to_string(player.bombs) + " шт.)" + RESET);
                                codes.push_back(2);
                            }
                            bool canBlastMagic = (player.hClass == HeroClass::Mage) && player.galleryDoorInspected;
                            if (canBlastMagic) {
                                opts.push_back(MAGENTA + "Взорвать заклинанием (Огненный шар / Метеорит — 2 MP)" + RESET);
                                codes.push_back(3);
                            }

                            int dAct = showDialog("МАССИВНАЯ ДВЕРЬ С ЗАСОВОМ", YELLOW, doorArt, speech, opts);
                            if (dAct <= 0) { roomMessage = CYAN + "Вы отошли от запертой двери." + RESET; break; }
                            if (codes[dAct] == 1) { player.galleryDoorInspected = true; continue; }

                            if (codes[dAct] == 2) {
                                player.bombs--;
                                chosen.locked = false;
                                rooms[currentRoom].exits.push_back(chosen.targetRoom);
                                for (int k = 0; k < 4; k++) rooms[chosen.targetRoom + k].discovered = true;
                                if (!player.healerQuestAccepted) player.galleryDoorBlasted = true;
                                roomMessage = RED + BOLD + "ГРОХОТ ВЗРЫВА! Бомба разнесла засов в щепки — проход в галерею открыт!" + RESET;
                            } else if (codes[dAct] == 3) {
                                if (player.mana < 2) {
                                    showDialog("НЕДОСТАТОЧНО МАНЫ", BLUE, doorArt, { "Для взрывного заклинания требуется минимум 2 MP!" }, { "Понятно" });
                                    continue;
                                }
                                                                player.mana -= 2;
                                chosen.locked = false;
                                rooms[currentRoom].exits.push_back(chosen.targetRoom);
                                for (int k = 0; k < 4; k++) rooms[chosen.targetRoom + k].discovered = true;

                                if (!player.healerQuestAccepted) player.galleryDoorBlasted = true;
                                roomMessage = MAGENTA + BOLD + "ОГНЕННЫЙ ШАР! Взрыв пламени выбил массивную дверь с петель!" + RESET;
                            }
                        }
                        clearScreen();
                        continue;
                    }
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


    