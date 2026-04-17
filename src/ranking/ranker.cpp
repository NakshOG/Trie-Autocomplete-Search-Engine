// ranker class code

#include "ranker.h"
#include <algorithm>
#include <sstream>

//constructor
Ranker::Ranker(Trie& wordTrie, SentenceTrie& sentenceTrie)
    : wordTrie(wordTrie), sentenceTrie(sentenceTrie) { // dono data sources ko shared reference se bind karo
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

    auto rawResults = wordTrie.getWordsWithPrefix(prefix); // trie se saare related words mangwalo
    if (rawResults.empty()) return suggestions; // if list empty
    
    suggestions.reserve(rawResults.size()); // list ke liye memory set taaki fast ban sake
    for (auto& pair : rawResults) {
        Suggestion s;
        s.word = pair.first;
        s.frequency = pair.second;
        s.isSentence = false; // yeh plain word suggestion hai
        suggestions.push_back(s);
    }
    
    sort(suggestions.begin(), suggestions.end(), compareSuggestions); // custom req pe sorting chalao

    if (suggestions.size() > 5) {
        suggestions.resize(5); // top 5 rakho bas
    }
    return suggestions;
}

void Ranker::parseUserInput(
    const string& userInput,
    vector<string>& completedWords,
    string& partialWord
) const {
    completedWords.clear();
    partialWord = "";

    istringstream stream(userInput);
    string token;
    vector<string> tokens;

    while (stream >> token) { // extra spaces ignore hoke clean tokens milenge
        tokens.push_back(token);
    }

    if (tokens.empty()) {
        return;
    }

    const bool endsWithSpace = (!userInput.empty() && userInput.back() == ' '); // trailing space ka matlab current word complete

    if (endsWithSpace) {
        completedWords = tokens;
        partialWord = "";
        return;
    }

    completedWords = vector<string>(tokens.begin(), tokens.end() - 1);
    partialWord = tokens.back();
}

vector<Suggestion> Ranker::getCombinedSuggestions(const string& userInput) const {
    vector<Suggestion> finalSuggestions;

    vector<string> completedWords;
    string partialWord;
    parseUserInput(userInput, completedWords, partialWord);

    if (completedWords.empty() && partialWord.empty()) {
        return finalSuggestions;
    }

    auto rawSentences = sentenceTrie.getSentenceSuggestions(completedWords, partialWord); // sentence trie se context-based matches

    vector<Suggestion> sentenceSuggestions;
    sentenceSuggestions.reserve(rawSentences.size());
    for (auto& pair : rawSentences) {
        Suggestion s;
        s.word = pair.first;
        s.frequency = pair.second;
        s.isSentence = true; // ui ko batane ke liye flag
        sentenceSuggestions.push_back(s);
    }

    sort(sentenceSuggestions.begin(), sentenceSuggestions.end(), compareSuggestions);

    if (sentenceSuggestions.size() > 5) {
        sentenceSuggestions.resize(5);
    }

    finalSuggestions = sentenceSuggestions; // sentence results ko priority do

    const int remainingSlots = 5 - static_cast<int>(finalSuggestions.size()); // bachi hui slots words se fill hongi
    if (remainingSlots <= 0) {
        return finalSuggestions;
    }

    string wordPrefix;
    if (!partialWord.empty()) {
        wordPrefix = partialWord;
    } else if (!completedWords.empty()) {
        wordPrefix = completedWords.back();
    }

    if (wordPrefix.empty()) {
        return finalSuggestions;
    }

    auto rawWords = wordTrie.getWordsWithPrefix(wordPrefix); // fallback word suggestions
    vector<Suggestion> wordSuggestions;
    wordSuggestions.reserve(rawWords.size());

    for (auto& pair : rawWords) {
        Suggestion s;
        s.word = pair.first;
        s.frequency = pair.second;
        s.isSentence = false; // yeh normal word entry hai
        wordSuggestions.push_back(s);
    }

    sort(wordSuggestions.begin(), wordSuggestions.end(), compareSuggestions);

    int added = 0;
    for (const auto& suggestion : wordSuggestions) {
        if (added >= remainingSlots) {
            break;
        }
        finalSuggestions.push_back(suggestion); // remaining slots me append karo
        ++added;
    }

    return finalSuggestions;
}

void Ranker::onWordSelected(const string& word) {
    if (!word.empty()) wordTrie.updateFrequency(word, 1); // click pe +1 krrhe frequency mein trie class m function se 
}

void Ranker::onSentenceSelected(const string& sentence) {
    if (!sentence.empty()) sentenceTrie.updateFrequency(sentence, 1); // selected sentence ki popularity badhao
}

string Ranker::toJSON(const vector<Suggestion>& suggestions) const {
    ostringstream json; // frontend vector nahi samajhta isliye usko manual string banake bhejte h 
    json << "[";
    for (size_t i = 0; i < suggestions.size(); ++i) {
        json << "{";
        json << "\"word\":\"" << suggestions[i].word << "\",";
        json << "\"frequency\":" << suggestions[i].frequency << ",";
        json << "\"isSentence\":" << (suggestions[i].isSentence ? "true" : "false"); // frontend ko type info do
        json << "}";
        if (i < suggestions.size() - 1) json << ","; // brackets comma wgrh manual theek rkhe json read krne k lie 
    }
    json << "]";
    return json.str();
}