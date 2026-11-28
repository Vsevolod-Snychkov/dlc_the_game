#pragma once
#include "Entities.h"
#include <string>
#include <vector>

using namespace std;

// Краткая информация о слоте для меню выбора
struct SaveSlotInfo {
    bool exists = false;
    string heroName;
    HeroClass hClass = HeroClass::Warrior;
    float hp = 0;
    float maxHp = 0;
    float dmg = 0;
    int gold = 0;
    int clearedRooms = 0;
    int totalRooms = 0;
    long long playTimeSeconds = 0;
};


SaveSlotInfo getSlotInfo(int slotIndex);
bool saveGame(int slotIndex, const Hero& player, const vector<Room>& rooms, int currentRoom);
bool loadGame(int slotIndex, Hero& player, vector<Room>& rooms, int& currentRoom);
void deleteSave(int slotIndex);
int selectProfileMenu(Hero& player, vector<Room>& rooms, int& currentRoom, bool& isNewGame);
