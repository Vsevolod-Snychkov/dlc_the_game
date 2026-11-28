#pragma once
#include "Entities.h"
#include <string>
#include <vector>

using namespace std;

void clearScreen();
int getSafeInput();
void drawMap(const vector<Room>& rooms, int currentRoomIndex);
void openMapWindow(const vector<Room>& rooms, int currentRoomIndex);
int selectTeleportDestination(const vector<Room>& rooms, int currentRoomIndex);
void drawHealthBar(string label, float currentHp, float maxHp, string barColor);
void drawEnemy(string enemyName);
void drawRoomScene(const Room& room, int goldSpent);

int getTerminalWidth();
int getVisibleLength(const string& text);
void printCentered(const string& text);

enum class MenuKey {
    Up,
    Down,
    Left,
    Right,
    Enter,
    Escape,
    Tab,
    Key1,
    Key2,
    Key3,
    Key4,
    Key5,
    Key6,
    KeyI,
    KeyM,
    Other
};

MenuKey readMenuKey();
void drawHubScene(const Hero& player, int selectedSlot);
int openPauseMenu(Hero& player, const vector<Room>& rooms, int currentRoom, int activeSlot, string& statusMsg);
void drawExplorableRoomScene(const Room& room, const Hero& player, int selectedSlot);
void drawBattleArena(const Hero& player, const Enemy& enemy, int animState = 0, const string& popupText = "");
void drawCompactMap(const vector<Room>& rooms, int currentRoomIndex);



