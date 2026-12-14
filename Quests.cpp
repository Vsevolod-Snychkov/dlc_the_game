#include "Quests.h"
#include "GameLogic.h"
#include "UI.h"
#include <iostream>
#include <algorithm>
#include "classes/ClassManager.h"

using namespace std;

static const vector<string> PORTRAIT_TRADER = {
    ".-------.",
    "/  _   _  \\",
    "|  (o) (o)  |",
    "\\    ^    /",
    ".-'-------'-.",
    "/  |  [T]  |  \\"
};

static const vector<string> PORTRAIT_HEALER = {
    ".---.",
    "/ o o \\",
    "|   v   |",
    ".-'-----'-.",
    "/  | [+] |  \\"
};

static const vector<string> PORTRAIT_FENCE = {
    ".-----.",
    "/ /   \\ \\",
    "| | o o | |",
    "\\ \\_-_/ /",
    ".-'-----'-.",
    "/ |  [V]  | \\"
};

static const vector<string> PORTRAIT_RELIC = {
    "/\\",
    "__/  \\__",
    "\\  ()  /",
    "/__  __\\",
    "\\/"
};
void openTraderMonstersMenu(const Hero& player) {
    vector<string> speech = {
        "«В основном всё, что населяет замок, враждебно к тебе — поэтому я и",
        " основался у входа. Вглубь идти смысла нет: там никто не хочет",
        " торговать! О ком из обитателей тебе рассказать?»"
    };

    while (true) {
        vector<string> options = { "Гоблины", "Орки", "Скелеты", "Призраки" };
        if (player.metDeepEnemies) options.push_back("О других врагах*");
        options.push_back("Назад");

        int total = static_cast<int>(options.size());
        int sel = showDialog("ТОРГОВЕЦ — О ВРАГАХ ЗАМКА", YELLOW, PORTRAIT_TRADER, speech, options);
        if (sel == -1 || sel == total - 1) return;

        if (sel == 0) {
            speech = {
                "«Гоблинов я видел издалека, когда только тащил сюда свой ларь.",
                " Мелкие, трусливые, но в карманах вечно звенит золото. Бьют несильно,",
                " зато вертлявые — так и норовят увернуться в последний миг.»"
            };
        } else if (sel == 1) {
            speech = {
                "«Орков-воинов я тоже приметил издалека — и, слава небу, ближе не",
                " подходил. Грубая гора мышц и ржавого железа. Неповоротливы, но если",
                " уж замахнутся своей дубиной — мало не покажется.»"
            };
        } else if (sel == 2) {
            speech = {
                "«Скелетов я разглядел из-за угла, когда сунулся чуть дальше первого",
                " зала. Голые кости да старый клинок. Обычной сталью их рубить тяжко,",
                " тут бы пригодился огонь или дробящий удар.»"
            };
        } else if (sel == 3) {
            speech = {
                "«А вот призрака я видел вблизи! Выплыл из стены — я бросил тюк и",
                " драпал до входа без оглядки! Обычный меч сквозь него проходит,",
                " его только магией брать.»"
            };
        } else if (sel == 4 && player.metDeepEnemies) {
            speech = {
                "«Ох, нет, путник, тут я знаю не больше твоего! Я торговец, а не",
                " безумец, и не настолько храбр, чтобы соваться так глубоко в этот",
                " проклятый замок.»"
            };
        }
    }
}
void openTraderTalkMenu(Hero& player, vector<Room>& rooms) {
    while (true) {
        bool q1 = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate);
        bool q2 = (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);

        vector<string> topics = { "Знаешь что-нибудь о замке и обитателях?" };
        vector<int> codes = { 1 };
        if (q1) { topics.push_back(YELLOW + BOLD + "[!] Странный сквозняк во второй комнате" + RESET); codes.push_back(2); }
        if (q2) { topics.push_back(YELLOW + BOLD + "[!] Пропавшая девушка в верхних галереях" + RESET); codes.push_back(3); }
        topics.push_back("Назад");
        codes.push_back(0);

        int sel = showDialog(
            "ТОРГОВЕЦ — РАЗГОВОР", YELLOW, PORTRAIT_TRADER,
            { "«Спрашивай, путник. Пока костёр горит, можем поболтать.»" },
            topics
        );
        if (sel == -1 || codes[sel] == 0) return;
        if (codes[sel] == 1) openTraderMonstersMenu(player);
        else if (codes[sel] == 2) talkToTraderQuest(player, rooms);
        else if (codes[sel] == 3) talkToTraderHealerQuest(player, rooms);
    }
}

void openTraderStash(Hero& player) {
    int sel = 0, mode = 0;
    string msg = CYAN + "Выбирайте предмет [↑/↓], направление [←/→] и жмите [Enter]." + RESET;
    clearScreen();

    while (true) {
        struct StashRow { string name, color; int* bag; int* box; };
        vector<StashRow> items = {
            { "Лечебное зелье", GREEN, &player.potions, &player.stashPotions },
            { "Зелье маны", BLUE, &player.manaPotions, &player.stashManaPotions },
            { "Свиток телепортации", MAGENTA, &player.tpScrolls, &player.stashTpScrolls },
            { "Бомба", RED, &player.bombs, &player.stashBombs },
            { "Отмычка", YELLOW, &player.lockpicks, &player.stashLockpicks },
            { "Трофеи с останков [V]", MAGENTA, &player.stolenGoods, &player.stashStolenGoods }
        };

        cout << "\033[H\033[?25l";
        printCentered(YELLOW + "//===============================================================================\\\\" + RESET);
        printCentered(YELLOW + "||" + RESET + BOLD + "                        [ ЯЩИК ДЛЯ ХРАНЕНИЯ В ЛАГЕРЕ ]                           " + RESET + YELLOW + "||" + RESET);
        printCentered(YELLOW + "\\\\===============================================================================//" + RESET);
        cout << endl;
        printCentered((mode == 0) ? (GREEN + BOLD + "► [ ПОЛОЖИТЬ В ЯЩИК ]  " + RESET + "  |    [ ЗАБРАТЬ В СУМКУ ]")
                                  : ("  [ ПОЛОЖИТЬ В ЯЩИК ]    |  " + CYAN + BOLD + "► [ ЗАБРАТЬ В СУМКУ ]" + RESET));
        cout << endl;
        printCentered("┌────────────────────────────────────────────────────────────────────────┐");
        for (int i = 0; i < 6; i++) {
            string label = to_string(i + 1) + ". " + items[i].name;
            string counts = "Сумка: " + to_string(*items[i].bag) + " | Ящик: " + to_string(*items[i].box);
            string leftPart = (sel == i) ? ("│ " + CYAN + BOLD + "► [ " + items[i].color + label + RESET + CYAN + BOLD + " ]" + RESET)
                                         : ("│     " + items[i].color + label + RESET);
            int pad = std::max(1, 72 - getVisibleLength(leftPart) - getVisibleLength(counts) - 2);
            printCentered(leftPart + string(pad, ' ') + counts + "  │");
        }
        string backRow = (sel == 6) ? ("│ " + RED + BOLD + "► [ 7. Закрыть ящик ]" + RESET) : ("│     7. Закрыть ящик");
        printCentered(backRow + string(std::max(0, 72 - getVisibleLength(backRow)), ' ') + "│");
        printCentered("└────────────────────────────────────────────────────────────────────────┘");
        cout << endl << "\033[J";
        printCentered(msg);
        printCentered(YELLOW + "[↑/↓] предмет | [←/→] положить/забрать | [Enter] 1 шт. | [Esc] закрыть" + RESET);

        MenuKey k = readMenuKey();
        if (k == MenuKey::Up)   { sel = (sel + 6) % 7; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % 7; continue; }
        if (k == MenuKey::Left || k == MenuKey::Right) { mode ^= 1; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return; }
        if (k >= MenuKey::Key1 && k <= MenuKey::Key6) sel = static_cast<int>(k) - static_cast<int>(MenuKey::Key1);
        else if (k != MenuKey::Enter) continue;
        if (sel == 6) { cout << "\033[?25h"; return; }

        if (mode == 0) {
            if (*items[sel].bag <= 0) msg = RED + "В вашей сумке нет этого предмета!" + RESET;
            else { (*items[sel].bag)--; (*items[sel].box)++; msg = GREEN + "Убрано в ящик: " + items[sel].name + " (1 шт.)." + RESET; }
        } else {
            if (*items[sel].box <= 0) msg = RED + "В ящике пусто!" + RESET;
            else { (*items[sel].box)--; (*items[sel].bag)++; msg = CYAN + "Взято в сумку: " + items[sel].name + " (1 шт.)." + RESET; }
        }
    }
}
void interactWithTrader(Hero& player, vector<Room>& rooms) {
    while (true) {
        bool hasQuest = (player.goldSpent >= 45 && !player.relicQuestAccepted && !player.hasUltimate)
                     || (player.tpBuys >= 2 && !player.healerQuestAccepted && !player.healerSaved);

        string talkLabel = hasQuest ? (YELLOW + BOLD + "Говорить [!]" + RESET) : "Говорить";
        int sel = showDialog(
            "ЛАВКА ТОРГОВЦА [T]", YELLOW, PORTRAIT_TRADER,
            {
                "«Добро пожаловать в мою лавку, путник! Присаживайся у огня.",
                " Можем поторговать, поболтать или убрать лишнее в мой сундук.»"
            },
            {
                GREEN + "Торговать" + RESET,
                talkLabel,
                CYAN + "Оставить вещи на хранение" + RESET,
                RED + "Уйти" + RESET
            }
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
    if (rIdx < 0 || rIdx >= static_cast<int>(rooms.size())) {
        rIdx = static_cast<int>(rooms.size()) - 1;
    }

    int act = showDialog(
        "ТОРГОВЕЦ — ТАЙНА ЗАМКА", YELLOW, PORTRAIT_TRADER,
        {
            "«Слушай, путник... Ты помог мне обустроить лагерь, и я тебе доверяю.",
            " Во второй комнате ([2] " + rooms[1].title + ") есть замаскированный",
            " ход вверх в Запечатанное святилище. Страж охраняет там реликвию —",
            " " + MAGENTA + BOLD + relicName + RESET + ". Она раскроет силу твоего класса!»"
        },
        {
            GREEN + "Принять наводку и открыть тайник" + RESET,
            "Вернуться позже"
        }
    );

    if (act == 0) {
        player.relicQuestAccepted = true;
        rooms[1].exits.push_back(rIdx);
        rooms[1].features[2] = {FeatureType::Door, rIdx, "/\\", false, false, 0, 0};
        rooms[rIdx].discovered = true;

        showDialog(
            "ТОРГОВЕЦ", GREEN, PORTRAIT_TRADER,
            {
                "«Тайный ход открыт! Смотри на карту: ответвление ВВЕРХ",
                " от второй комнаты [R] теперь доступно для перехода.»"
            },
            { "Понятно, отправляюсь!" }
        );
    }
}

void talkToTraderHealerQuest(Hero& player, vector<Room>& rooms) {
    vector<string> lines = player.galleryDoorBlasted
        ? vector<string>{
            "«Погоди-ка... Так это ТЫ устроил тот грохот в третьей комнате?!",
            " Я думал, ползамка обрушилось! Ну и метод... Ладно, раз уж ты",
            " сам выбил засов в верхнюю галерею — поищи там молодую целительницу.",
            " У неё не было свитка портала. Отдай ей один — она отблагодарит!»"
          }
        : vector<string>{
            "«Вижу, ты знаешь толк в свитках телепортации... До тебя в замок",
            " заходила молодая целительница. Она ушла в верхние галереи над",
            " третьей комнатой ([3] " + rooms[2].title + ") без свитка портала.",
            " Если спасёшь её и отдашь один свиток — она отблагодарит тебя!»"
          };

    vector<string> opts = player.galleryDoorBlasted
        ? vector<string>{ GREEN + "Пообещать помочь целительнице" + RESET, "Поговорим об этом позже" }
        : vector<string>{ GREEN + "Открыть проход в верхнюю галерею" + RESET, "Поговорим об этом позже" };

    int act = showDialog("ТОРГОВЕЦ — ПРОПАВШАЯ ДЕВУШКА", YELLOW, PORTRAIT_TRADER, lines, opts);

    if (act == 0 && player.galleryStartIndex >= 0) {
        player.healerQuestAccepted = true;
        int qStart = player.galleryStartIndex;
        if (!player.galleryDoorBlasted) {
            rooms[2].exits.push_back(qStart);
            rooms[2].features[1] = {FeatureType::Door, qStart, "/\\", false, false, 0, 0};
            for (int k = 0; k < 4; k++) rooms[qStart + k].discovered = true;
            showDialog("ТОРГОВЕЦ", GREEN, PORTRAIT_TRADER,
                { "«Проход в верхнюю галерею [+]---[+]---[+] открыт над 3-й комнатой!", " Ищи её в самом конце галереи — в Обители снов.»" },
                { "Отправиться в путь" });
        } else {
            showDialog("ТОРГОВЕЦ", GREEN, PORTRAIT_TRADER,
                { "«Отлично! Поднимайся через свой новый пролом в Обитель снов.»" },
                { "Отправиться в путь" });
        }
    }
}



void handleHealerRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player) {
    if (player.tpScrolls <= 0) {
        showDialog(
            "РАНЕНАЯ ЦЕЛИТЕЛЬНИЦА", CYAN, PORTRAIT_HEALER,
            {
                "«Слава свету, живая душа! Стражи отрезали мне путь назад, а свиток",
                " портала рассыпался в пыль... У тебя нет лишнего свитка?»",
                RED + "(У вас нет Свитка телепортации! Купите его у торговца за 1g.)" + RESET
            },
            { "Вернуться за свитком" }
        );
        return;
    }

    int act = showDialog(
        "РАНЕНАЯ ЦЕЛИТЕЛЬНИЦА", CYAN, PORTRAIT_HEALER,
        {
            "«Слава свету, живая душа! Стражи отрезали мне путь назад, а свиток",
            " портала рассыпался в пыль... У тебя случайно нет лишнего свитка",
            " телепортации, чтобы я смогла выбраться в безопасное место?»"
        },
        {
            GREEN + "Отдать 1 Свиток телепортации" + RESET,
            "Поговорим позже"
        }
    );

    if (act != 0) return;

    player.tpScrolls--;
    player.healerSaved = true;

    if (player.hClass == HeroClass::Mage) {
        showDialog(
            "ЦЕЛИТЕЛЬНИЦА", GREEN, PORTRAIT_HEALER,
            {
                "«Спасибо тебе, герой! Я перенесусь в лагерь к торговцу и буду",
                " исцелять твои раны бесплатно! Но берегись: древний страж здесь",
                " поглотил мой свиток исцеления. Одолей его — и магия твоя!»"
            },
            { RED + BOLD + "Вступить в бой с Искажённым Хранителем!" + RESET }
        );

        Enemy miniBoss("Искаженный Хранитель", 145, 24, 65, 15);
        if (startBattle(rooms, currentRoom, player, miniBoss)) {
            player.hasHealSpell = true;
            showDialog(
                "ПОЛУЧЕНО ЗАКЛИНАНИЕ", GREEN, PORTRAIT_HEALER,
                {
                    YELLOW + BOLD + "★ МОЛИТВА ЖИЗНИ (2 ОД, 2 MP) ★" + RESET,
                    "Теперь в бою вы можете восстанавливать 60% от максимума HP!"
                },
                { "Продолжить" }
            );
        }
    } else {
        showDialog(
            "ЦЕЛИТЕЛЬНИЦА", GREEN, PORTRAIT_HEALER,
            {
                "«Спасибо тебе, герой! Я перенесусь в стартовый лагерь [T]",
                " и буду бесплатно исцелять твои раны у алтаря в любое время!»"
            },
            { "Продолжить" }
        );
    }
}
void checkRelicRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player, string& roomMessage) {
    if (rooms[currentRoom].cleared && rooms[currentRoom].title == "Запечатанное святилище" && !player.hasUltimate) {
        player.hasUltimate = true;
        string relicName = getClassRelicName(player.hClass);

        showDialog(
            "ПРОБУЖДЕНИЕ СИЛЫ", MAGENTA, PORTRAIT_RELIC,
            {
                YELLOW + BOLD + "★ ВЫ НАШЛИ КЛАССОВУЮ РЕЛИКВИЮ! ★" + RESET,
                "Получен артефакт: " + MAGENTA + BOLD + relicName + RESET,
                "В бою открыта новая ультимативная способность за 3 ОД!"
            },
            { "Забрать реликвию" }
        );

        roomMessage = MAGENTA + BOLD + "Сила реликвии (" + relicName + ") пробудилась внутри вас!" + RESET;
    }
}

void interactWithFence(Hero& player) {
    string statusMsg = CYAN + "«Тсс... Не свети факелом. Принёс что-нибудь с тел стражи?»" + RESET;

    while (true) {
        int unitPrice = 18;
        int bulkBonus = (player.stolenGoods >= 3) ? (player.stolenGoods * 2) : 0;
        int totalBulk = player.stolenGoods * unitPrice + bulkBonus;

        string infoLine = "Трофеи: " + MAGENTA + BOLD + to_string(player.stolenGoods) + " шт." + RESET
                        + " | Кошелёк: " + YELLOW + BOLD + to_string(player.gold) + "g" + RESET
                        + " | " + statusMsg;

        int sel = showDialog(
            "СКУПЩИК СКРАДЕННОГО [V]", GREEN, PORTRAIT_FENCE,
            {
                "«Здесь не задают лишних вопросов. Тащи всё ценное, что снимешь",
                " с останков стражей замка — заплачу звонкой монетой без торгов.»"
            },
            {
                "Продать 1 трофей (+" + to_string(unitPrice) + " gold)",
                "Продать все трофеи (+" + to_string(totalBulk) + " gold" + (bulkBonus > 0 ? ", бонус +" + to_string(bulkBonus) + "g" : "") + ")",
                "Купить Отмычку со скидкой (5 gold | в сумке: " + to_string(player.lockpicks) + ")",
                "Купить Бомбу со скидкой (5 gold | в сумке: " + to_string(player.bombs) + ")",
                RED + "Отойти от решётки" + RESET
            },
            infoLine
        );

        if (sel == -1 || sel == 4) return;
        if (sel == 0) {
            if (player.stolenGoods <= 0) statusMsg = RED + "У тебя нет ни одного трофея с останков!" + RESET;
            else { player.stolenGoods--; player.gold += unitPrice; statusMsg = YELLOW + BOLD + "Сделка закрыта! +" + to_string(unitPrice) + " gold." + RESET; }
        } else if (sel == 1) {
            if (player.stolenGoods <= 0) statusMsg = RED + "Сумка с трофеями пуста!" + RESET;
            else { int sold = player.stolenGoods; player.stolenGoods = 0; player.gold += totalBulk; statusMsg = YELLOW + BOLD + "Продано " + to_string(sold) + " шт. (+" + to_string(totalBulk) + " gold)!" + RESET; }
        } else if (sel == 2) {
            if (player.gold < 5) statusMsg = RED + "Не хватает золота (нужно 5 gold)." + RESET;
            else { player.gold -= 5; player.lockpicks++; statusMsg = GREEN + "Куплена отмычка (-5g)!" + RESET; }
        } else if (sel == 3) {
            if (player.gold < 5) statusMsg = RED + "Не хватает золота (нужно 5 gold)." + RESET;
            else { player.gold -= 5; player.bombs++; statusMsg = RED + "Куплена бомба (-5g)!" + RESET; }
        }
    }
}
    
