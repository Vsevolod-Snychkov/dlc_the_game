#include "UI.h"
#include "SaveSystem.h"
#include "Localization.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <limits>
#include <sys/ioctl.h>
#include <unistd.h>
#include <termios.h>
#include "classes/ClassManager.h"

using namespace std;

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
            cout << RED << tr("ui_input_err") << RESET;
        }
    }
}

string getRoomIcon(const vector<Room>& rooms, int idx, int currentRoomIndex) {
    if (idx == currentRoomIndex) return CYAN + BOLD + "[#]" + RESET;
    if (!rooms[idx].discovered) return "[?]";
    if (rooms[idx].hasTrader) return YELLOW + BOLD + "[T]" + RESET;
    if (rooms[idx].cleared) return GREEN + "[x]" + RESET;
    if (rooms[idx].isBossRoom) return MAGENTA + BOLD + "[B]" + RESET;
    if (rooms[idx].gridX == 1 && rooms[idx].gridY == 1) return YELLOW + BOLD + "[R]" + RESET;
    if (rooms[idx].gridY == 0 || (rooms[idx].gridX == 2 && rooms[idx].gridY == 1)) return CYAN + BOLD + "[+]" + RESET;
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
            if (rooms[k].discovered && isConnected(static_cast<int>(k), targetIdx)) return true;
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
            if (x + 1 < W) rowStr += isConnected(rIdx, cellRoom[y][x + 1]) ? "---" : "   ";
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
    cout << YELLOW << trFmt("map_floor_hdr", {to_string(rooms[currentRoomIndex].floor)}) << RESET << endl << endl;
    for (const string& line : renderFloorGrid(rooms, currentRoomIndex)) cout << "  " << line << endl;
    cout << endl << "  " << trFmt("map_legend", {CYAN + "#" + RESET, YELLOW + "T" + RESET, GREEN + "x" + RESET, MAGENTA + "B" + RESET}) << endl;
    cout << "==========================================================================" << endl;
}

void openMapWindow(const vector<Room>& rooms, int currentRoomIndex) {
    int act = 0, clearedCount = 0;
    for (size_t i = 0; i < rooms.size(); i++) if (rooms[i].cleared) clearedCount++;

    while (act != 1) {
        clearScreen();
        string mTitle = tr("map_win_title");
        int mPad = std::max(0, 74 - getVisibleLength(mTitle));
        cout << CYAN << BOLD << "==========================================================================" << endl;
        cout << string(mPad / 2, ' ') << mTitle << endl;
        cout << "==========================================================================" << RESET << endl << endl;

        drawMap(rooms, currentRoomIndex);

        cout << endl << YELLOW << tr("map_stats_hdr") << RESET << endl;
        cout << tr("map_cur_loc") << CYAN << BOLD << rooms[currentRoomIndex].title << RESET << endl;
        cout << trFmt("map_cleared_cnt", {GREEN + to_string(clearedCount), to_string(rooms.size()) + RESET}) << endl << endl;

        cout << YELLOW << tr("map_open_rooms") << RESET << endl;
        for (size_t i = 0; i < rooms.size(); i++) {
            if (!rooms[i].discovered) continue;
            if (static_cast<int>(i) == currentRoomIndex)
                cout << CYAN << BOLD << "  -> [" << i + 1 << "] " << rooms[i].title << tr("map_you_here") << RESET << endl;
            else if (rooms[i].cleared)
                cout << GREEN << "     [" << i + 1 << "] " << rooms[i].title << tr("map_tag_cleared") << RESET << endl;
            else if (rooms[i].isBossRoom)
                cout << MAGENTA << "     [" << i + 1 << "] " << rooms[i].title << tr("map_tag_boss") << RESET << endl;
            else
                cout << "     [" << i + 1 << "] " << rooms[i].title << tr("map_tag_uncleared") << endl;
        }
        cout << endl << trFmt("map_close_prompt", {RED + "1" + RESET});
        act = getSafeInput();
    }
}

int selectTeleportDestination(const vector<Room>& rooms, int currentRoomIndex) {
    vector<int> targets;
    for (size_t i = 0; i < rooms.size(); i++) {
        bool hasBeacon = false;
        for (int f = 0; f < 5; f++)
            if (rooms[i].features[f].type == FeatureType::Altar && rooms[i].features[f].altarMode == 1) { hasBeacon = true; break; }
        if (rooms[i].hasTrader || hasBeacon) targets.push_back(static_cast<int>(i));
    }
    if (targets.empty()) return -1;

    int sel = 0;
    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l";
        string tpTitle = tr("tp_win_title");
        int tpPad = std::max(0, 74 - getVisibleLength(tpTitle));
        cout << MAGENTA << BOLD << "==========================================================================" << endl;
        cout << string(tpPad / 2, ' ') << tpTitle << endl;
        cout << "==========================================================================" << RESET << endl << endl;

        drawMap(rooms, currentRoomIndex);

        cout << endl << CYAN << BOLD << tr("tp_beacons_hdr") << RESET << endl;
        for (size_t i = 0; i < targets.size(); i++) {
            int rIdx = targets[i];
            string tag = rooms[rIdx].hasTrader ? (YELLOW + tr("tp_tag_trader") + RESET) : (MAGENTA + tr("tp_tag_altar") + RESET);
            string cur = (rIdx == currentRoomIndex) ? (CYAN + tr("tp_already_here") + RESET) : "";
            string ptr = (static_cast<int>(i) == sel) ? (CYAN + BOLD + "  ► [" + to_string(rIdx + 1) + "] " + rooms[rIdx].title + RESET)
                                                      : ("    [" + to_string(rIdx + 1) + "] " + rooms[rIdx].title);
            cout << ptr << tag << cur << "\033[K" << endl;
        }
        cout << endl << YELLOW << tr("tp_controls") << RESET << "\033[K" << endl;
        cout << "\033[J" << flush;

        MenuKey k = readMenuKey();
        int n = static_cast<int>(targets.size());
        if (k == MenuKey::Up)   { sel = (sel + n - 1) % n; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % n; continue; }
        if (k == MenuKey::Escape) { cout << "\033[?25h"; return -1; }
        if (k == MenuKey::Enter)  { cout << "\033[?25h"; return targets[sel]; }
    }
}

void drawHealthBar(string label, float currentHp, float maxHp, string barColor) {
    if (currentHp < 0) currentHp = 0;
    int totalBars = 10;
    int filledBars = static_cast<int>((currentHp / maxHp) * totalBars);
    cout << label << ": [" << barColor;
    for (int i = 0; i < totalBars; i++) {
        if (i < filledBars) cout << "#";
        else cout << RESET << "-";
    }
    cout << RESET << "] " << BOLD << currentHp << "/" << maxHp << " HP" << RESET << "\033[K" << endl;
}

void drawEnemy(string enemyName) {
    if (enemyName == "Гоблин" || enemyName == "Goblin") {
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
    } else if (enemyName == "Орк-воин" || enemyName == "Orc Warrior") {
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
    } else if (enemyName == "Темный Властелин (БОСС)" || enemyName == "Dark Lord (BOSS)") {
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
}

void drawRoomScene(const Room& room, int goldSpent) {
    if (room.hasTrader) {
        string t0, t1, t2, t3, stageLabel;
        if (goldSpent < 45) {
            t0 = "        ( )      "; t1 = "  (o)  (   )     "; t2 = " /|T|\\  ***  [ ] "; t3 = "_/___\\_______[_]_";
            stageLabel = CYAN + tr("hub_stage_1") + RESET;
        } else if (goldSpent < 90) {
            t0 = "  .-----------.  "; t1 = tr("hub_shop_sign_2"); t2 = " | (o)    [ ]  | "; t3 = "_|_/|\\____[_]__|_";
            stageLabel = GREEN + tr("hub_stage_2") + RESET;
        } else {
            t0 = "  .==[ $$$ ]==.  "; t1 = tr("hub_shop_sign_3"); t2 = " |[$$] (o) [$$$]|"; t3 = "_|___/T|\\_______|";
            stageLabel = MAGENTA + BOLD + tr("hub_stage_3") + RESET;
        }
        string emptyWall(85, ' '), emptyFloor(85, '_');
        printCentered(CYAN + "//==================================================================================================================\\\\" + RESET);
        printCentered(CYAN + "||     |" + RESET + YELLOW + t0 + RESET + emptyWall + CYAN + "|     ||" + RESET);
        printCentered(CYAN + "||  /  |" + RESET + YELLOW + BOLD + t1 + RESET + emptyWall + CYAN + "|  \\  ||" + RESET);
        printCentered(CYAN + "|| / | |" + RESET + YELLOW + t2 + RESET + emptyWall + CYAN + "| | \\ ||" + RESET);
        printCentered(CYAN + "|| | | |" + RESET + YELLOW + t3 + RESET + CYAN + emptyFloor + "| | | ||" + RESET);
        printCentered(CYAN + "||/________________________________________________________________________________________________________________\\||" + RESET);
        printCentered(stageLabel);
        cout << endl;
    }
}

int getTerminalWidth() {
    struct winsize w;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) return w.ws_col;
    return 80;
}

int getVisibleLength(const string& text) {
    int len = 0;
    bool inEscape = false;
    for (size_t i = 0; i < text.size(); i++) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (inEscape) { if (c == 'm') inEscape = false; }
        else if (c == '\033') inEscape = true;
        else if ((c & 0xC0) != 0x80) len++;
    }
    return len;
}

void printCentered(const string& text) {
    int pad = (getTerminalWidth() - getVisibleLength(text)) / 2;
    if (pad > 0) cout << string(pad, ' ');
    cout << text << "\033[K" << endl;
}

MenuKey readMenuKey() {
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    newt.c_cc[VMIN] = 1; newt.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    unsigned char ch = 0;
    if (read(STDIN_FILENO, &ch, 1) <= 0) { tcsetattr(STDIN_FILENO, TCSANOW, &oldt); return MenuKey::Other; }

    MenuKey result = MenuKey::Other;
    if (ch == '\033') {
        newt.c_cc[VMIN] = 0; newt.c_cc[VTIME] = 1;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
        char c1 = 0, c2 = 0;
        if (read(STDIN_FILENO, &c1, 1) > 0 && read(STDIN_FILENO, &c2, 1) > 0 && c1 == '[') {
            if (c2 == 'A') result = MenuKey::Up;
            else if (c2 == 'B') result = MenuKey::Down;
            else if (c2 == 'C') result = MenuKey::Right;
            else if (c2 == 'D') result = MenuKey::Left;
        } else result = MenuKey::Escape;
    } else if (ch == '\n' || ch == '\r') result = MenuKey::Enter;
    else if (ch == '\t') result = MenuKey::Tab;
    else if (ch == '1') result = MenuKey::Key1;
    else if (ch == '2') result = MenuKey::Key2;
    else if (ch == '3') result = MenuKey::Key3;
    else if (ch == '4') result = MenuKey::Key4;
    else if (ch == '5') result = MenuKey::Key5;
    else if (ch == '6') result = MenuKey::Key6;
    else if (ch == 'i' || ch == 'I') result = MenuKey::KeyI;
    else if (ch == 'm' || ch == 'M') result = MenuKey::KeyM;
    else if (ch == 0xD0 || ch == 0xD1) {
        newt.c_cc[VMIN] = 0; newt.c_cc[VTIME] = 1;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
        unsigned char c2 = 0;
        if (read(STDIN_FILENO, &c2, 1) > 0) {
            if ((ch == 0xD1 && c2 == 0x88) || (ch == 0xD0 && c2 == 0xA8)) result = MenuKey::KeyI;
            else if ((ch == 0xD1 && c2 == 0x8C) || (ch == 0xD0 && c2 == 0xAC)) result = MenuKey::KeyM;
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
}

void drawHubScene(const Hero& player, int selectedSlot) {
    vector<vector<string>> s(6, vector<string>(4, "                 "));
    vector<string> baseColor = { YELLOW, BLUE, RED, MAGENTA, GREEN, CYAN };

       if (player.traderMurderState >= 2) {
        baseColor[0] = RED;
        s[0] = { "                 ", "    . . .        ", "   x  *  x   [ ] ", "__/_______\\__[_]_" };
    } else if (player.goldSpent < 45) s[0] = { "        ( )      ", "  (o)  (   )     ", " /|T|\\  ***  [ ] ", "_/___\\_______[_]_" };
    else if (player.goldSpent < 90) s[0] = { "  .-----------.  ", tr("hub_shop_sign_2"), " | (o)    [ ]  | ", "_|_/|\\____[_]__|_" };
    else s[0] = { "  .==[ $$$ ]==.  ", tr("hub_shop_sign_3"), " |[$$] (o) [$$$]|", "_|___/T|\\_______|" };

    if (player.healerMurderState == 3) { baseColor[1] = RED; s[1] = { "       x x       ", "      [===]      ", "     [=====]     ", "_____[_____]_____" }; }
    else if (player.healerSaved) { baseColor[1] = GREEN; s[1] = { "    *  .+.  *    ", "  (o) [===]      ", " /|+|[=====]     ", "_/_|_[_____]_____" }; }
    else s[1] = { "       . .       ", "      [===]      ", "     [=====]     ", "_____[_____]_____" };

    if (player.blacksmithState == 1 || player.blacksmithState == 2) {
        baseColor[2] = YELLOW;
        s[2] = { "      _____      ", "  (o)| *^* |  _  ", " /|K|| ### | [T] ", "_/_|_|_____|__|_ " };
    } else s[2] = { "      _____      ", "     |     |  _  ", "     | [K] | [T] ", "_____|_____|__|_ " };
    s[3] = { "       /\\        ", "      |  |       ", "      |[M]|      ", "______|__|_______" };
    s[4] = { "     .-----.     ", "     |#|[V]|     ", "     |#|   |     ", "_____|#|___|_____" };
    s[5] = { "                 ", "         .       ", "       .oOo.     ", "______(_____)____" };

    string topBeam = "", row0 = "", row1 = "", row2 = "", row3 = "";
    for (int i = 0; i < 6; i++) {
        topBeam += (i == selectedSlot) ? (CYAN + BOLD + "========▼========" + RESET) : (CYAN + "=================" + RESET);
        string col = (i == selectedSlot) ? (CYAN + BOLD) : baseColor[i];
        row0 += col + s[i][0] + RESET; row1 += col + s[i][1] + RESET;
        row2 += col + s[i][2] + RESET; row3 += col + s[i][3] + RESET;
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
    int sel = 0;
    string pauseNote = CYAN + trFmt("pause_slot_note", {to_string(activeSlot)}) + RESET;
    clearScreen();

    while (true) {
        cout << "\033[H\033[?25l" << endl << endl;
        string pTitle = tr("pause_title");
        int pPad = std::max(0, 54 - getVisibleLength(pTitle));
        printCentered(CYAN + BOLD + "╔══════════════════════════════════════════════════════╗" + RESET);
        printCentered(CYAN + BOLD + "║" + string(pPad / 2, ' ') + pTitle + string(pPad - pPad / 2, ' ') + "║" + RESET);
        printCentered(CYAN + BOLD + "╚══════════════════════════════════════════════════════╝" + RESET);
        cout << endl;

        string o1 = (sel == 0) ? (GREEN + BOLD + "► [ " + tr("pause_opt_1") + " ]" + RESET)  : ("    " + tr("pause_opt_1"));
        string o2 = (sel == 1) ? (CYAN + BOLD + "► [ " + tr("pause_opt_2") + " ]" + RESET)   : ("    " + tr("pause_opt_2"));
        string o3 = (sel == 2) ? (YELLOW + BOLD + "► [ " + tr("pause_opt_3") + " ]" + RESET) : ("    " + tr("pause_opt_3"));
        string o4 = (sel == 3) ? (RED + BOLD + "► [ " + tr("pause_opt_4") + " ]" + RESET)    : ("    " + tr("pause_opt_4"));

        printCentered("┌──────────────────────────────────────────────────────┐");
        printCentered(o1);
        printCentered(o2);
        printCentered(o3);
        printCentered(o4);
        printCentered("└──────────────────────────────────────────────────────┘");
        cout << endl;
        printCentered(pauseNote);
        cout << endl;
        printCentered(YELLOW + tr("pause_controls") + RESET);

        MenuKey k = readMenuKey();
        if (k == MenuKey::Up) { sel = (sel + 3) % 4; continue; }
        if (k == MenuKey::Down) { sel = (sel + 1) % 4; continue; }
        if (k == MenuKey::Escape || k == MenuKey::Key1) { cout << "\033[?25h"; clearScreen(); return 0; }
        if (k == MenuKey::Key2) sel = 1;
        else if (k == MenuKey::Key3) sel = 2;
        else if (k == MenuKey::Key4) sel = 3;
        else if (k != MenuKey::Enter) continue;

        if (sel == 0) { cout << "\033[?25h"; clearScreen(); return 0; }
        else if (sel == 1) {
            saveGame(activeSlot, player, rooms, currentRoom);
            pauseNote = GREEN + BOLD + trFmt("pause_saved_note", {to_string(activeSlot)}) + RESET;
            statusMsg = GREEN + trFmt("pause_saved_status", {to_string(activeSlot)}) + RESET;
        } else if (sel == 2) { saveGame(activeSlot, player, rooms, currentRoom); cout << "\033[?25h"; return 1; }
        else if (sel == 3) { cout << "\033[?25h"; return 1; }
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
                wallArt[i] = { "    .--------.      ", "   /  |    |  \\     ", "  | ==[####]== |    ", "  |   |    |   |    ", "__|___|____|___|____" };
            } else {
                slotColors[i] = YELLOW;
                string arr = f.dirLabel.empty() ? "->" : f.dirLabel;
                if (arr.size() == 1) arr += " ";
                wallArt[i] = { "    .--------.      ", "   /          \\     ", "  |   [ " + arr + " ]   |    ", "  |   |    |   |    ", "__|___|____|___|____" };
            }
        } else if (f.type == FeatureType::Chest) {
            slotColors[i] = f.used ? "" : (f.locked ? RED : YELLOW);
            if (f.used) wallArt[i] = { "                    ", "                    ", "   .-----------.    ", "   \\___________/    ", "____________________" };
            else {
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
        topHeader += (i == selectedSlot) ? (CYAN + BOLD + "======[ " + to_string(i + 1) + " ▼ ]=======" + RESET)
                                         : (CYAN + "=======[ " + to_string(i + 1) + " ]========" + RESET);
    }
    printCentered(CYAN + "//====" + RESET + topHeader + CYAN + "====\\\\" + RESET);
    printCentered(CYAN + "||    |                                                                                                    |    ||" + RESET);

    for (int row = 0; row < 5; row++) {
        string line = "";
        for (int col = 0; col < 5; col++) {
            string cell = wallArt[col][row];
            int vis = getVisibleLength(cell);
            if (vis < 20) cell += string(20 - vis, (row == 4 ? '_' : ' '));
            line += ((col == selectedSlot) ? (CYAN + BOLD) : slotColors[col]) + cell + RESET;
        }
        printCentered(CYAN + "||    |" + RESET + line + CYAN + "|    ||" + RESET);
    }

    auto heroArt = getHeroExplorationArt(player.hClass);
    string hCol = getClassColor(player.hClass);
    int leftOffset = 4 + selectedSlot * 20;
    for (int r = 0; r < 11; r++) {
        string leftWall  = (r < 3) ? (string(2 - r, ' ') + "/" + string(r, ' ')) : "   ";
        string rightWall = (r < 3) ? (string(r, ' ') + "\\" + string(2 - r, ' ')) : "   ";
        int innerWidth = 108, curLeft = leftOffset;
        if (r == 9)  { leftWall = "\\  "; rightWall = "  /"; }
        if (r == 10) { leftWall = " \\_"; rightWall = "_/ "; innerWidth = 106; curLeft = std::max(0, leftOffset - 1); }
        int padR = std::max(0, innerWidth - curLeft - getVisibleLength(heroArt[r]));
        char fillChar = (r == 10) ? '_' : ' ';
        printCentered(CYAN + "||" + leftWall + RESET + string(curLeft, fillChar) + hCol + heroArt[r] + RESET + CYAN + string(padR, fillChar) + rightWall + "||" + RESET);
    }
    printCentered(CYAN + "\\\\==============================================================================================================//" + RESET);
}

void drawCompactMap(const vector<Room>& rooms, int currentRoomIndex) {
    auto boxLine = [](const string& content) {
        int pad = std::max(0, 84 - getVisibleLength(content));
        printCentered(CYAN + "||  " + RESET + content + string(pad, ' ') + CYAN + "||" + RESET);
    };
    for (const string& line : renderFloorGrid(rooms, currentRoomIndex)) boxLine(line);
    boxLine(tr("cmp_map_loc") + CYAN + BOLD + rooms[currentRoomIndex].title + RESET + "  " + trFmt("cmp_map_legend", {CYAN + "#" + RESET, GREEN + "x" + RESET, MAGENTA + "B" + RESET}));
}

void drawHubMap(const vector<Room>& rooms, int currentRoomIndex) {
    cout << endl;
    string hMap = tr("hub_map_title");
    int hmPad = std::max(0, 90 - getVisibleLength(hMap));
    printCentered(CYAN + "//" + string(hmPad / 2, '=') + " " + hMap + " " + string(hmPad - hmPad / 2, '=') + "\\\\" + RESET);
    auto boxLine = [](const string& content) {
        int pad = std::max(0, 86 - getVisibleLength(content));
        printCentered(CYAN + "||  " + RESET + content + string(pad, ' ') + CYAN + "  ||" + RESET);
    };
    for (const string& line : renderFloorGrid(rooms, currentRoomIndex)) boxLine(line);
    boxLine(trFmt("map_legend", {CYAN + "#" + RESET, YELLOW + "T" + RESET, GREEN + "x" + RESET, MAGENTA + "B" + RESET}));
    printCentered(CYAN + "\\\\========================================================================================//" + RESET);
}

vector<string> getEnemyBattleArt(const string& name) {
    if (name == "Гоблин" || name == "Goblin") return {
        "      ,      ,       ", "     /(.-  -.)\\      ", " |\\  \\/      \\/  /|  ",
        " | \\ / =.  .= \\ / |  ", " \\( \\   o\\/o   / )/  ", "  \\_, '-/  \\-' ,_/   ", "    /   \\__/   \\     "
    };
    if (name == "Орк-воин" || name == "Orc Warrior") return {
        "      .---.          ", "     /     \\         ", "    | () () |        ",
        "     \\  ^  /         ", "    .-|||||-.        ", "   /  |===|  \\       ", "  |   |   |   |  /|  "
    };
    if (name == "Скелет-воин" || name == "Skeleton Warrior") return {
        "      .-----.        ", "     / _   _ \\       ", "    | (x) (x) |      ",
        "     \\   ^   /       ", "    .-'-----'-.      ", "   /  | === |  \\ /|  ", "  |   |  |  |   | |  "
    };
    if (name == "Призрак" || name == "Ghost") return {
        "       .---.         ", "      / o o \\        ", "     |   O   |       ",
        "     |  ~~~  |       ", "      \\     /        ", "       )   (         ", "      /  ~  \\        "
    };
    if (name == "Темный алхимик" || name == "Dark Alchemist") return {
        "       _/\\_          ", "      /____\\         ", "     | (o o) |   _   ",
        "      \\  -  /   ( )  ", "    .-'-----'-. |*|  ", "   /  | [X] |  \\|_|  ", "  |   |     |   |    "
    };
    if (name == "Темный Властелин (БОСС)" || name == "Dark Lord (BOSS)") return {
        "   /\\   .---.   /\\   ", "  /  \\ / \\ / \\ /  \\  ", " |      \\ 0 /      | ",
        " |    | 0   0 |    | ", "  \\  / \\(|||)/ \\  /  ", " __\\/___//|\\\\___\\/__ ", "/  /\\  \\     /  /\\  \\"
    };
    return {
        "      |\\   /|        ", "      |=====|        ", "     |[=X=X=]|   /\\  ",
        "      \\  V  /   /  \\ ", "    .-[#####]-. |++| ", "   /  | ### |  \\|__| ", "  |   |  |  |   | || "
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
    string hdr = "[ " + tr("arena_hero") + ": " + BOLD + player.name + " (" + cName + ")" + RESET + " ]";
    string ehdr = "[ " + tr("arena_enemy") + ": " + RED + BOLD + enemy.name + RESET + " ]";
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
        printCentered(CYAN + "||  " + RESET + line + string(std::max(0, 84 - getVisibleLength(line)), ' ') + CYAN + "||" + RESET);
    }

    auto miniBar = [](float cur, float mx, const string& col) {
        int f = std::max(0, std::min(10, (int)((std::max(0.0f, cur) / mx) * 10)));
        return "[" + col + string(f, '#') + RESET + string(10 - f, '-') + "] " + to_string((int)std::max(0.0f, cur)) + "/" + to_string((int)mx);
    };
    string lStat = "HP: " + miniBar(player.hp, player.maxHp, GREEN) + " | " + tr("ap_short") + ": " + CYAN + BOLD + to_string(player.ap) + "/" + to_string(player.maxAp) + RESET;
    if (player.maxMana > 0) lStat += " | MP: " + BLUE + BOLD + to_string(player.mana) + "/" + to_string(player.maxMana) + RESET;
    string rStat = "HP: " + miniBar(enemy.hp, enemy.maxHp, RED);
    int sPad = std::max(2, 82 - getVisibleLength(lStat) - getVisibleLength(rStat));
    printCentered(CYAN + "||  " + RESET + lStat + string(sPad, ' ') + rStat + CYAN + "  ||" + RESET);
    printCentered(CYAN + "||======================================================================================||" + RESET);
}

int showDialog(const string& speakerName, const string& themeColor, const vector<string>& portrait, const vector<string>& speechLines, const vector<string>& options, const string& statusLine) {
    int sel = 0, total = static_cast<int>(options.size());
    if (total == 0) return -1;

    clearScreen();
    while (true) {
        cout << "\033[H\033[?25l";
        printCentered(themeColor + "//===============================================================================\\\\" + RESET);
        string header = "[ " + BOLD + speakerName + RESET + themeColor + " ]";
        int hPad = std::max(0, 81 - getVisibleLength(header));
        printCentered(themeColor + "||" + string(hPad / 2, ' ') + header + string(hPad - hPad / 2, ' ') + "||" + RESET);
        printCentered(themeColor + "||                                                                               ||" + RESET);

        for (const string& pLine : portrait) {
            int pPad = std::max(0, 81 - getVisibleLength(pLine));
            printCentered(themeColor + "||" + RESET + string(pPad / 2, ' ') + themeColor + pLine + RESET + string(pPad - pPad / 2, ' ') + themeColor + "||" + RESET);
        }
        printCentered(themeColor + "||                                                                               ||" + RESET);
        printCentered(themeColor + "||" + RESET + "   +-------------------------------------------------------------------------+   " + themeColor + "||" + RESET);
        for (const string& line : speechLines) {
            int spaces = std::max(0, 71 - getVisibleLength(line));
            printCentered(themeColor + "||" + RESET + "   | " + line + string(spaces, ' ') + " |   " + themeColor + "||" + RESET);
        }
        printCentered(themeColor + "||" + RESET + "   +-------------------------------------------------------------------------+   " + themeColor + "||" + RESET);
        printCentered(themeColor + "||                                                                               ||" + RESET);
        printCentered(themeColor + "\\\\===============================================================================//" + RESET);
        cout << endl;

        int boxWidth = 44;
        for (int i = 0; i < total; i++) boxWidth = std::max(boxWidth, getVisibleLength(to_string(i + 1) + ". " + options[i]) + 12);
        boxWidth = std::min(boxWidth, 82);

        printCentered("┌" + string(boxWidth, '-') + "┐");
        for (int i = 0; i < total; i++) {
            string label = to_string(i + 1) + ". " + options[i];
            string row = (i == sel) ? ("│ " + themeColor + BOLD + "► [ " + label + " ]" + RESET) : ("│     " + label);
            printCentered(row + string(std::max(0, boxWidth - getVisibleLength(row) + 1), ' ') + "│");
        }
        printCentered("└" + string(boxWidth, '-') + "┘");
        if (!statusLine.empty()) { cout << endl; printCentered(statusLine); }
        cout << endl;
        printCentered(YELLOW + trFmt("dlg_controls", {to_string(std::min(9, total))}) + RESET);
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
