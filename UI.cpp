#include "UI.h"
#include "SaveSystem.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <limits>
#include <sys/ioctl.h>
#include <unistd.h>
#include <termios.h>
#include "classes/ClassManager.h"






using namespace std;

// Очистка экрана в Linux
void clearScreen() {
    system("clear");
}
int getSafeInput() {
    string line;
    while (true) {
        if (!getline(cin, line)) {
            cin.clear();
            continue;
        }
        size_t first = line.find_first_not_of(" \t\r\n");
        if (first == string::npos) continue;
        try {
            return stoi(line.substr(first));
        } catch (...) {
            cout << RED << "Ошибка ввода! Введите число: " << RESET;
        }
    }
}

   


/// Вспомогательная функция для отрисовки одной ячейки комнаты на схеме
string getRoomIcon(const vector<Room>& rooms, int idx, int currentRoomIndex) {
    if (idx == currentRoomIndex) {
        return CYAN + BOLD + "[#]" + RESET;
    }
    if (!rooms[idx].discovered) {
        return "[?]";
    }
    if (rooms[idx].hasTrader) {
        return YELLOW + BOLD + "[T]" + RESET;
    }
    if (rooms[idx].cleared) {
        return GREEN + "[x]" + RESET;
    }
    if (rooms[idx].isBossRoom) {
        return MAGENTA + BOLD + "[B]" + RESET;
    }
        if (rooms[idx].title == "Запечатанное святилище") {
        return YELLOW + BOLD + "[R]" + RESET;
    }

    if (rooms[idx].title == "Подъём в галерею" || rooms[idx].title == "Западная галерея" ||
    rooms[idx].title == "Зал забытых статуй" || rooms[idx].title == "Обитель снов") {
    return CYAN + BOLD + "[+]" + RESET;
}



    return "[ ]";
}

vector<string> renderFloorGrid(const vector<Room>& rooms, int currentRoomIndex) {
    int curFloor = rooms[currentRoomIndex].floor;
    const int W = 11, H = 5;
    int cellRoom[H][W];
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) cellRoom[y][x] = -1;

    auto isConnected = [&](int rA, int rB) {
        if (rA < 0 || rB < 0) return false;
        if (!rooms[rA].discovered && !rooms[rB].discovered) return false;
        bool aToB = false, bToA = false;
        for (int ex : rooms[rA].exits) if (ex == rB) aToB = true;
        for (int ex : rooms[rB].exits) if (ex == rA) bToA = true;
        return aToB && bToA;
    };

    auto isRevealed = [&](int targetIdx) {
        if (targetIdx < 0) return false;
        if (rooms[targetIdx].discovered) return true;
        for (size_t k = 0; k < rooms.size(); k++) {
            if (rooms[k].discovered && isConnected(static_cast<int>(k), targetIdx)) {
                return true;
            }
        }
        return false;
    };


    int minY = H, maxY = 0;
    for (size_t i = 0; i < rooms.size(); i++) {
        if (rooms[i].floor != curFloor) continue;
        int gx = rooms[i].gridX, gy = rooms[i].gridY;
        if (gx >= 0 && gx < W && gy >= 0 && gy < H) {
            cellRoom[gy][gx] = static_cast<int>(i);
            if (isRevealed(static_cast<int>(i))) {
                minY = std::min(minY, gy);
                maxY = std::max(maxY, gy);
            }
        }
    }
    if (minY > maxY) { minY = 0; maxY = H - 1; }

       


    vector<string> lines;
    for (int y = minY; y <= maxY; y++) {
        string rowStr = "";
        for (int x = 0; x < W; x++) {
            int rIdx = cellRoom[y][x];
            rowStr += isRevealed(rIdx) ? getRoomIcon(rooms, rIdx, currentRoomIndex) : "   ";
            if (x + 1 < W) {
                rowStr += isConnected(rIdx, cellRoom[y][x + 1]) ? "---" : "   ";
            }
        }
        lines.push_back(rowStr);

        if (y < maxY) {
            string connStr = "";
            for (int x = 0; x < W; x++) {
                connStr += isConnected(cellRoom[y][x], cellRoom[y + 1][x]) ? " | " : "   ";
                if (x + 1 < W) {
                    bool diagUp   = isConnected(cellRoom[y + 1][x], cellRoom[y][x + 1]);
                    bool diagDown = isConnected(cellRoom[y][x], cellRoom[y + 1][x + 1]);
                    if (diagUp && diagDown) connStr += " X ";
                    else if (diagUp)        connStr += " / ";
                    else if (diagDown)      connStr += " \\ ";
                    else                    connStr += "   ";
                }
            }
            lines.push_back(connStr);
        }

    }
    return lines;
}


void drawMap(const vector<Room>& rooms, int currentRoomIndex) {
    cout << YELLOW << "СХЕМА ЭТАЖА " << rooms[currentRoomIndex].floor << ":" << RESET << endl << endl;
    for (const string& line : renderFloorGrid(rooms, currentRoomIndex)) {
        cout << "  " << line << endl;
    }
    cout << endl << "  (" << CYAN << "#" << RESET << " вы, "
         << YELLOW << "T" << RESET << " торговец, "
         << GREEN << "x" << RESET << " зачищено, "
         << MAGENTA << "B" << RESET << " босс, ? туман)" << endl;
    cout << "==========================================================================" << endl;
}


 // Отдельное окно подробной карты подземелья
void openMapWindow(const vector<Room>& rooms, int currentRoomIndex) {
    int act = 0;
    int clearedCount = 0;
    for (size_t i = 0; i < rooms.size(); i++) {
        if (rooms[i].cleared) clearedCount++;
    }

    while (act != 1) {
        clearScreen();
        cout << CYAN << BOLD << "==========================================================================" << endl;
        cout << "                         КАРТА ПОДЗЕМЕЛЬЯ                                 " << endl;
        cout << "==========================================================================" << RESET << endl << endl;

        drawMap(rooms, currentRoomIndex);

        cout << endl << YELLOW << "СТАТИСТИКА ЭКСПЕДИЦИИ:" << RESET << endl;
        cout << "  Текущая локация : " << CYAN << BOLD << rooms[currentRoomIndex].title << RESET << endl;
        cout << "  Зачищено комнат : " << GREEN << clearedCount << " из " << rooms.size() << RESET << endl << endl;

        cout << YELLOW << "ОТКРЫТЫЕ КОМНАТЫ И ПЕРЕХОДЫ:" << RESET << endl;
        for (size_t i = 0; i < rooms.size(); i++) {
            if (!rooms[i].discovered) continue;

            if (static_cast<int>(i) == currentRoomIndex) {
                cout << CYAN << BOLD << "  -> [" << i + 1 << "] " << rooms[i].title << " (Вы здесь)" << RESET << endl;
            } else if (rooms[i].cleared) {
                cout << GREEN << "     [" << i + 1 << "] " << rooms[i].title << " [Зачищено]" << RESET << endl;
            } else if (rooms[i].isBossRoom) {
                cout << MAGENTA << "     [" << i + 1 << "] " << rooms[i].title << " [БОСС]" << RESET << endl;
            } else {
                cout << "     [" << i + 1 << "] " << rooms[i].title << " [Не зачищено]" << endl;
            }
        }

            cout << endl << "Закрыть карту (" << RED << "1" << RESET << "): ";
        act = getSafeInput();
    }
}

int selectTeleportDestination(const vector<Room>& rooms, int currentRoomIndex) {
    vector<int> targets;
    for (size_t i = 0; i < rooms.size(); i++) {
        bool hasBeacon = false;
        for (int f = 0; f < 5; f++) {
            if (rooms[i].features[f].type == FeatureType::Altar && rooms[i].features[f].altarMode == 1) {
                hasBeacon = true;
                break;
            }
        }
        if (rooms[i].hasTrader || hasBeacon) {
            targets.push_back(static_cast<int>(i));
        }
    }
    if (targets.empty()) return -1;

    int sel = 0;
    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l";
        cout << MAGENTA << BOLD << "==========================================================================" << endl;
        cout << "                    ВЫБОР ТОЧКИ ТЕЛЕПОРТАЦИИ ПО КАРТЕ                     " << endl;
        cout << "==========================================================================" << RESET << endl << endl;

        drawMap(rooms, currentRoomIndex);

        cout << endl << CYAN << BOLD << "ДОСТУПНЫЕ МАЯКИ ДЛЯ ПЕРЕНОСА:" << RESET << endl;
        for (size_t i = 0; i < targets.size(); i++) {
            int rIdx = targets[i];
            string tag = rooms[rIdx].hasTrader ? (YELLOW + " [Лагерь торговца]" + RESET) : (MAGENTA + " [Алтарь-маяк]" + RESET);
            string cur = (rIdx == currentRoomIndex) ? (CYAN + " (Вы уже здесь)" + RESET) : "";
            string ptr = (static_cast<int>(i) == sel) ? (CYAN + BOLD + "  ► [" + to_string(rIdx + 1) + "] " + rooms[rIdx].title + RESET)
                                                      : ("    [" + to_string(rIdx + 1) + "] " + rooms[rIdx].title);
            cout << ptr << tag << cur << "\033[K" << endl;
        }
        cout << endl << YELLOW << "Управление: [↑/↓] — выбор комнаты, [Enter] — телепортироваться, [Esc] — отмена" << RESET << "\033[K" << endl;
        cout << "\033[J" << flush;

        MenuKey k = readMenuKey();
        int n = static_cast<int>(targets.size());
        if (k == MenuKey::Up)   { sel = (sel + n - 1) % n; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % n; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return -1; }
        if (k == MenuKey::Enter)  { cout << "\033[?25h"; return targets[sel]; }
    }
}






// Отрисовка цветной полоски здоровья
void drawHealthBar(string label, float currentHp, float maxHp, string barColor) {
    if (currentHp < 0) currentHp = 0;
    int totalBars = 10;
    int filledBars = static_cast<int>((currentHp / maxHp) * totalBars);

    cout << label << ": [" << barColor;
    for (int i = 0; i < totalBars; i++) {
        if (i < filledBars) {
            cout << "#";
        } else {
            cout << RESET << "-";
        }
    }
        cout << RESET << "] " << BOLD << currentHp << "/" << maxHp << " HP" << RESET << "\033[K" << endl;

}

// Отрисовка врага по имени
void drawEnemy(string enemyName) {
    if (enemyName == "Гоблин") {
        cout << GREEN << R"(
       ,      ,
      /(.-""-.)\
  |\  \/      \/  /|
  | \ / =.  .= \ / |
  \( \   o\/o   / )/
   \_, '-/  \-' ,_/
     /   \__/   \
     \ \__/\__/ /
   ___\ \|--|/ /___
 /`    \      /    `\
)" << RESET << endl;
    } else if (enemyName == "Орк-воин") {
        cout << YELLOW << R"(
       .---.
      /     \
     | () () |
      \  ^  /
     .-|||||-.
    /  |===|  \

   |   |   |   |  /|
   |   |___|   | / |
    \  /   \  /  | |
     ||     ||   |_|
    _||_   _||_  ( )
)" << RESET << endl;
    } else if (enemyName == "Темный Властелин (БОСС)") {
        cout << MAGENTA << BOLD << R"(
         /\                 /\
        /  \   .-------.   /  \
       /    \ /  \   /  \ /    \
      |        \   0   /        |
      |      |  0     0  |      |
       \    / \ (|||||) / \    /
     ___\  /___'//|_|\\'___\  /___
    /    \/    //|| ||\\    \/    \
   /  /\  \                 /  /\  \
                     
  |  |  |  |               |  |  |  |
  |__|  |__|_______________|__|  |__|
)" << RESET << endl;
    }
     else if (enemyName == "Скелет-воин") {
        cout << CYAN << "       .-----." << endl;
        cout << "      / _   _ \\" << endl;
        cout << "     | (x) (x) |" << endl;
        cout << "      \\   ^   /" << endl;
        cout << "       |HHHHH|" << endl;
        cout << "     .-'-----'-." << endl;
        cout << "    /  | === |  \\   /|" << endl;
        cout << "   |   |  |  |   | / |" << endl;
        cout << "    \\  /  |  \\  /  | |" << endl;
        cout << "     ||   |   ||   |_|" << endl;
        cout << "    _||_     _||_  ( )" << RESET << endl;

    } else if (enemyName == "Темный рыцарь") {
        cout << RED << BOLD << "        .---." << endl;
        cout << "       /_____\\" << endl;
        cout << "      | [===] |    /\\" << endl;
        cout << "       \\  V  /    /  \\" << endl;
        cout << "     .-[=====]-.  |  |" << endl;
        cout << "    /  |  X  |  \\ |  |" << endl;
        cout << "   |   |  |  |   |_|__|" << endl;
        cout << "    \\  /  |  \\  / \\    /" << endl;
        cout << "     ||   |   ||   \\__/" << endl;
        cout << "    [==]     [==]" << RESET << endl;
    }else if (enemyName == "Призрак") {
        cout << CYAN << BOLD << "        .---." << endl;
        cout << "       / o o \\" << endl;
        cout << "      |   O   |" << endl;
        cout << "      |  ~~~  |" << endl;
        cout << "       \\     /" << endl;
        cout << "        )   (" << endl;
        cout << "       /  ~  \\" << endl;
        cout << "      '~'   '~'" << RESET << endl;
    } else if (enemyName == "Темный алхимик") {
        cout << GREEN << BOLD << "        _/\\_" << endl;
        cout << "       /____\\" << endl;
        cout << "      | (o o) |   _" << endl;
        cout << "       \\  -  /   ( )" << endl;
        cout << "     .-'-----'-. |*|" << endl;
        cout << "    /  | [X] |  \\|_|" << endl;
        cout << "   |   |     |   |" << endl;
        cout << "    \\__|_____|__/" << RESET << endl;
    } else if (enemyName == "Кровавый рыцарь") {
        cout << RED << BOLD << "       |\\   /|" << endl;
        cout << "       |=====|" << endl;
        cout << "      |[=X=X=]|   /\\" << endl;
        cout << "       \\  V  /   /  \\" << endl;
        cout << "     .-[#####]-. |++|" << endl;
        cout << "    /  | ### |  \\|__|" << endl;
        cout << "   |   |  |  |   | ||" << endl;
        cout << "    \\__|__|__|__/  ||" << RESET << endl;
        }

    
};


// Отрисовка атмосферной сцены комнаты (стартовый хаб с 3 стадиями прокачки торговца)
void drawRoomScene(const Room& room, int goldSpent) {
        if (room.hasTrader) {
        string t0, t1, t2, t3, stageLabel;
        if (goldSpent < 45) {
            t0 = "        ( )      ";
            t1 = "  (o)  (   )     ";
            t2 = " /|T|\\  ***  [ ] ";
            t3 = "_/___\\_______[_]_";
            stageLabel = CYAN + "[ Лагерь: скромный костёр торговца ]" + RESET;
        } else if (goldSpent < 90) {
            t0 = "  .-----------.  ";
            t1 = " /  ЛАВКА [T]  \\ ";
            t2 = " | (o)    [ ]  | ";
            t3 = "_|_/|\\____[_]__|_";
            stageLabel = GREEN + "[ Лагерь: деревянный навес и припасы ]" + RESET;
        } else {
            t0 = "  .==[ $$$ ]==.  ";
            t1 = " / БОГАТАЯ ЛАВКА\\";
            t2 = " |[$$] (o) [$$$]|";
            t3 = "_|___/T|\\_______|";
            stageLabel = MAGENTA + BOLD + "[ Лагерь: процветающий торговый пост! ]" + RESET;
        }

        string emptyWall(85, ' ');
        string emptyFloor(85, '_');

        printCentered(CYAN + "//==================================================================================================================\\\\" + RESET);
        printCentered(CYAN + "||     |" + RESET + YELLOW + t0 + RESET + emptyWall + CYAN + "|     ||" + RESET);
        printCentered(CYAN + "||  /  |" + RESET + YELLOW + BOLD + t1 + RESET + emptyWall + CYAN + "|  \\  ||" + RESET);
        printCentered(CYAN + "|| / | |" + RESET + YELLOW + t2 + RESET + emptyWall + CYAN + "| | \\ ||" + RESET);
        printCentered(CYAN + "|| | | |" + RESET + YELLOW + t3 + RESET + CYAN + emptyFloor + "| | | ||" + RESET);
        printCentered(CYAN + "|| | |*| /                                                                                                  \\ |*| | ||" + RESET);
        printCentered(CYAN + "|| |*| |/                                                                                                    \\| |*| ||" + RESET);
        printCentered(CYAN + "|| | | /                                                                                                      \\ | | ||" + RESET);
        printCentered(CYAN + "|| | |/                                                                                                        \\| | ||" + RESET);
        printCentered(CYAN + "|| | /                                                                                                          \\ | ||" + RESET);
        printCentered(CYAN + "|| |/                                                                                                            \\| ||" + RESET);
        printCentered(CYAN + "||/________________________________________________________________________________________________________________\\||" + RESET);
        printCentered(stageLabel);
        cout << endl;
    } else {

        // Симметричный каменный зал с массивными двустворчатыми дверьми по бокам
        cout << CYAN << R"(
//======================================================================\\
||        |                                                    |        ||
||        |                                                    |        ||
||        |                                                    |        ||
||        |                                                    |        ||
||     /  |                                                    |  \     ||
||   / |  |                                                    |  | \   ||
||  /| |  |                                                    |  | |\  ||
|| | | |  |                                                    |  | | | ||
|| | | |  |____________________________________________________|  | | | ||
|| | |*| /                                                      \ |*| | ||
|| |*| |/                                                        \| |*| ||
|| | | /                                                          \ | | ||
|| | |/                                                            \| | ||
|| | /                                                              \ | ||
|| |/                                                                \| ||
|| /                                                                  \ ||
||/____________________________________________________________________\||
)" << RESET << endl;
    }
}

    
         



int getTerminalWidth() {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) {
        return w.ws_col;
    }
    return 80;
}

int getVisibleLength(const string& text) {
    int len = 0;
    bool inEscape = false;
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (inEscape) {
            if (c == 'm') inEscape = false;
        } else if (c == '\033') {
            inEscape = true;
        } else if ((c & 0xC0) != 0x80) {
            // Считаем только начальные байты символов UTF-8 (чтобы русские буквы считались как 1 символ, а не 2)
            len++;
        }
    }
    return len;
}

void printCentered(const string& text) {
    int termWidth = getTerminalWidth();
    int visLen = getVisibleLength(text);
    int pad = (termWidth - visLen) / 2;
    if (pad > 0) {
        cout << string(pad, ' ');
    }
    cout << text << "\033[K" << endl;
}

MenuKey readMenuKey() {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    newt.c_cc[VMIN] = 1;
    newt.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    unsigned char ch = 0;
    if (read(STDIN_FILENO, &ch, 1) <= 0) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
        return MenuKey::Other;
    }

    MenuKey result = MenuKey::Other;
    if (ch == '\033') {
        // Ставим короткий таймаут (0.1с), чтобы отличить одиночный Esc от стрелки
        newt.c_cc[VMIN] = 0;
        newt.c_cc[VTIME] = 1;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);

        char c1 = 0, c2 = 0;
        if (read(STDIN_FILENO, &c1, 1) > 0 && read(STDIN_FILENO, &c2, 1) > 0) {
            if (c1 == '[') {
                if (c2 == 'A') result = MenuKey::Up;
                else if (c2 == 'B') result = MenuKey::Down;
                else if (c2 == 'C') result = MenuKey::Right;
                else if (c2 == 'D') result = MenuKey::Left;
            }
        } else {
            result = MenuKey::Escape;
        }
        } else if (ch == '\n' || ch == '\r') {
        result = MenuKey::Enter;
    } else if (ch == '\t') {
        result = MenuKey::Tab;

    } else if (ch >= '1' && ch <= '6') {
        if (ch == '1') result = MenuKey::Key1;
        else if (ch == '2') result = MenuKey::Key2;
        else if (ch == '3') result = MenuKey::Key3;
        else if (ch == '4') result = MenuKey::Key4;
        else if (ch == '5') result = MenuKey::Key5;
        else if (ch == '6') result = MenuKey::Key6;
        } else if (ch == 'i' || ch == 'I') {
        result = MenuKey::KeyI;
    } else if (ch == 'm' || ch == 'M') {
        result = MenuKey::KeyM;
    } else if (ch == 0xD0 || ch == 0xD1) {
        newt.c_cc[VMIN] = 0;
        newt.c_cc[VTIME] = 1;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
        unsigned char c2 = 0;
        if (read(STDIN_FILENO, &c2, 1) > 0) {
            if ((ch == 0xD1 && c2 == 0x88) || (ch == 0xD0 && c2 == 0xA8)) {
                result = MenuKey::KeyI; // Русские 'ш' и 'Ш'
            } else if ((ch == 0xD1 && c2 == 0x8C) || (ch == 0xD0 && c2 == 0xAC)) {
                result = MenuKey::KeyM; // Русские 'ь' и 'Ь'
            }
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
}



    // Хаб
    void drawHubScene(const Hero& player, int selectedSlot) {
    vector<vector<string>> s(6, vector<string>(4, "                 "));
    vector<string> baseColor = { YELLOW, BLUE, RED, MAGENTA, GREEN, CYAN };

    if (player.goldSpent < 45) {
        s[0] = { "        ( )      ", "  (o)  (   )     ", " /|T|\\  ***  [ ] ", "_/___\\_______[_]_" };
    } else if (player.goldSpent < 90) {
        s[0] = { "  .-----------.  ", " /  ЛАВКА [T]  \\ ", " | (o)    [ ]  | ", "_|_/|\\____[_]__|_" };
    } else {
        s[0] = { "  .==[ $$$ ]==.  ", " / БОГАТАЯ ЛАВКА\\", " |[$$] (o) [$$$]|", "_|___/T|\\_______|" };
    }

    if (player.healerSaved) {
        baseColor[1] = GREEN;
        s[1] = { "    *  .+.  *    ", "  (o) [===]      ", " /|+|[=====]     ", "_/_|_[_____]_____" };
    } else {
        s[1] = { "       . .       ", "      [===]      ", "     [=====]     ", "_____[_____]_____" };
    }

    s[2] = { "      _____      ", "     |     |  _  ", "     | [K] | [T] ", "_____|_____|__|_ " };
    s[3] = { "       /\\        ", "      |  |       ", "      |[M]|      ", "______|__|_______" };
    s[4] = { "     .-----.     ", "     |#|[V]|     ", "     |#|   |     ", "_____|#|___|_____" };
    s[5] = { "                 ", "         .       ", "       .oOo.     ", "______(_____)____" };

    string topBeam = "";
    for (int i = 0; i < 6; i++) {
        topBeam += (i == selectedSlot) ? (CYAN + BOLD + "========▼========" + RESET) : (CYAN + "=================" + RESET);
    }

    string row0 = "", row1 = "", row2 = "", row3 = "";
    for (int i = 0; i < 6; i++) {
        string col = (i == selectedSlot) ? (CYAN + BOLD) : baseColor[i];
        row0 += col + s[i][0] + RESET;
        row1 += col + s[i][1] + RESET;
        row2 += col + s[i][2] + RESET;
        row3 += col + s[i][3] + RESET;
    }

    string rightDoorColor = (selectedSlot == 6) ? (YELLOW + BOLD) : CYAN;

    printCentered(CYAN + "//========" + RESET + topBeam + CYAN + "========\\\\" + RESET);
    printCentered(CYAN + "||     |" + RESET + row0 + rightDoorColor + "|     ||" + RESET);
    printCentered(CYAN + "||  /  |" + RESET + row1 + rightDoorColor + "|  \\  ||" + RESET);
    printCentered(CYAN + "|| / | |" + RESET + row2 + rightDoorColor + "| | \\ ||" + RESET);
    printCentered(CYAN + "|| | | |" + RESET + row3 + rightDoorColor + "| | | ||" + RESET);
    printCentered(CYAN + "|| | |*| /                                                                                                  " + rightDoorColor + "\\ |*| | ||" + RESET);
    printCentered(CYAN + "|| |*| |/                                                                                                    " + rightDoorColor + "\\| |*| ||" + RESET);
    printCentered(CYAN + "|| | | /                                                                                                      " + rightDoorColor + "\\ | | ||" + RESET);
    printCentered(CYAN + "|| | |/                                                                                                        " + rightDoorColor + "\\| | ||" + RESET);
    printCentered(CYAN + "|| | /                                                                                                          " + rightDoorColor + "\\ | ||" + RESET);
    printCentered(CYAN + "|| |/                                                                                                            " + rightDoorColor + "\\| ||" + RESET);
    printCentered(CYAN + "||/________________________________________________________________________________________________________________\\||" + RESET);
}



int openPauseMenu(Hero& player, const vector<Room>& rooms, int currentRoom, int activeSlot, string& statusMsg) {
    int sel = 0; // 0 = Продолжить, 1 = Сохранить, 2 = Сохранить и выйти, 3 = Выйти без сохранения
    string pauseNote = CYAN + "Слот сохранения: #" + to_string(activeSlot) + RESET;
    clearScreen();

    while (true) {
        cout << "\033[H\033[?25l" << endl << endl;
        printCentered(CYAN + BOLD + "╔══════════════════════════════════════════════════════╗" + RESET);
        printCentered(CYAN + BOLD + "║                     МЕНЮ ПАУЗЫ                       ║" + RESET);
        printCentered(CYAN + BOLD + "╚══════════════════════════════════════════════════════╝" + RESET);
        cout << endl;

        string o1 = (sel == 0) ? (GREEN + BOLD + "► [ 1. Продолжить игру ]" + RESET)                   : ("    1. Продолжить игру");
        string o2 = (sel == 1) ? (CYAN + BOLD + "► [ 2. Сохранить игру ]" + RESET)                    : ("    2. Сохранить игру");
        string o3 = (sel == 2) ? (YELLOW + BOLD + "► [ 3. Сохранить и выйти в главное меню ]" + RESET) : ("    3. Сохранить и выйти в главное меню");
        string o4 = (sel == 3) ? (RED + BOLD + "► [ 4. Выйти в главное меню без сохранения ]" + RESET): ("    4. Выйти в главное меню без сохранения");

        printCentered("┌──────────────────────────────────────────────────────┐");
        printCentered(o1);
        printCentered(o2);
        printCentered(o3);
        printCentered(o4);
        printCentered("└──────────────────────────────────────────────────────┘");
        cout << endl;
        printCentered(pauseNote);
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-4] — выбор, [Enter] — подтвердить, [Esc] — в игру" + RESET);

        MenuKey k = readMenuKey();
        if (k == MenuKey::Up) { sel = (sel + 3) % 4; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % 4; continue; }
        if (k == MenuKey::Escape || k == MenuKey::Key1) { cout << "\033[?25h"; clearScreen(); return 0; }
        if (k == MenuKey::Key2) sel = 1;
        else if (k == MenuKey::Key3) sel = 2;
        else if (k == MenuKey::Key4) sel = 3;
        else if (k != MenuKey::Enter) continue;

        if (sel == 0) {
            cout << "\033[?25h";
            clearScreen();
            return 0;
        } else if (sel == 1) {
            saveGame(activeSlot, player, rooms, currentRoom);
            pauseNote = GREEN + BOLD + "Игра успешно сохранена в слот #" + to_string(activeSlot) + "!" + RESET;
            statusMsg = GREEN + "Прогресс сохранён в слот #" + to_string(activeSlot) + "." + RESET;
        } else if (sel == 2) {
            saveGame(activeSlot, player, rooms, currentRoom);
            cout << "\033[?25h";
            return 1;
        } else if (sel == 3) {
            cout << "\033[?25h";
            return 1;
        }
    }
}

void drawExplorableRoomScene(const Room& room, const Hero& player, int selectedSlot) {
    vector<vector<string>> wallArt(5, vector<string>(5, "                    "));
    vector<string> slotColors(5, CYAN);

    for (int i = 0; i < 5; i++) {
        const RoomFeature& f = room.features[i];
        if (f.type == FeatureType::Door) {
            if (f.locked) {
                slotColors[i] = RED + BOLD;
                wallArt[i] = {
                    "    .--------.      ",
                    "   /  |    |  \\     ",
                    "  | ==[####]== |    ",
                    "  |   |    |   |    ",
                    "__|___|____|___|____"
                };
            } else {
                slotColors[i] = YELLOW;
                string arr = f.dirLabel.empty() ? "->" : f.dirLabel;
                if (arr.size() == 1) arr += " ";
                wallArt[i] = {
                    "    .--------.      ",
                    "   /          \\     ",
                    "  |   [ " + arr + " ]   |    ",
                    "  |   |    |   |    ",
                    "__|___|____|___|____"
                };
            }
        } else if (f.type == FeatureType::Chest) {
            slotColors[i] = f.used ? "" : (f.locked ? RED : YELLOW);
            if (f.used) {
                wallArt[i] = { "                    ", "                    ", "   .-----------.    ", "   \\___________/    ", "____________________" };
            } else {
                string lockTag = f.locked ? "[X]" : "===";
                wallArt[i] = { "                    ", "     .-------.      ", "    /_________\\     ", "    |  " + lockTag + "  |     ", "____|_________|_____" };
            }
        } else if (f.type == FeatureType::Altar) {
            slotColors[i] = (f.altarMode > 0) ? (MAGENTA + BOLD) : BLUE;
            string rune = (f.altarMode == 1) ? "[M]" : (f.altarMode == 2 ? "[+]" : (f.altarMode == 3 ? "[H]" : "[?]"));
            wallArt[i] = { "        / \\         ", "       ( * )        ", "       .-'-.        ", "      | " + rune + " |       ", "______|_____|_______" };
        } else if (f.type == FeatureType::Remains) {
            slotColors[i] = f.used ? "" : RED;
            wallArt[i] = { "                    ", "                    ", "      _.-~-._       ", "    _( [XXX] )_     ", "___(___________)____" };
        } else if (f.type == FeatureType::Npc) {
            slotColors[i] = GREEN;
            wallArt[i] = { "       .---.        ", "      / o o \\       ", "     .-'---'-.      ", "    / | [?] | \\     ", "____|_|_____|_|_____" };
        } else {
            wallArt[i] = { "                    ", "                    ", "                    ", "                    ", "____________________" };
        }
    }
    string topHeader = "";
    for (int i = 0; i < 5; i++) {
        string mark = (i == selectedSlot) ? (CYAN + BOLD + "======[ " + to_string(i + 1) + " ▼ ]=======" + RESET)
                                          : (CYAN + "=======[ " + to_string(i + 1) + " ]========" + RESET);
        topHeader += mark;
    }
    printCentered(CYAN + "//====" + RESET + topHeader + CYAN + "====\\\\" + RESET);
    printCentered(CYAN + "||    |                                                                                                    |    ||" + RESET);

    for (int row = 0; row < 5; row++) {
        string line = "";
        for (int col = 0; col < 5; col++) {
            string cell = wallArt[col][row];
            int vis = getVisibleLength(cell);
            if (vis < 20) cell += string(20 - vis, (row == 4 ? '_' : ' '));
            string c = (col == selectedSlot) ? (CYAN + BOLD) : slotColors[col];
            line += c + cell + RESET;
        }
        printCentered(CYAN + "||    |" + RESET + line + CYAN + "|    ||" + RESET);
    }

    auto heroArt = getHeroExplorationArt(player.hClass);
    string hCol = getClassColor(player.hClass);
    int leftOffset = 4 + selectedSlot * 20;

    for (int r = 0; r < 11; r++) {
        string leftWall  = (r < 3) ? (string(2 - r, ' ') + "/" + string(r, ' ')) : "   ";
        string rightWall = (r < 3) ? (string(r, ' ') + "\\" + string(2 - r, ' ')) : "   ";
        int innerWidth = 108;
        int curLeft = leftOffset;

        if (r == 9)  { leftWall = "\\  "; rightWall = "  /"; }
        if (r == 10) { leftWall = " \\_"; rightWall = "_/ "; innerWidth = 106; curLeft = std::max(0, leftOffset - 1); }

        int artW = getVisibleLength(heroArt[r]);
        int padR = std::max(0, innerWidth - curLeft - artW);
        char fillChar = (r == 10) ? '_' : ' ';

        string inner = string(curLeft, fillChar) + hCol + heroArt[r] + RESET + CYAN + string(padR, fillChar) + RESET;
        printCentered(CYAN + "||" + leftWall + RESET + inner + CYAN + rightWall + "||" + RESET);
    }
    printCentered(CYAN + "\\\\==============================================================================================================//" + RESET);
}





void drawCompactMap(const vector<Room>& rooms, int currentRoomIndex) {
    auto boxLine = [](const string& content) {
        int pad = std::max(0, 84 - getVisibleLength(content));
        printCentered(CYAN + "||  " + RESET + content + string(pad, ' ') + CYAN + "||" + RESET);
    };
    for (const string& line : renderFloorGrid(rooms, currentRoomIndex)) {
        boxLine(line);
    }
    boxLine("Локация: " + CYAN + BOLD + rooms[currentRoomIndex].title + RESET + "  (" + CYAN + "#" + RESET + " вы, " + GREEN + "x" + RESET + " зачищено, " + MAGENTA + "B" + RESET + " босс)");
}

void drawHubMap(const vector<Room>& rooms, int currentRoomIndex) {
    cout << endl;
    printCentered(CYAN + "//================================= [ КАРТА ПОДЗЕМЕЛЬЯ ] =================================\\\\" + RESET);
    auto boxLine = [](const string& content) {
        int pad = std::max(0, 86 - getVisibleLength(content));
        printCentered(CYAN + "||  " + RESET + content + string(pad, ' ') + CYAN + "  ||" + RESET);
    };
    for (const string& line : renderFloorGrid(rooms, currentRoomIndex)) {
        boxLine(line);
    }
    boxLine("(" + CYAN + "#" + RESET + " вы, " + YELLOW + "T" + RESET + " торговец, " + GREEN + "x" + RESET + " зачищено, " + MAGENTA + "B" + RESET + " босс, ? туман)");
    printCentered(CYAN + "\\\\========================================================================================//" + RESET);
}
    

vector<string> getEnemyBattleArt(const string& name) {
    if (name == "Гоблин") return {
        "      ,      ,       ",
        "     /(.-  -.)\\      ",
        " |\\  \\/      \\/  /|  ",
        " | \\ / =.  .= \\ / |  ",
        " \\( \\   o\\/o   / )/  ",
        "  \\_, '-/  \\-' ,_/   ",
        "    /   \\__/   \\     "
    };
    if (name == "Орк-воин") return {
        "      .---.          ",
        "     /     \\         ",
        "    | () () |        ",
        "     \\  ^  /         ",
        "    .-|||||-.        ",
        "   /  |===|  \\       ",
        "  |   |   |   |  /|  "
    };
    if (name == "Скелет-воин") return {
        "      .-----.        ",
        "     / _   _ \\       ",
        "    | (x) (x) |      ",
        "     \\   ^   /       ",
        "    .-'-----'-.      ",
        "   /  | === |  \\ /|  ",
        "  |   |  |  |   | |  "
    };
    if (name == "Призрак") return {
        "       .---.         ",
        "      / o o \\        ",
        "     |   O   |       ",
        "     |  ~~~  |       ",
        "      \\     /        ",
        "       )   (         ",
        "      /  ~  \\        "
    };
    if (name == "Темный алхимик") return {
        "       _/\\_          ",
        "      /____\\         ",
        "     | (o o) |   _   ",
        "      \\  -  /   ( )  ",
        "    .-'-----'-. |*|  ",
        "   /  | [X] |  \\|_|  ",
        "  |   |     |   |    "
    };
    if (name == "Темный Властелин (БОСС)") return {
        "   /\\   .---.   /\\   ",
        "  /  \\ / \\ / \\ /  \\  ",
        " |      \\ 0 /      | ",
        " |    | 0   0 |    | ",
        "  \\  / \\(|||)/ \\  /  ",
        " __\\/___//|\\\\___\\/__ ",
        "/  /\\  \\     /  /\\  \\"
    };
    return {
        "      |\\   /|        ",
        "      |=====|        ",
        "     |[=X=X=]|   /\\  ",
        "      \\  V  /   /  \\ ",
        "    .-[#####]-. |++| ",
        "   /  | ### |  \\|__| ",
        "  |   |  |  |   | || "
    };
}

void drawBattleArena(const Hero& player, const Enemy& enemy, int animState, const string& popupText) {
    auto hArt = getHeroBattleArt(player.hClass, animState);
    auto eArt = getEnemyBattleArt(enemy.name);

    string cName = getClassName(player.hClass);
    string hCol = (animState == 3) ? (RED + BOLD) : getClassColor(player.hClass);
    string eCol = (animState == 2) ? (RED + BOLD) : YELLOW;

    int hShift = (animState == 1) ? 10 : ((animState == 2) ? 16 : 0);
    int eShift = (animState == 2) ? 4 : ((animState == 3) ? -12 : 0);

    printCentered(CYAN + "//======================================================================================\\\\" + RESET);
    string hdr = "[ ГЕРОЙ: " + BOLD + player.name + " (" + cName + ")" + RESET + " ]";
    string ehdr = "[ ВРАГ: " + RED + BOLD + enemy.name + RESET + " ]";
    int hPad = std::max(2, 82 - getVisibleLength(hdr) - getVisibleLength(ehdr));
    printCentered(CYAN + "||  " + RESET + hdr + string(hPad, ' ') + ehdr + CYAN + "  ||" + RESET);

    string popRow = popupText.empty() ? "" : (string(34, ' ') + YELLOW + BOLD + popupText + RESET);
    printCentered(CYAN + "||  " + RESET + popRow + string(std::max(0, 84 - getVisibleLength(popRow)), ' ') + CYAN + "||" + RESET);

    for (int i = 0; i < 7; i++) {
        string midFx = "    VS    ";
        if (animState == 1 && i == 3) midFx = YELLOW + BOLD + "  =====>  " + RESET;
        if (animState == 2 && i == 2) midFx = RED + BOLD + "  \\ * /   " + RESET;
        if (animState == 2 && i == 3) midFx = RED + BOLD + " --[X]--  " + RESET;
        if (animState == 2 && i == 4) midFx = RED + BOLD + "  / * \\   " + RESET;
        if (animState == 3 && i == 3) midFx = RED + BOLD + "  <====!  " + RESET;

        int leftPad = 2 + hShift;
        int midPad = std::max(1, 24 - hShift + eShift);
        string line = string(leftPad, ' ') + hCol + hArt[i] + RESET + string(midPad, ' ') + midFx + "   " + eCol + eArt[i] + RESET;
        int rPad = std::max(0, 84 - getVisibleLength(line));
        printCentered(CYAN + "||  " + RESET + line + string(rPad, ' ') + CYAN + "||" + RESET);
    }

    auto miniBar = [](float cur, float mx, const string& col) {
        int f = std::max(0, std::min(10, (int)((std::max(0.0f, cur) / mx) * 10)));
        return "[" + col + string(f, '#') + RESET + string(10 - f, '-') + "] " + to_string((int)std::max(0.0f, cur)) + "/" + to_string((int)mx);
    };
    string lStat = "HP: " + miniBar(player.hp, player.maxHp, GREEN) + " | ОД: " + CYAN + BOLD + to_string(player.ap) + "/" + to_string(player.maxAp) + RESET;
    if (player.maxMana > 0) lStat += " | MP: " + BLUE + BOLD + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET;
    string rStat = "HP: " + miniBar(enemy.hp, enemy.maxHp, RED);
    int sPad = std::max(2, 82 - getVisibleLength(lStat) - getVisibleLength(rStat));
    printCentered(CYAN + "||  " + RESET + lStat + string(sPad, ' ') + rStat + CYAN + "  ||" + RESET);
    printCentered(CYAN + "||======================================================================================||" + RESET);
}

int showDialog(
    const string& speakerName,
    const string& themeColor,
    const vector<string>& portrait,
    const vector<string>& speechLines,
    const vector<string>& options,
    const string& statusLine
) {
    int sel = 0;
    int total = static_cast<int>(options.size());
    if (total == 0) return -1;

    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l";
        printCentered(themeColor + "//===============================================================================\\\\" + RESET);

        // Заголовок с именем говорящего
        string header = "[ " + BOLD + speakerName + RESET + themeColor + " ]";
        int hPad = std::max(0, 81 - getVisibleLength(header));
        int hLeft = hPad / 2, hRight = hPad - hLeft;
        printCentered(themeColor + "||" + string(hLeft, ' ') + header + string(hRight, ' ') + "||" + RESET);
        printCentered(themeColor + "||                                                                               ||" + RESET);

        // Портрет говорящего по центру
        for (const string& pLine : portrait) {
            int pPad = std::max(0, 81 - getVisibleLength(pLine));
            int pLeft = pPad / 2, pRight = pPad - pLeft;
            printCentered(themeColor + "||" + RESET + string(pLeft, ' ') + themeColor + pLine + RESET + string(pRight, ' ') + themeColor + "||" + RESET);
        }
        printCentered(themeColor + "||                                                                               ||" + RESET);

        // Блок текста реплики
        printCentered(themeColor + "||" + RESET + "   +-------------------------------------------------------------------------+   " + themeColor + "||" + RESET);
        for (const string& line : speechLines) {
            int vis = getVisibleLength(line);
            int spaces = std::max(0, 71 - vis);
            printCentered(themeColor + "||" + RESET + "   | " + line + string(spaces, ' ') + " |   " + themeColor + "||" + RESET);
        }
        printCentered(themeColor + "||" + RESET + "   +-------------------------------------------------------------------------+   " + themeColor + "||" + RESET);
        printCentered(themeColor + "||                                                                               ||" + RESET);
        printCentered(themeColor + "\\\\===============================================================================//" + RESET);
        cout << endl;

        // Вычисляем ширину рамки вариантов ответа под самую длинную строку
        int boxWidth = 44;
        for (int i = 0; i < total; i++) {
            string fullOpt = to_string(i + 1) + ". " + options[i];
            boxWidth = std::max(boxWidth, getVisibleLength(fullOpt) + 12);
        }
        boxWidth = std::min(boxWidth, 82);

        printCentered("┌" + string(boxWidth, '-') + "┐");
        for (int i = 0; i < total; i++) {
            string label = to_string(i + 1) + ". " + options[i];
            bool active = (i == sel);
            string row = active
                ? ("│ " + themeColor + BOLD + "► [ " + label + " ]" + RESET)
                : ("│     " + label);
            int pad = std::max(0, boxWidth - getVisibleLength(row) + 1);
            printCentered(row + string(pad, ' ') + "│");
        }
        printCentered("└" + string(boxWidth, '-') + "┘");

        if (!statusLine.empty()) {
            cout << endl;
            printCentered(statusLine);
        }
        cout << endl;
        printCentered(YELLOW + "Управление: [↑/↓] или [1-" + to_string(std::min(9, total)) + "] — выбор, [Enter] — подтвердить, [Esc] — выход" + RESET);
        cout << "\033[J" << flush;

        MenuKey k = readMenuKey();
        if (k == MenuKey::Up)   { sel = (sel + total - 1) % total; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % total; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return -1; }

        if (k == MenuKey::Key1 && total >= 1) sel = 0;
        else if (k == MenuKey::Key2 && total >= 2) sel = 1;
        else if (k == MenuKey::Key3 && total >= 3) sel = 2;
        else if (k == MenuKey::Key4 && total >= 4) sel = 3;
        else if (k == MenuKey::Key5 && total >= 5) sel = 4;
        else if (k == MenuKey::Key6 && total >= 6) sel = 5;
        else if (k != MenuKey::Enter) continue;

        cout << "\033[?25h";
        return sel;
    }
}






/*
//==============================================================================================================\\
||   [ 1. НАЗАД ← ]       [ 2. СУНДУК ]       [ 3. АЛТАРЬ ▼ ]      [ 4. ВВЕРХ ↑ ]       [ 5. ВПЕРЁД → ]    ||
||                                                                                                              ||
||     .--------.                                   / \                                        .--------.       ||
||    /          \          .-------.              ( * )              .--------.              /          \      ||
||   |   [ <- ]   |        /_________\            .-'-.             /    /\    \            |   [ -> ]   |     ||
||   |   |    |   |        |  [===]  |           | [M] |           |   |  |   |           |   |    |   |     ||
||   |   |  o |   |        |_________|           |_____|           |   |  |   |           |   | o  |   |     ||
||___|___|____|___|_____________________________/_______\__________|___|__|___|___________|___|____|___|_____||
||  /                                                                                                        \  ||
|| /                                                .-----.                                                   \ ||
||/                                               0 |     |                                                    \||
||                                                \\|[===||                                                     ||
||                                               __\\ --- /                                                     ||
||                                               `.-[=====]-.                                                   ||
||                                               /   / + \  \                                                   ||
||                                              |   |  |  |  |                                                  ||
||                                              |   |  |  |  |                                                  ||
||                                              |   |  |  |  |                                                  ||
||                                              |___|__|__|__|                                                  ||
||                                                  ||   || \ \                                                 ||
||\                                                [==] [==] \/                                                /||
|| \__________________________________________________________________________________________________________/ ||
\\==============================================================================================================//

                   Выбрано: [ 3. Древний алтарь ] — Доступно благословение или активация маяка ТП
                          HP: 14/14 | MP: 4/4 | Урон: 4 | Отмычки: 1 | Золото: 25g
──────────────────────────────────────────────────────────────────────────────────────────────────────────────────
                                   Вы подошли к алтарю в центре зала.
──────────────────────────────────────────────────────────────────────────────────────────────────────────────────
     [←/→] перемещение по залу | [Enter] взаимодействие | [1-5] быстрый выбор | [I] сумка | [M] карта | [Esc]

*/


// Inventory
//
//
/*
==================================================================================================================
МАКЕТ ОКНА «БОЕВОЙ ИНВЕНТАРЬ / БЫСТРЫЕ СЛОТЫ» (ОТКРЫВАЕТСЯ В БОЮ — ТОЛЬКО РАСХОДНИКИ)
==================================================================================================================

//===============================================================================\\
||                                                                               ||
||       ____   ____               ____   ____               ____   ____         ||
||      |           |             |           |             |           |        ||
||      |           |             |           |             |           |        ||
||      |     X     |             |     X     |             |     X     |        ||
||      |           |             |           |             |           |        ||
||      |____   ____|             |____   ____|             |____   ____|        ||
||                                                                               ||
||       ____   ____               ____   ____               ____   ____         ||
||      |           |             |           |             |           |        ||
||      |           |             |           |             |           |        ||
||      |     X     |             |     X     |             |     X     |        ||
||      |           |             |           |             |           |        ||
||      |____   ____|             |____   ____|             |____   ____|        ||
||                                                                               ||
\\===============================================================================//

==================================================================================================================
*/

/*
==================================================================================================================
МАКЕТ ОКНА «УЛУЧШЕННЫЙ БОЕВОЙ ИНВЕНТАРЬ» (8 СЛОТОВ: 2x4 — ПОСЛЕ УЛУЧШЕНИЯ ЗА КВЕСТ / В ЛАВКЕ)
==================================================================================================================

//=====================================================================================================\\
||                                                                                                     ||
||       ____   ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |           |             |           |             |           |             |           |    ||
||      |     X     |             |     X     |             |     X     |             |     X     |    ||
||      |           |             |           |             |           |             |           |    ||
||      |____   ____|             |____   ____|             |____   ____|             |____   ____|    ||
||                                                                                                     ||
||       ____   ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |           |             |           |             |           |             |           |    ||
||      |     X     |             |     X     |             |     X     |             |     X     |    ||
||      |           |             |           |             |           |             |           |    ||
||      |____   ____|             |____   ____|             |____   ____|             |____   ____|    ||
||                                                                                                     ||
\\=====================================================================================================//

==================================================================================================================
*/



/*
==================================================================================================================
МАКЕТ ОКНА «ЭКИПИРОВКА И СУМКА» (КОНЦЕПТ ДЛЯ РЕАЛИЗАЦИИ)
==================================================================================================================

//==============================================================================================================\\
||                                                                                                              ||
||   [ ЭКИПИРОВКА ]              [ АКСЕССУАРЫ ]              [ СУМКА / БЫСТРЫЕ СЛОТЫ (2x3) ]                    ||
||                                                                                                              ||
||    ____   ____                 ____   ____                 ____   ____          ____   ____          ____   ____  ||
||   |           |               |           |               |           |        |           |        |           | ||
||   |   [ГЛВ]   |               |   [АК1]   |               |    .-.    |        |     X     |        |     X     | ||
||   |  Голова   |               |  Амулет   |               |   ( + )   |        |  Пусто    |        |  Пусто    | ||
||   |           |               |           |               |   |HP |   |        |           |        |           | ||
||   |____   ____|               |____   ____|               |____   ____|        |____   ____|        |____   ____| ||
||                                                                                                              ||
||    ____   ____                 ____   ____                 ____   ____          ____   ____          ____   ____  ||
||   |           |               |           |               |           |        |           |        |           | ||
||   |   [ТЕЛ]   |               |   [АК2]   |               |     X     |        |    .-.    |        |  .-----.  | ||
||   |   Тело    |               |  Кольцо   |               |  Пусто    |        |   ( * )   |        | (==[T]==) | ||
||   |           |               |           |               |           |        |   |MP |   |        |  | ~ ~ |  | ||
||   |____   ____|               |____   ____|               |____   ____|        |____   ____|        |____   ____| ||
||                                                                                                              ||
||    ____   ____                 ____   ____                                                                   ||
||   |           |               |           |                                                                  ||
||   |   [ПЕР]   |               |   [АК3]   |               [ ВЫБРАНО: Лечебное зелье (x5) ]                   ||
||   | Перчатки  |               | Реликвия  |               Восстанавливает +12 HP.                            ||
||   |           |               |           |                                                                  ||
||   |____   ____|               |____   ____|               [Enter] Использовать / Экипировать                 ||
||                                                           [E] Поместить / Переместить в слот                 ||
||    ____   ____                                            [M] Открыть карту подземелья                       ||
||   |           |                                           [Esc / I] Закрыть инвентарь                        ||
||   |   [БОТ]   |                                                                                              ||
||   |  Ботинки  |                                                                                              ||
||   |           |                                                                                              ||
||   |____   ____|                                                                                              ||
||                                                                                                              ||
\\==============================================================================================================//

Иконки предметов для ячеек 11x5:
- Лечебное зелье:  .-.  / ( + ) / |HP | / '---'
- Зелье маны:      .-.  / ( * ) / |MP | / '---'
- Свиток ТП:     .-----. / (==[T]==) / | ~ ~ | / '-----'
- Пустой слот:      X   / Пусто
==================================================================================================================
*/


/*
==================================================================================================================
МАКЕТ ОКНА «ВИТРИНА ТОРГОВЦА (1. ТОРГОВАТЬ)» С КУРСОРОМ ВЫБОРА И ПЛАШКОЙ ОПИСАНИЯ
==================================================================================================================

//=====================================================================================================\\
||                                                                                                     ||
||       ____ ▼ ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |    .-.    |             |    .-.    |             |  .-----.  |             |    / \    |    ||
||      |   ( + )   |             |   ( * )   |             | (==[T]==) |             |   ( * )   |    ||
||      |   |HP |   |             |   |MP |   |             |  | ~ ~ |  |             |    \_/    |    ||
||      |____ 8g ___|             |____ 5g ___|             |____ 1g ___|             |____ 5g ___|    ||
||                                                                                                     ||
||       ____   ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |           |             |           |             |           |             |           |    ||
||      |     X     |             |     X     |             |     X     |             |     X     |    ||
||      |           |             |           |             |           |             |           |    ||
||      |____   ____|             |____   ____|             |____   ____|             |____   ____|    ||
||                                                                                                     ||
\\=====================================================================================================//

  Выбрано: [ Лечебное зелье (+10 HP) ] — Цена: 8 gold | В сумке: 5 шт. | Кошелёк: 20g
  Управление: [↑/↓/←/→] — выбор товара, [Enter] — купить, [Esc] — назад к прилавку

==================================================================================================================
*/

/*
==================================================================================================================
МАКЕТ ОКНА «ВЫБОР СТАРТОВОГО ДАРА» (ВЕРТИКАЛЬНАЯ СЕТКА 3x2 — 6 СЛОТОВ ПОСЛЕ ВЫБОРА КЛАССА)
==================================================================================================================

//===============================================================\\
||                                                               ||
||                    ВЫБОР СТАРТОВОГО ДАРА                      ||
||                                                               ||
||          ____ ▼ ____                     ____   ____          ||
||         |           |                   |           |         ||
||         |    .-.    |                   |    .-.    |         ||
||         |   /   \   |                   |   ( + )   |         ||
||         |   \___/   |                   |   |HP |   |         ||
||         |____   ____|                   |____   ____|         ||
||                                                               ||
||          ____   ____                     ____   ____          ||
||         |           |                   |           |         ||
||         |    .-.    |                   |    / \    |         ||
||         |   ( * )   |                   |   ( * )   |         ||
||         |   |MP |   |                   |    \_/    |         ||
||         |____   ____|                   |____   ____|         ||
||                                                               ||
||          ____   ____                     ____   ____          ||
||         |           |                   |           |         ||
||         |    _O     |                   |     ,     |         ||
||         |   | |     |                   |   .---.   |         ||
||         |   |_L     |                   |  (  *  )  |         ||
||         |____   ____|                   |____   ____|         ||
||                                                               ||
\\===============================================================================//

  Выбрано: [ 1. Кольцо жизни ] — Увеличивает максимальное здоровье (+5% HP).
  Управление: [↑/↓/←/→] или [1-6] — выбор, [Enter] — подтвердить дар

Список даров в сетке:
1. Кольцо жизни (+5% к макс. HP)        | 2. Зелья здоровья (+5 шт.)
3. Зелья маны (+5 шт.)                  | 4. Амулет активности (+2 / +1 макс. ОД)
5. Отмычка (открывает запертые замки)   | 6. Бомба (5 шт. — урон в бою)
==================================================================================================================
*/

/*
==================================================================================================================
МАКЕТ ОКНА «ГРИМУАР ЗАКЛИНАНИЙ МАГА» (СТАРТОВЫЙ 4 СЛОТА 1x4 И РАСШИРЕННЫЙ 8 СЛОТОВ 2x4)
==================================================================================================================

--- ВАРИАНТ 1: СТАРТОВЫЙ ГРИМУАР (4 СЛОТА — 1x4) ---
//=====================================================================================================\\
||                                                                                                     ||
||                                    [ ГРИМУАР ЗАКЛИНАНИЙ (4/4) ]                                     ||
||                                                                                                     ||
||       ____ ▼ ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |    ( )    |             |   * . *   |             |    .+.    |             |   .---.   |    ||
||      |   ( * )   |             |  . * * .  |             |   ( + )   |             |  ( (O) )  |    ||
||      |    `~'    |             |   v v v   |             |    '|'    |             |   '---'   |    ||
||      |__2ОД 2MP__|             |__3ОД 4MP__|             |__2ОД 2MP__|             |__1ОД 1MP__|    ||
||                                                                                                     ||
\\=====================================================================================================//

  Выбрано: [ Огненный шар ] — Наносит x2.3 магического урона. Затраты: 2 ОД, 2 MP.
  Управление: [←/→] или [1-4] — выбор заклинания, [Enter] — сотворить, [Esc] — назад в бой

--- ВАРИАНТ 2: РАСШИРЕННЫЙ ГРИМУАР (МАКСИМУМ 8 СЛОТОВ — 2x4) ---
//=====================================================================================================\\
||                                                                                                     ||
||                                    [ ГРИМУАР ЗАКЛИНАНИЙ (8/8) ]                                     ||
||                                                                                                     ||
||       ____ ▼ ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |    ( )    |             |   * . *   |             |    .+.    |             |   .---.   |    ||
||      |   ( * )   |             |  . * * .  |             |   ( + )   |             |  ( (O) )  |    ||
||      |    `~'    |             |   v v v   |             |    '|'    |             |   '---'   |    ||
||      |__2ОД 2MP__|             |__3ОД 4MP__|             |__2ОД 2MP__|             |__1ОД 1MP__|    ||
||                                                                                                     ||
||       ____   ____               ____   ____               ____   ____               ____   ____     ||
||      |           |             |           |             |           |             |           |    ||
||      |           |             |           |             |           |             |           |    ||
||      |     X     |             |     X     |             |     X     |             |     X     |    ||
||      |           |             |           |             |           |             |           |    ||
||      |____   ____|             |____   ____|             |____   ____|             |____   ____|    ||
||                                                                                                     ||
\\=====================================================================================================//

Иконки заклинаний (11x5):
1. Огненный шар:      ( )  / ( * )  / `~'   (2 ОД, 2 MP)
2. Метеоритный дождь: * . * / . * * . / v v v (3 ОД, 4 MP)
3. Молитва жизни:     .+.  / ( + )  / '|'   (2 ОД, 2 MP)
4. Телепорт:         .---. / ( (O) ) / '---' (1 ОД, 1 MP)
==================================================================================================================
*/

/*
==================================================================================================================
ASCII-ПОРТРЕТЫ КЛАССОВ: ВОИН И МАГ
==================================================================================================================

--- 1. ВОИН (шлем, меч и щит) ---
       .---.
      /_____\      /\
     | [===] |     ||
      \  -  /      ||
    .-[=====]-.   _||_
   /  |  +  |  \  
  | .---. | |  |  
  | | + | |_|__|  ()
  | '---' /     \
   \_____/ |   |
     [==] [==]

--- 2. МАГ (шляпа, мантия и посох) ---
          /\
         /  \
        /____\
     __-'----'-__   _
      | (o o) |    (*)
       \  -  /     \|/
     .-'-----'-.    |
    /  . * \.  \    |
   |   |     |  \\  |
   |   |  *  |   \\ |
   |   |_____|   |\( )
   |   | | | |   |  |
   |   | | | |   |  |
   |___|_| |_|___|  |

==================================================================================================================
*/



// Чёрный рыцарь
/*
1.Удар(10% вампиризм)(2ОД)
2.Тёмный щит (50% защита)(1MP)
3.Тёмный клинок(+10%dmg, +5%crit)(4OM)
4.Чёрная кровь(получает урон x1.5 и увеличивает атаку на полученный урон)(4ОД,4ОМ) - пропуск хода
5.Пропуск хода

*/
/* Атакующая стойка с двуручным мечом
                     /\
                    / /
                   / /
      ._____.     / /
      |     |    / /
      |[===]|   / /
      \ --- /  / /
    .-[=====]-/ /
   /   / + __/ /__
  |   |  |`--\ /--'
  |   |  |  // |  
  |   |  | //| |     
  |___|__|0_|__|
      ||   ||
     [==] [==]

*/

/* Атакующая стойка с двуручным мечом(удар)
                    
      ._____. 
      |     |
      |[===]|
      \ --- /        _
    .-[=====]-. ____| |__ __ __ __ __ __ __ __ ___
   /   / + \  ()____| |__ __ __ __ __ __ __ __ __/
  |   |  |  |  |    |_|
  |   |  |  |  |  
  |   |  |  |  |     
  |___|__|__|__|
      ||   ||
     [==] [==]

*/


/*
    Вне боя(меч за спиной)      
        
      ._____. 
    0 |     |
    \\|[===||
   __\\ --- / 
   `.-[=====]-.
   /   / + \  \
  |   |  |  |  |
  |   |  |  |  | 
  |   |  |  |  |    
  |___|__|__|__|
      ||   || \ \
     [==] [==] \/


*/



/*

Легионер

1.Удар
2.Дротик(+20% УКЛ на 1 ход) /1 раз в бою
3.Стена щитов(50% ЗЩТ)
4.Пропуск хода

   
   Атакующая стойка гладиус+щит    
       .---.
   ^  / ___ \       
   \\ ||o o||      
    \\\| - |/       
 /\  .-[===]_______
 || / |++++|  ___  |
 || | |++++| |   | |     
 == | |++++| |   | |  
 () | |++++| |___| |   
    |_||  ||_______|
    [==]  [==]


Атакующая стойка удар гладиусом
        .___ ___. 
    0==||___ ___/
       .---.
   ^  / ___ \       
   \\ ||o o||      
    \\\| - |/       
     .-[===]_______
    / |++++|  ___  |
    | |++++| |   | |     
    | |++++| |   | |  
    | |++++| |___| |   
    |_||  ||_______|
    [==]  [==]

  Вне боя
       .---.  
   ^  / ___ \       
   \\ ||o o||      
    \\\| - |/       
     .-[===]_______
    / |++++|  ___  |
  ()| |++++| |   | |     
  ==| |++++| |   | |  
  ||| |++++| |___| |   
  |||_||  ||_______|
  \/[==]  [==]

*/

                            
/*
==================================================================================================================
ASCII-ПОРТРЕТ КЛАССА: ВОР
==================================================================================================================
        
        .___.
       //_ _\\
       |-----|
      _\_____/_
     /    _    \
    /____/\\____\
   //  |___\\|  \\
  [ ]  /_____() [ ]
       //   \\   
       ||   ||   
      _||   ||_

==================================================================================================================
*/

/*
Гарт Истребитель орков
       
            (___)
     (O     /___\   
     ||    (|o x|)
     ||   __[###]__
     ||  /++/\+++++\
     ||  |+/  \++++|
     ||  |||___\+++|
   __||  |||____\++|
  /  ||  () || ||++|
 /   ||     || ||++|
/____||    [=] [=]
     `'


*/

/*

//==============================================================================================================\\
||                                       [ ПЕРСОНАЖ И ИНВЕНТАРЬ ]                                               ||
||                                                                                                              ||
||   [ ЭКИПИРОВКА ]         [ ХАРАКТЕРИСТИКИ И УМЕНИЯ ]            [ СУМКА / БЫСТРЫЕ СЛОТЫ (2x3) ]              ||
||                                                                                                              ||
||    ____ ▼ ____           Имя: Артур [Чёрный рыцарь]             ____   ____    ____   ____    ____   ____    ||
||   |           |          HP: 14/14 | MP: 4/4 | Урон: 4         |           |  |           |  |           |   ||
||   |   [ОРЖ]   |          Защита: 0% | Уклонение: 0%            |    .-.    |  |    .-.    |  |  .-----.  |   ||
||   |  Двуруч.  |                                                |   ( + )   |  |   ( * )   |  | (==[T]==) |   ||
||   |           |          [ ПАССИВНОЕ УМЕНИЕ ]                  |   |HP |   |  |   |MP |   |  |  | ~ ~ |  |   ||
||   |____   ____|          • Чёрная кровь (Ур. 1)                |____ x5 ___|  |____ x2 ___|  |____ x1 ___|   ||
||                            (Вампиризм +10%, урон x1.5)                                                       ||
||    ____   ____                                                  ____   ____    ____   ____    ____   ____    ||
||   |           |          [ НАВЫКИ КЛАССА ]                     |           |  |           |  |           |   ||
||   |   [БРН]   |          • Тёмный выпад (Ур. 1)                |     ,     |  |    _O     |  |           |   ||
||   |  Кожаная  |          • Тёмный щит (Ур. 1)                  |   .---.   |  |   | |     |  |     X     |   ||
||   |           |          • Тёмный клинок (Ур. 1)               |  (  *  )  |  |   |_L     |  |   Пусто   |   ||
||   |____   ____|          • Жатва душ [Ульт: Закрыт]            |____ x3 ___|  |____ x1 ___|  |____   ____|   ||
||                                                                                                              ||
||    ____   ____       ____   ____                                                                             ||
||   |           |     |           |        [ ВЫБРАНО: Оружие — Стальной двуручник ]                            ||
||   |   [КЛ1]   |     |   [КЛ2]   |        Базовый урон: +4 ед. | Бонус крита: +0%                             ||
||   |  Кольцо 1 |     |  Кольцо 2 |                                                                            ||
||   |  (Пусто)  |     |  (Пусто)  |        [↑/↓/←/→] навигация по всем слотам                                  ||
||   |____   ____|     |____   ____|        [Enter] использовать / снять | [M] карта | [Esc / I] закрыть        ||
\\==============================================================================================================//


*/

/*

//========================================================================================================================\\
||                                            [ ПЕРСОНАЖ И ИНВЕНТАРЬ (8 СЛОТОВ) ]                                         ||
||                                                                                                                        ||
||   [ ЭКИПИРОВКА ]              [ ХАРАКТЕРИСТИКИ И УМЕНИЯ ]           [ СУМКА / БЫСТРЫЕ СЛОТЫ (2x4) ]                    ||
||                                                                                                                        ||
||   ____ ▼ ____   ____   ____   Имя: Артур [Чёрный рыцарь]          ____   ____   ____   ____   ____   ____   ____   ____||
||  |           | |           |  HP: 14/14 | MP: 4/4 | Урон: 4      |           | |           | |           | |           ||
||  |   [ОРЖ]   | |   [БРН]   |  Защита: 0% | Уклонение: 0%         |    .-.    | |    .-.    | |  .-----.  | |     ,     ||
||  |  Двуруч.  | |  Кожаная  |                                     |   ( + )   | |   ( * )   | | (==[T]==) | |   .---.   ||
||  |           | |           |  [ ПАССИВНОЕ УМЕНИЕ ]               |   |HP |   | |   |MP |   | |  | ~ ~ |  | |  (  *  )  ||
||  |____   ____| |____   ____|  • Чёрная кровь (Ур. 1)             |____ x5 ___| |____ x2 ___| |____ x1 ___| |____ x3 ___||
||                                 (Вампиризм +10%, урон x1.5)                                                            ||
||   ____   ____   ____   ____                                       ____   ____   ____   ____   ____   ____   ____   ____||
||  |           | |           |  [ НАВЫКИ КЛАССА ]                  |           | |           | |           | |           ||
||  |   [КЛ1]   | |   [КЛ2]   |  • Тёмный выпад (Ур. 1)             |    _O     | |           | |           | |           ||
||  |  Кольцо 1 | |  Кольцо 2 |  • Тёмный щит (Ур. 1)               |   | |     | |     X     | |     X     | |     X     ||
||  |  (Пусто)  | |  (Пусто)  |  • Тёмный клинок (Ур. 1)            |   |_L     | |   Пусто   | |   Пусто   | |   Пусто   ||
||  |____   ____| |____   ____|  • Жатва душ [Ульт: Закрыт]         |____ x1 ___| |____   ____| |____   ____| |____   ____||
||                                                                                                                        ||
||  ────────────────────────────────────────────────────────────────────────────────────────────────────────────────────  ||
||  Выбрано: [ Оружие — Стальной двуручник ] — Базовый урон: +4 ед. | Бонус крита: +0%                                    ||
||  Управление: [↑/↓/←/→] навигация (12 ячеек) | [Enter] применить / снять | [M] карта | [Esc / I] закрыть                ||
\\========================================================================================================================//


*/