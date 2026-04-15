#pragma once

#include "../core/trie.h"
#include <string>
#include <vector>

// load result structure
struct LoadResult {

    int totalLines; // total lines jo input me read hui
    int wordsLoaded; // valid words jo successfully trie me insert hue
    int skippedLines; // invalid ya ignored lines ka count
    std::vector<std::string> errors; // max 20 error messages store honge
    bool success; // true tabhi jab atleast ek word successfully load ho
};

// validation result structure
struct ValidationResult {

    bool valid; // true agar word validation pass karta hai
    std::string errorMessage; // agar invalid hai to reason yahan store hoga
    std::string normalizedWord; // cleaned version (trim + lowercase)
};

// loader class => parsing + validation + trie insertion handle karta hai
class Loader {

public:

    explicit Loader(Trie& trie); // existing trie ka reference use ho raha hai, copy nahi ban rahi

    LoadResult loadFromString(const std::string& fileContent); // string ko process karke valid words trie me insert karega aur stats return karega

    ValidationResult validateWord(const std::string& word) const; // word ko normalize + validate karke result return karega

    std::string loadResultToJSON(const LoadResult& result) const; // LoadResult ko JSON string me convert karega (frontend ke liye)

private:

    Trie& trie; // shared trie ka reference, ownership nahi le rahe sirf use kar rahe hain

    bool parseLine(
        const std::string& line,
        std::string& outWord,
        int& outFrequency,
        std::string& outError
    ); // ek line ko parse karke word aur frequency extract karega

    std::string normalize(const std::string& input) const; // input string ko trim + lowercase karega

    bool isValidWord(const std::string& word, std::string& error) const; // word ko rules ke according validate karega aur error set karega
};