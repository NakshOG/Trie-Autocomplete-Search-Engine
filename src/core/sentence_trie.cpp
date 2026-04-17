#include "sentence_trie.h"

#include <algorithm>
#include <sstream>

namespace {
bool startsWith(const std::string& word, const std::string& prefix) {
    if (word.size() < prefix.size()) {
        return false;
    }
    return word.compare(0, prefix.size(), prefix) == 0;
}
}  // namespace

SentenceTrie::SentenceTrie() : root(new SentenceTrieNode()) {} // root initialise

SentenceTrie::~SentenceTrie() {
    clear(); // pehle subtree clear kro
    delete root;
}

std::vector<std::string> SentenceTrie::tokenize(const std::string& sentence) const {
    std::vector<std::string> words;
    std::istringstream stream(sentence);
    std::string word;

    while (stream >> word) { // space based tokens nikalte jao
        words.push_back(word);
    }

    return words;
}

void SentenceTrie::insert(const std::string& sentence, int frequency) {
    if (sentence.empty()) {
        return;
    }

    const std::vector<std::string> words = tokenize(sentence); // sentence ko word path me convert
    if (words.empty()) {
        return;
    }

    SentenceTrieNode* current = root; // root se traversal start
    for (const std::string& word : words) {
        auto it = current->children.find(word);
        if (it == current->children.end()) {
            current->children[word] = new SentenceTrieNode(); // missing branch create kro
        }
        current = current->children[word];
    }

    current->isEndOfSentence = true; // terminal mark
    current->fullSentence = sentence; // final sentence store
    current->frequency = std::max(current->frequency, frequency); // max frequency retain
}

SentenceTrieNode* SentenceTrie::getNode(const std::vector<std::string>& words) const {
    SentenceTrieNode* current = root;

    for (const std::string& word : words) { // path follow karke node dhundo
        auto it = current->children.find(word);
        if (it == current->children.end()) {
            return nullptr;
        }
        current = it->second;
    }

    return current;
}

void SentenceTrie::collectSentences(
    const SentenceTrieNode* node,
    std::vector<std::pair<std::string, int>>& results
) const {
    if (node == nullptr) {
        return;
    }

    if (node->isEndOfSentence) { // valid sentence mila to push kro
        results.push_back({node->fullSentence, node->frequency});
    }

    for (const auto& [word, child] : node->children) { // dfs se subtree traverse
        (void)word;
        collectSentences(child, results);
    }
}

std::vector<std::pair<std::string, int>> SentenceTrie::getSentenceSuggestions(
    const std::vector<std::string>& typedWords,
    const std::string& partialWord
) const {
    std::vector<std::pair<std::string, int>> results;

    SentenceTrieNode* currentNode = getNode(typedWords); // completed words ka exact node lo
    if (currentNode == nullptr) {
        return results;
    }

    if (partialWord.empty()) {
        collectSentences(currentNode, results); // agar partial nahi hai to subtree ka sab de do
        return results;
    }

    for (const auto& [word, child] : currentNode->children) { // partial se match hone wale next words pick kro
        if (startsWith(word, partialWord)) {
            collectSentences(child, results);
        }
    }

    return results;
}

void SentenceTrie::updateFrequency(const std::string& sentence, int delta) {
    const std::vector<std::string> words = tokenize(sentence); // selected sentence ka path banao
    SentenceTrieNode* node = getNode(words);

    if (node != nullptr && node->isEndOfSentence) { // sentence mila to frequency badhao
        node->frequency += delta;
    }
}

void SentenceTrie::clearHelper(SentenceTrieNode* node) {
    for (auto& [word, child] : node->children) { // post-order delete for safe cleanup
        (void)word;
        clearHelper(child);
        delete child;
    }

    node->children.clear();
    node->isEndOfSentence = false;
    node->frequency = 0;
    node->fullSentence.clear();
}

void SentenceTrie::clear() {
    clearHelper(root); // poora trie reset
}

bool SentenceTrie::isEmpty() const {
    return root->children.empty(); // root pe koi branch nahi to empty
}
