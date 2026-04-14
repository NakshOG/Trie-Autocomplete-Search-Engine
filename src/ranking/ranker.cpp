// ranker class code

#include "ranker.h"
#include <algorithm>
#include <sstream>

//constructor
Ranker::Ranker(Trie& trie) : trie(trie) {
}

bool Ranker::compareSuggestions(const Suggestion& a, const Suggestion& b) {
    if (a.frequency != b.frequency) return a.frequency > b.frequency; // freq check descending
    return a.word < b.word; // alpha check ascending
}

vector<Suggestion> Ranker::getSuggestions(const string& prefix) const {
    vector<Suggestion> suggestions;
    if (prefix.empty()) return suggestions; // empty m directly return

    for (char ch : prefix) {
        if (ch < 'a' || ch > 'z') return suggestions; // bas lowercase allowed
    }

    auto rawResults = trie.getWordsWithPrefix(prefix); // trie se saare related words mangwalo
    if (rawResults.empty()) return suggestions; // if list empty
    
    suggestions.reserve(rawResults.size()); // list ke liye memory set taaki fast ban sake
    for (auto& pair : rawResults) {
        Suggestion s;
        s.word = pair.first;
        s.frequency = pair.second;
        suggestions.push_back(s);
    }
    
    sort(suggestions.begin(), suggestions.end(), compareSuggestions); // custom req pe sorting chalao

    if (suggestions.size() > 5) {
        suggestions.resize(5); // top 5 rakho bas
    }
    return suggestions;
}

void Ranker::onWordSelected(const string& word) {
    if (!word.empty()) trie.updateFrequency(word, 1); // click pe +1 krrhe frequency mein trie class m function se 
}

string Ranker::toJSON(const vector<Suggestion>& suggestions) const {
    ostringstream json; // frontend vector nahi samajhta isliye usko manual string banake bhejte h 
    json << "[";
    for (size_t i = 0; i < suggestions.size(); ++i) {
        json << "{";
        json << "\"word\":\"" << suggestions[i].word << "\",";
        json << "\"frequency\":" << suggestions[i].frequency;
        json << "}";
        if (i < suggestions.size() - 1) json << ","; // brackets comma wgrh manual theek rkhe json read krne k lie 
    }
    json << "]";
    return json.str();
}