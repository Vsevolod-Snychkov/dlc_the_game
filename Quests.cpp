#include "Quests.h"
#include "GameLogic.h"
#include "UI.h"
#include <iostream>
#include <algorithm>
#include "classes/ClassManager.h"


using namespace std;

void drawTraderDialogHeader(const string& speechLine1, const string& speechLine2 = "", const string& speechLine3 = "") {

        cout << "\033[H\033[?25l";

    printCentered(CYAN + "//===============================================================================\\\\" + RESET);
    printCentered(CYAN + "||                                                                               ||" + RESET);
    printCentered(CYAN + "||" + RESET + YELLOW + "                                   .-------.                                   " + RESET + CYAN + "||" + RESET);
    printCentered(CYAN + "||" + RESET + YELLOW + "                                  /  _   _  \\                                  " + RESET + CYAN + "||" + RESET);
    printCentered(CYAN + "||" + RESET + YELLOW + "                                 |  (o) (o)  |                                 " + RESET + CYAN + "||" + RESET);
    printCentered(CYAN + "||" + RESET + YELLOW + "                                  \\    ^    /                                  " + RESET + CYAN + "||" + RESET);
    printCentered(CYAN + "||" + RESET + YELLOW + "                                 .-'-------'-.                                 " + RESET + CYAN + "||" + RESET);
    printCentered(CYAN + "||" + RESET + YELLOW + "                                /  |  [T]  |  \\                                " + RESET + CYAN + "||" + RESET);
    printCentered(CYAN + "||                                                                               ||" + RESET);
    printCentered(CYAN + "||" + RESET + "   +-------------------------------------------------------------------------+   " + CYAN + "||" + RESET);

    auto padSpeech = [](const string& txt) {
        int vis = 0;
        bool esc = false;
        for (size_t i = 0; i < txt.size(); i++) {
            unsigned char c = static_cast<unsigned char>(txt[i]);
            if (esc) { if (c == 'm') esc = false; }
            else if (c == '\033') esc = true;
            else if ((c & 0xC0) != 0x80) vis++;
        }
        int spaces = std::max(0, 71 - vis);
        return "   | " + txt + string(spaces, ' ') + " |   ";
    };

    printCentered(CYAN + "||" + RESET + padSpeech(speechLine1) + CYAN + "||" + RESET);
    if (!speechLine2.empty()) printCentered(CYAN + "||" + RESET + padSpeech(speechLine2) + CYAN + "||" + RESET);
    if (!speechLine3.empty()) printCentered(CYAN + "||" + RESET + padSpeech(speechLine3) + CYAN + "||" + RESET);

}void openTraderMonstersMenu(const Hero& player) {
    int sel = 0;
    string line1 = "«В основном всё, что населяет замок, враждебно к тебе — поэтому я и";
    string line2 = " основался у входа. Вглубь идти смысла нет: там никто не хочет";
    string line3 = " торговать! О ком из обитателей тебе рассказать?»";

    clearScreen();

    while (true) {
        drawTraderDialogHeader(line1, line2, line3);

        vector<string> options = {
            "1. Гоблины",
            "2. Орки",
            "3. Скелеты",
            "4. Призраки"
        };
        if (player.metDeepEnemies) {
            options.push_back("5. О других врагах*");
        }
        options.push_back(to_string(options.size() + 1) + ". Назад");

        int total = static_cast<int>(options.size());
        if (sel >= total) sel = 0;

        printCentered("┌───────────────────────────────────┐");
        for (int i = 0; i < total; i++) {
            int realVis = 0;
            for (unsigned char c : options[i]) if ((c & 0xC0) != 0x80) realVis++;
            int totalVis = (i == sel) ? (8 + realVis) : (6 + realVis);
            int pad = std::max(0, 35 - totalVis);

            string row = (i == sel)
                ? ("│ " + CYAN + BOLD + "► [ " + options[i] + " ]" + RESET)
                : ("│     " + options[i]);
            printCentered(row + string(pad, ' ') + "│");
        }
        printCentered("└───────────────────────────────────┘");
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-" + to_string(total) + "] — выбор, [Enter] — спросить, [Esc] — назад" + RESET);

            cout << "\033[J";


                MenuKey k = readMenuKey();
        if (k == MenuKey::Up) { sel = (sel + total - 1) % total; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % total; continue; }
              if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }

        if (k == MenuKey::Key1 && total >= 1) sel = 0;
        else if (k == MenuKey::Key2 && total >= 2) sel = 1;
        else if (k == MenuKey::Key3 && total >= 3) sel = 2;
        else if (k == MenuKey::Key4 && total >= 4) sel = 3;
        else if (k == MenuKey::Key5 && total >= 5) sel = 4;
        else if (k == MenuKey::Key6 && total >= 6) sel = 5;
        else if (k != MenuKey::Enter) continue;
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }
        if (sel == total - 1) { cout << "\033[?25h"; return; }

        if (sel == total - 1) {
            return;
        } else if (sel == 0) {
            line1 = "«Гоблинов я видел издалека, когда только тащил сюда свой ларь.";
            line2 = " Мелкие, трусливые, но в карманах вечно звенит золото. Бьют несильно,";
            line3 = " зато вертлявые — так и норовят увернуться в последний миг.»";
        } else if (sel == 1) {
            line1 = "«Орков-воинов я тоже приметил издалека — и, слава небу, ближе не";
            line2 = " подходил. Грубая гора мышц и ржавого железа. Неповоротливы, но если";
            line3 = " уж замахнутся своей дубиной — мало не покажется.»";
        } else if (sel == 2) {
            line1 = "«Скелетов я разглядел из-за угла, когда сунулся чуть дальше первого";
            line2 = " зала. Голые кости да старый клинок. Обычной сталью их рубить тяжко,";
            line3 = " тут бы пригодился огонь или дробящий удар.»";
        } else if (sel == 3) {
            line1 = "«А вот призрака я видел вблизи! Выплыл из стены — я бросил тюк и";
            line2 = " драпал до входа без оглядки! Обычный меч сквозь него проходит,";
            line3 = " его только магией брать.»";
        } else if (sel == 4 && player.metDeepEnemies) {
            line1 = "«Ох, нет, путник, тут я знаю не больше твоего! Я торговец, а не";
            line2 = " безумец, и не настолько храбр, чтобы соваться так глубоко в этот";
            line3 = " проклятый замок.»";
        }
    }
}

void openTraderTalkMenu(Hero& player, vector<Room>& rooms) {
    int sel = 0;
    clearScreen();

    while (true) {
        bool q1 = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate);
        bool q2 = (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);

        drawTraderDialogHeader("«Спрашивай, путник. Пока костёр горит, можем поболтать.»");

        vector<string> topics = { "Знаешь что-нибудь о замке и обитателях?" };
        vector<int> codes = { 1 };
        if (q1) { topics.push_back("[!] Странный сквозняк во второй комнате"); codes.push_back(2); }
        if (q2) { topics.push_back("[!] Пропавшая девушка в верхних галереях"); codes.push_back(3); }
        topics.push_back("Назад");
        codes.push_back(0);

        int total = static_cast<int>(topics.size());
        if (sel >= total) sel = 0;

        printCentered("┌───────────────────────────────────────────────────────┐");
        for (int i = 0; i < total; i++) {
            string label = to_string(i + 1) + ". " + topics[i];
            int realVis = 0;
            for (unsigned char c : label) if ((c & 0xC0) != 0x80) realVis++;
            string col = (codes[i] == 2 || codes[i] == 3) ? (YELLOW + BOLD) : "";
            string row = (i == sel)
                ? ("│ " + CYAN + BOLD + "► [ " + col + label + RESET + CYAN + BOLD + " ]" + RESET)
                : ("│     " + col + label + RESET);
            int pad = std::max(0, 55 - ((i == sel) ? (8 + realVis) : (6 + realVis)));
            printCentered(row + string(pad, ' ') + "│");
        }
        printCentered("└───────────────────────────────────────────────────────┘");
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-" + to_string(total) + "] — выбор, [Enter] — выбрать, [Esc] — назад" + RESET);
        cout << "\033[J";

        MenuKey k = readMenuKey();
        if (k == MenuKey::Up) { sel = (sel + total - 1) % total; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % total; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }
        if (k == MenuKey::Key1 && total >= 1) sel = 0;
        else if (k == MenuKey::Key2 && total >= 2) sel = 1;
        else if (k == MenuKey::Key3 && total >= 3) sel = 2;
        else if (k == MenuKey::Key4 && total >= 4) sel = 3;
        else if (k != MenuKey::Enter) continue;

        cout << "\033[?25h";
        int chosen = codes[sel];
        if (chosen == 0) return;
        else if (chosen == 1) { openTraderMonstersMenu(player); clearScreen(); }
        else if (chosen == 2) { talkToTraderQuest(player, rooms); clearScreen(); }
        else if (chosen == 3) { talkToTraderHealerQuest(player, rooms); clearScreen(); }
    }
}


    void interactWithTrader(Hero& player, vector<Room>& rooms) {
    int sel = 0;
    clearScreen();

    while (true) {
        bool hasQuest = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate)
                     || (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);

        drawTraderDialogHeader(
            "«Добро пожаловать в мою лавку, путник! Присаживайся у огня.",
            " Можем поторговать припасами или перекинуться парой слов.»"
        );

        string talkLabel = hasQuest ? "2. Говорить [!]" : "2. Говорить";

        printCentered("┌──────────────────────────────────┐");
        printCentered(sel == 0 ? ("│ " + GREEN + BOLD + "► [ 1. Торговать ]               " + RESET + "│")
                               : ("│     1. Торговать                 │"));
        printCentered(sel == 1 ? ("│ " + YELLOW + BOLD + "► [ " + talkLabel + (hasQuest ? " ]            " : " ]                ") + RESET + "│")
                               : ("│     " + (hasQuest ? (YELLOW + BOLD + talkLabel + RESET + "              │") : "2. Говорить                  │")));
        printCentered(sel == 2 ? ("│ " + RED + BOLD + "► [ 3. Уйти ]                    " + RESET + "│")
                               : ("│     3. Уйти                      │"));
        printCentered("└──────────────────────────────────┘");
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-3] — выбор, [Enter] — подтвердить, [Esc] — уйти" + RESET);
        cout << "\033[J";

        MenuKey k = readMenuKey();
        if (k == MenuKey::Up) { sel = (sel + 2) % 3; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % 3; continue; }
        if (k == MenuKey::Escape || k == MenuKey::Key3) { cout << "\033[?25h"; return; }
        if (k == MenuKey::Key1) sel = 0;
        else if (k == MenuKey::Key2) sel = 1;
        else if (k != MenuKey::Enter) continue;

        cout << "\033[?25h";
        if (sel == 0) { openTrader(player); clearScreen(); }
        else if (sel == 1) { openTraderTalkMenu(player, rooms); clearScreen(); }
        else if (sel == 2) return;
    }
}

void talkToTraderQuest(Hero& player, vector<Room>& rooms) {
    clearScreen();
    cout << YELLOW << BOLD << "======================================================" << endl;
    cout << "           РАЗГОВОР С ТОРГОВЦЕМ (ТАЙНА ЗАМКА)          " << endl;
    cout << "======================================================" << RESET << endl << endl;

    cout << YELLOW << "            .-------." << endl;
    cout << "           /  _   _  \\" << endl;
    cout << "          |  (o) (o)  |" << endl;
    cout << "           \\    ^    /" << endl;
    cout << "          .-'-------'-." << endl;
    cout << "         /  |  [T]  |  \\" << RESET << endl << endl;

    string relicName = getClassRelicName(player.hClass);


    int rIdx = player.relicRoomIndex;
    if (rIdx < 0 || rIdx >= static_cast<int>(rooms.size())) {
        rIdx = static_cast<int>(rooms.size()) - 1;
    }

    cout << CYAN << "Торговец понижает голос и оглядывается по сторонам:" << RESET << endl;
    cout << "«Слушай, путник... Ты помог мне обустроить лагерь, и я тебе доверяю." << endl;
    cout << "Во второй комнате (" << YELLOW << "[2] " << rooms[1].title << RESET << ") есть замаскированный" << endl;
    cout << "ход вверх, ведущий в " << YELLOW << "Запечатанное святилище" << RESET << "." << endl;
    cout << "Там элитный страж охраняет древнюю реликвию — " << MAGENTA << BOLD << relicName << RESET << "." << endl;
    cout << "Эта вещь раскроет истинную силу твоего класса!»" << endl << endl;

    cout << "Принять наводку и открыть тайник (" << GREEN << "1" << RESET << ") | Вернуться (" << RED << "2" << RESET << "): ";
    int act = getSafeInput();
        if (act == 1) {
        player.relicQuestAccepted = true;
        rooms[1].exits.push_back(rIdx); // Открываем проход вверх из 2-й комнаты
        rooms[1].features[2] = {FeatureType::Door, rIdx, "/\\", false, false, 0, 0}; // <-- ВСТАВИТЬ ЭТУ СТРОКУ
        rooms[rIdx].discovered = true;   // Помечаем комнату на карте как [R]
        cout << endl << GREEN << "Тайный ход открыт! Смотрите на карту: ответвление ВВЕРХ от 2-й комнаты [R]!" << RESET << endl;
    }


    cout << endl << "Нажмите " << GREEN << "1" << RESET << ", чтобы закончить разговор: ";
    getSafeInput();
}

void talkToTraderHealerQuest(Hero& player, vector<Room>& rooms) {
    clearScreen();
    cout << YELLOW << BOLD << "======================================================" << endl;
    cout << "         РАЗГОВОР С ТОРГОВЦЕМ (ПРОПАВШАЯ ДЕВУШКА)     " << endl;
    cout << "======================================================" << RESET << endl << endl;

    cout << YELLOW << "            .-------." << endl;
    cout << "           /  _   _  \\" << endl;
    cout << "          |  (o) (o)  |" << endl;
    cout << "           \\    ^    /" << endl;
    cout << "          .-'-------'-." << endl;
    cout << "         /  |  [T]  |  \\" << RESET << endl << endl;

    cout << CYAN << "Торговец смотрит на купленные вами свитки и качает головой:" << RESET << endl;
    cout << "«Вижу, ты знаешь толк в свитках телепортации... До тебя в замок" << endl;
    cout << "заходила молодая целительница. Она переоценила свои силы и ушла в" << endl;
    cout << "верхние галереи над третьей комнатой (" << YELLOW << "[3] " << rooms[2].title << RESET << ")." << endl;
    cout << "У неё не было свитка портала, и она могла угодить в ловушку." << endl;
    cout << "Если спасёшь её и отдашь ей один свиток — она отблагодарит тебя!»" << endl << endl;

    cout << "Открыть проход в верхнюю галерею (" << GREEN << "1" << RESET << ") | Позже (" << RED << "2" << RESET << "): ";
    int act = getSafeInput();
        if (act == 1 && player.galleryStartIndex >= 0) {
        player.healerQuestAccepted = true;
        int qStart = player.galleryStartIndex;
        rooms[2].exits.push_back(qStart); // Открываем ход ВВЕРХ из 3-й комнаты
        rooms[2].features[3] = {FeatureType::Door, qStart, "/\\", false, false, 0, 0}; // <-- ВСТАВИТЬ ЭТУ СТРОКУ
        rooms[qStart].discovered = true;
        rooms[qStart + 1].discovered = true;
        rooms[qStart + 2].discovered = true;
        cout << endl << GREEN << "Проход в верхнюю галерею [+]---[+]---[+] открыт над 3-й комнатой!" << RESET << endl;
    }


    cout << endl << "Нажмите " << GREEN << "1" << RESET << ", чтобы закончить разговор: ";
    getSafeInput();
}

void handleHealerRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player) {
    clearScreen();
    cout << CYAN << BOLD << "======================================================" << endl;
    cout << "             ВСТРЕЧА В ОБИТЕЛИ СНОВ                   " << endl;
    cout << "======================================================" << RESET << endl << endl;

    cout << MAGENTA << "        .---." << endl;
    cout << "       / o o \\" << endl;
    cout << "      |   v   |" << endl;
    cout << "     .-'-----'-." << endl;
    cout << "    /  | [+] |  \\" << RESET << endl << endl;

    cout << "В углу зала, прижав к себе посох, сидит молодая волшебница в разорванной мантии:" << endl;
    cout << CYAN << "«Слава свету, живая душа! Стражи отрезали мне путь назад, а свиток портала" << endl;
    cout << "рассыпался в пыль... У тебя случайно нет лишнего свитка телепортации?»" << RESET << endl << endl;

    if (player.tpScrolls <= 0) {
        cout << RED << "У вас нет с собой Свитка телепортации! Купите его у торговца (1 gold) и вернитесь." << RESET << endl << endl;
        cout << "Нажмите " << GREEN << "1" << RESET << ", чтобы продолжить: ";
        getSafeInput();
        return;
    }

    cout << "Отдать 1 Свиток телепортации (" << GREEN << "1" << RESET << ") | Позже (" << RED << "2" << RESET << "): ";
    int act = getSafeInput();
    if (act != 1) return;

    player.tpScrolls--;
    player.healerSaved = true;

    cout << endl << GREEN << BOLD << "Вы протягиваете волшебнице свиток! Она с благодарностью принимает его:" << RESET << endl;
    cout << CYAN << "«Спасибо тебе, герой! Я перенесусь в лагерь к торговцу и буду бесплатно" << endl;
    cout << "исцелять твои раны в любое время!»" << RESET << endl << endl;

    if (player.hClass == HeroClass::Mage) {
        cout << YELLOW << "Перед тем как исчезнуть в портале, она указывает на темный алтарь в центре зала:" << endl;
        cout << "«Будь осторожен! Древний страж поглотил мой свиток исцеления. Одолей его — и магия твоя!»" << RESET << endl << endl;
        cout << "Вступить в бой с мини-боссом (" << RED << BOLD << "1" << RESET << "): ";
        getSafeInput();

        Enemy miniBoss("Искаженный Хранитель", 145, 24, 65, 15);
        bool won = startBattle(rooms, currentRoom, player, miniBoss);
        if (won) {
            player.hasHealSpell = true;
            clearScreen();
            cout << GREEN << BOLD << "======================================================" << endl;
            cout << "    ★ ПОЛУЧЕНО ЗАКЛИНАНИЕ: МОЛИТВА ЖИЗНИ (2 ОД) ★    " << endl;
            cout << "======================================================" << RESET << endl << endl;
            cout << CYAN << "Теперь в бою вы можете восстанавливать 60% макс. HP за 2 ОД!" << RESET << endl << endl;
        }
    } else {
        cout << GREEN << "Целительница перенеслась в стартовый лагерь [T]!" << RESET << endl << endl;
    }

    cout << "Нажмите " << GREEN << "1" << RESET << ", чтобы продолжить: ";
    getSafeInput();
}

void checkRelicRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player, string& roomMessage) {
    if (rooms[currentRoom].cleared && rooms[currentRoom].title == "Запечатанное святилище" && !player.hasUltimate) {
        player.hasUltimate = true;
        string relicName = "Клинок Берсерка (Навык: Вихрь стали)";
        if (player.hClass == HeroClass::Rogue) relicName = "Теневой кинжал (Навык: Танец теней)";
        if (player.hClass == HeroClass::Mage)  relicName = "Древний гримуар (Навык: Метеоритный дождь)";

        clearScreen();
        cout << MAGENTA << BOLD << "======================================================" << endl;
        cout << "  ★ ПРОБУЖДЕНИЕ СИЛЫ! ВЫ НАШЛИ КЛАССОВУЮ РЕЛИКВИЮ! ★  " << endl;
        cout << "======================================================" << RESET << endl << endl;
        cout << YELLOW << "Получен артефакт: " << BOLD << relicName << RESET << endl;
        cout << CYAN << "В бою открыта новая ультимативная способность за 3 ОД!" << RESET << endl << endl;
        cout << "Нажмите " << GREEN << "1" << RESET << ", чтобы продолжить: ";
        getSafeInput();
        roomMessage = MAGENTA + BOLD + "Сила реликвии (" + relicName + ") пробудилась внутри вас!" + RESET;
    }
}
