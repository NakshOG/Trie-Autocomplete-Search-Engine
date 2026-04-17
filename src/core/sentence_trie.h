// sentence trie datastructure header file
#pragma once

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct SentenceTrieNode {
    std::unordered_map<std::string, SentenceTrieNode*> children; // key next word hai aur value next node pointer

    bool isEndOfSentence; // sentence complete yahin hota hai
    int frequency; // sentence kitni baar select/loaded hua
    std::string fullSentence; // final display ke liye original sentence

    SentenceTrieNode() : isEndOfSentence(false), frequency(0) {} // default state reset
};

class SentenceTrie {
public:
    SentenceTrie(); // constructor
    ~SentenceTrie(); // destructor

    void insert(const std::string& sentence, int frequency = 1); // sentence insert karta with frequency

    std::vector<std::pair<std::string, int>> getSentenceSuggestions(
        const std::vector<std::string>& typedWords,
        const std::string& partialWord
    ) const; // typed words + partial word se matching sentences deta

    void updateFrequency(const std::string& sentence, int delta = 1); // existing sentence ki frequency bump

    void clear(); // poora trie clear
    bool isEmpty() const; // check trie empty hai ya nahi

private:
    SentenceTrieNode* root; // root node

    std::vector<std::string> tokenize(const std::string& sentence) const; // sentence ko words me todta hai

    void collectSentences(
        const SentenceTrieNode* node,
        std::vector<std::pair<std::string, int>>& results
    ) const; // dfs se subtree ke sentences collect karta

    SentenceTrieNode* getNode(const std::vector<std::string>& words) const; // given words ke path ka end node nikalta

    void clearHelper(SentenceTrieNode* node); // recursive memory cleanup helper
};
