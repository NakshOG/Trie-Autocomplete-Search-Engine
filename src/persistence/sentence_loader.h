// sentence loader header file
#pragma once

#include "../core/sentence_trie.h"

#include <string>
#include <vector>

struct SentenceLoadResult {
    int totalLines; // file ki total read lines
    int sentencesLoaded; // kitni valid sentences insert hui
    int skippedLines; // invalid/comment lines count
    std::vector<std::string> errors; // parse errors collect
    bool success; // load overall successful ya nahi
};

class SentenceLoader {
public:
    explicit SentenceLoader(SentenceTrie& trie); // shared sentence trie ka reference leta

    SentenceLoadResult loadFromString(const std::string& fileContent); // raw text parse karke trie me load

    std::string loadResultToJSON(const SentenceLoadResult& result) const; // result ko frontend friendly json string banao

private:
    SentenceTrie& trie; // copy nahi direct shared trie update

    bool parseLine(
        const std::string& line,
        std::string& outSentence,
        int& outFrequency,
        std::string& outError
    ) const; // single line ko sentence + frequency me todta

    std::string normalize(const std::string& input) const; // trim + lowercase helper

    bool isValidSentence(const std::string& sentence, std::string& error) const; // business rules ke hisaab se validate
};
