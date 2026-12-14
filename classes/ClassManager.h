#pragma once
#include "../Entities.h"
#include <string>
#include <vector>

using namespace std;

// Карточка умения для боевого интерфейса
struct SkillCard {
    string name, desc, tag, color;
    int code;
    vector<string> art;
};

// Временные боевые эффекты (живут только в течение одного боя)
struct BattleContext {
    float shieldReduction = 0.0f; // 0.6f = -60% урона, 0.5f = -50% урона
    int tempDodgeBonus = 0;       // Бонус уклонения на 1 ход (+20% от дротика)
    bool dartUsed = false;        // Использован ли дротик Легионера за бой
    float dmgBuffMult = 1.0f;     // Множитель урона (+10% за каждый Тёмный клинок)
    int critChance = 0;           // Шанс крита в % (+5% за каждый Тёмный клинок)
};

// Метаданные и инициализация классов
string getClassName(HeroClass hClass);
string getClassColor(HeroClass hClass);
string getClassRelicName(HeroClass hClass);
bool classUsesMana(HeroClass hClass);
void chooseHeroClass(Hero& player);
vector<string> getHeroBattleArt(HeroClass hClass, int animState = 0);
vector<string> getHeroExplorationArt(HeroClass hClass);


// Боевая логика классов
vector<SkillCard> getClassSkillCards(const Hero& player, const BattleContext& ctx);
bool executeClassSkill(Hero& player, Enemy& enemy, BattleContext& ctx, int skillCode, string& battleLog, string& popupText);
int getHeroTotalDodge(const Hero& player, const BattleContext& ctx);
void onHeroTurnEnd(Hero& player, BattleContext& ctx);

// Пассивные умения
void chooseHeroPassives(Hero& player);
string getGeneralPassiveName(int id);
string getGeneralPassiveDesc(int id);
string getClassPassiveName(HeroClass hClass, int id);
string getClassPassiveDesc(HeroClass hClass, int id);


