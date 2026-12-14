#pragma once
#include <string>
#include <vector>

using namespace std;

enum class Language {
    RU = 0,
    EN = 1
};

void initLocalization();
void setLanguage(Language lang);
Language getLanguage();
void toggleLanguage();

string tr(const string& key);
string trFmt(const string& key, const vector<string>& args);
