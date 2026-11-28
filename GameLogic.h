#pragma once
#include "Entities.h"
#include <vector>

int openInventory(Hero& player, const vector<Room>& rooms, int currentRoomIndex, bool inBattle);
void openTrader(Hero& player);  
bool startBattle(const vector<Room>& rooms, int currentRoomIndex, Hero& player, Enemy enemy);
void chooseReward(Hero& player, float armorBonus, float armsBonus);
Enemy createAmbushEnemy(int roomIndex, const Room& room);
