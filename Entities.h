#pragma once
#include <string>
#include <vector>

using namespace std;

const string RESET   = "\033[0m";
const string RED     = "\033[31m";
const string GREEN   = "\033[32m";
const string YELLOW  = "\033[33m";
const string BLUE    = "\033[34m";
const string MAGENTA = "\033[35m";
const string CYAN    = "\033[36m";
const string BOLD    = "\033[1m";



enum class HeroClass {
    Warrior     = 1, // Воин: 16 HP, 4 урон, 3 ОД, блок щитом
    Rogue       = 2, // Разбойник: 12 HP, 4 урон, 4 ОД, криты и уклонение
    Mage        = 3, // Маг: 10 HP, 3 урон, 3 ОД, мощные заклинания
    DarkKnight  = 4, // Чёрный рыцарь: двуручник, вампиризм, тёмная магия
    Legionnaire = 5,  // Легионер: гладиус и скутум, дротик, стена щитов
    Marksman    = 6  // Стрелок: дальний бой, меткость и критические выстрелы
};

enum class FeatureType {
    Empty = 0,
    Door = 1,
    Chest = 2,
    Altar = 3,
    Remains = 4,
    Npc = 5
};

struct RoomFeature {
    FeatureType type = FeatureType::Empty;
    int targetRoom = -1;     // Для двери: индекс комнаты перехода
    string dirLabel = "";    // Стрелка направления ("<-", "->", "/\\", "\\/")
    bool locked = false;     // Для сундука: заперт ли на замок
    bool used = false;       // Сундук открыт / останки обысканы / алтарь использован
    int lootType = 0;        // 0=золото, 1=зелье HP, 2=бомбы, 3=снаряжение, 4=переносной алтарь
    int altarMode = 0;       // 0=не настроен, 1=маяк ТП, 2=благословение силы (+урон), 3=источник жизни (лечение)
    int floor = 1; // Номер этажа (1, 2, 3)
    int gridX = 0; // Координата X на сетке (0..8)
    int gridY = 0; // Координата Y на сетке (0..4)

};






struct Hero {
    string name = "Герой";
    HeroClass hClass = HeroClass::Warrior;
    float maxHp = 16;
    float hp = 16;
    float dmg = 4;
    float heal = 10;
    int maxAp = 3;
    int ap = 3;
    int potions = 5;
    int tpScrolls = 0; // Свитки телепортации к торговцу

    int maxMana = 6;
    int mana = 6;
    int manaPotions = 0;
    int manaPotionBuys = 0; // На будущее для квестов


    int gold = 0;
    int goldSpent = 0;

    int potionBuys = 0;
    int armorBuys = 0;
    int weaponBuys = 0;
    int apBuys = 0;           // Счетчик покупок Амулета активности
    bool hasUltimate = false; // Изучен ли классовый ультимативный навык
    bool relicQuestAccepted = false;
    int relicRoomIndex = -1;

    bool galleryDoorBlasted = false;  // Взорвана ли дверь в галерею без помощи торговца
    bool galleryDoorInspected = false;// Изучил ли игрок массивный засов


     // Квест спасения целительницы и верхняя галерея [Q]---[Q]---[Q]
    int tpBuys = 0;
    bool healerQuestAccepted = false;
    bool healerSaved = false;
    bool hasHealSpell = false;
    int galleryStartIndex = -1;
    bool metDeepEnemies = false; // Встречал ли игрок глубоких врагов замка
    long long playTimeSeconds = 0; // Общее время игры на сохранении (в секундах)
    int lockpicks = 0; // Отмычки для запертых замков
    int bombs = 0;     // Бомбы для урона в бою
    int portableAltars = 0; // Переносные алтари (награда от NPC для установки в пустую секцию)
    int stolenGoods = 0;    // Трофеи и ценности с останков врагов для Скупщика [V]
    bool fenceUnlocked = false; // Открыта ли Теневая решётка в лагере

     // Ящик для хранения в лагере торговца
    int stashPotions = 0;
    int stashManaPotions = 0;
    int stashTpScrolls = 0;
    int stashBombs = 0;
    int stashLockpicks = 0;
    int stashStolenGoods = 0;

    // Пассивные умения (0 = пропущено, 1..4 = номер умения)
    int generalPassive = 0;
    int classPassive = 0;
    int baseCrit = 0;       // Базовый шанс крита (%)
    int baseAccuracy = 0;   // Меткость МТК (%)
    int baseDodge = 0;      // Бонус уклонения (%)
    float baseArmor = 0.0f; // Базовая броня / снижение урона (0.10 = 10%)

    // Квестовая ветка Кузнеца [K] и реакция NPC в хабе
    int blacksmithState = 0;         // 0=не встречен, 1=в хабе (+), 2=в хабе (-), 3=убит в данже, 4=убит в хабе
    int blacksmithRoomIndex = -1;    // Комната первой встречи
    int blacksmithRelation = 0;      // +1=помог, -1=не вмешался, 0=нейтрал
    bool blacksmithHammerRelic = false; // Трофей: Молот Кузнеца
    bool blacksmithQuestAccepted = false;
    bool blacksmithQuestDone = false;
    int traderMurderState = 0;       // 0=жив, 1=соврал, 2=сбежал от угроз, 3=убит
    int healerMurderState = 0;       // 0=норма, 1=соврал, 2=запугана, 3=убита
    int fenceMurderState = 0;        // 0=норма, 1=соврал, 2=убит
};



struct Enemy {
    string name;
    float hp;
    float maxHp;
    float dmg;
    int goldReward;
    int dodgeChance = 0; // Шанс уклонения в % (для Призрака/Вампира)

    Enemy(string enemyName = "", float enemyHp = 0, float enemyDmg = 0, int reward = 0, int dodge = 0) {
        name = enemyName;
        hp = enemyHp;
        maxHp = enemyHp;
        dmg = enemyDmg;
        goldReward = reward;
        dodgeChance = dodge;
    }
};

struct Room {
    string title;
    string description;
    bool isBossRoom;
    bool cleared;
    bool hasTrader;
    bool discovered;
    Enemy enemy;
    float armorReward;
    float armsReward;
    vector<int> exits;
    RoomFeature features[5];
    int floor = 1;
    int gridX = 0;
    int gridY = 2;


};
    
