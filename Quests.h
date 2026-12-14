#pragma once
#include "Entities.h"
#include <vector>
#include <string>

// Главное меню взаимодействия с торговцем (Торговать / Говорить / Уйти)
void interactWithTrader(Hero& player, vector<Room>& rooms);

// Диалоги с торговцем по квестам
void talkToTraderQuest(Hero& player, vector<Room>& rooms);
void talkToTraderHealerQuest(Hero& player, vector<Room>& rooms);

// События квестовых комнат (вызываются при входе в зачищенную особую комнату)
void handleHealerRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player);
void checkRelicRoomEvent(const vector<Room>& rooms, int currentRoom, Hero& player, string& roomMessage);

// Взаимодействие со Скупщиком скраденного у Теневой решётки [V]
void interactWithFence(Hero& player);
