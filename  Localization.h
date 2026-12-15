#pragma once
#include <string>
#include <vector>

using namespace std;

enum class Language {
    RU = 0,
    EN = 1
};

// Инициализация, смена и сохранение языка (в settings.txt)
void initLocalization();
void setLanguage(Language lang);
Language getLanguage();
void toggleLanguage();

// Получение перевода по ключу (например, tr("menu_play"))
string tr(const string& key);

// Перевод с подстановкой параметров {0}, {1}, ...
string trFmt(const string& key, const vector<string>& args);
