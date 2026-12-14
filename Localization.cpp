#include "Localization.h"
#include <fstream>
#include <unordered_map>

using namespace std;

static Language currentLang = Language::RU;
static unordered_map<string, string> dict;

static string getLangFilePath(Language lang) {
    return (lang == Language::RU) ? "lang/ru.txt" : "lang/en.txt";
}

static void loadDictionary(Language lang) {
    dict.clear();
    ifstream file(getLangFilePath(lang));
    if (!file.is_open()) return;

    string line;
    while (getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;

        size_t eq = line.find('=');
        if (eq == string::npos) continue;

        string key = line.substr(0, eq);
        string val = line.substr(eq + 1);
        dict[key] = val;
    }
}

void saveLanguageSetting() {
    ofstream file("settings.txt");
    if (file.is_open()) {
        file << (currentLang == Language::RU ? "RU" : "EN") << "\n";
    }
}

void initLocalization() {
    ifstream file("settings.txt");
    string code;
    if (file.is_open() && getline(file, code)) {
        if (!code.empty() && code.back() == '\r') code.pop_back();
        currentLang = (code == "EN") ? Language::EN : Language::RU;
    } else {
        currentLang = Language::RU;
    }
    loadDictionary(currentLang);
}

void setLanguage(Language lang) {
    currentLang = lang;
    loadDictionary(currentLang);
    saveLanguageSetting();
}

Language getLanguage() {
    return currentLang;
}

void toggleLanguage() {
    setLanguage(currentLang == Language::RU ? Language::EN : Language::RU);
}

string tr(const string& key) {
    auto it = dict.find(key);
    if (it != dict.end()) return it->second;
    return "[" + key + "]"; // Если ключ забыли добавить — сразу будет видно в игре
}

string trFmt(const string& key, const vector<string>& args) {
    string res = tr(key);
    for (size_t i = 0; i < args.size(); i++) {
        string placeholder = "{" + to_string(i) + "}";
        size_t pos = 0;
        while ((pos = res.find(placeholder, pos)) != string::npos) {
            res.replace(pos, placeholder.size(), args[i]);
            pos += args[i].size();
        }
    }
    return res;
}
