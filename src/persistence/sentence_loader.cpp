#include "sentence_loader.h"

#include <algorithm>
#include <cctype>
#include <sstream>

SentenceLoader::SentenceLoader(SentenceTrie& trie) : trie(trie) {} // constructor

std::string SentenceLoader::normalize(const std::string& input) const {
    std::string result = input;

    const size_t start = result.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return "";
    }
    result = result.substr(start);

    const size_t end = result.find_last_not_of(" \t\r\n");
    result = result.substr(0, end + 1);

    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char ch) { // case-insensitive handling ke liye lowercase
        return static_cast<char>(std::tolower(ch));
    });

    return result;
}

bool SentenceLoader::isValidSentence(const std::string& sentence, std::string& error) const {
    if (sentence.empty()) {
        error = "Sentence cannot be empty";
        return false;
    }

    std::istringstream stream(sentence);
    std::string word;
    int wordCount = 0;

    while (stream >> word) { // sentence ko word by word validate karo
        ++wordCount;

        if (wordCount > 20) {
            const std::string preview = sentence.size() > 30 ? sentence.substr(0, 30) + "..." : sentence;
            error = "Sentence exceeds 20-word limit: '" + preview + "'";
            return false;
        }

        for (char ch : word) { // only lowercase alphabets allowed
            if (ch < 'a' || ch > 'z') {
                error = "Word '" + word + "' in sentence contains invalid character '" + std::string(1, ch) + "'";
                return false;
            }
        }
    }

    if (wordCount < 2) {
        error = "Sentence '" + sentence + "' has only 1 word - add it to the word dataset instead";
        return false;
    }

    return true;
}

bool SentenceLoader::parseLine(
    const std::string& line,
    std::string& outSentence,
    int& outFrequency,
    std::string& outError
) const {
    if (!line.empty() && line[0] == '#') {
        return false; // comment lines ignore
    }

    const std::string normalized = normalize(line);
    if (normalized.empty()) {
        return false;
    }

    const size_t commaPos = normalized.find(',');

    std::string sentencePart;
    std::string frequencyPart;

    if (commaPos == std::string::npos) { // frequency missing ho to default 1
        sentencePart = normalized;
        frequencyPart.clear();
    } else {
        sentencePart = normalize(normalized.substr(0, commaPos));
        frequencyPart = normalize(normalized.substr(commaPos + 1));
    }

    std::string sentenceError;
    if (!isValidSentence(sentencePart, sentenceError)) { // sentence rule check fail
        outError = sentenceError;
        return false;
    }

    int frequency = 1;

    if (!frequencyPart.empty()) { // optional frequency diya ho to parse karo
        const bool isNumber = std::all_of(
            frequencyPart.begin(),
            frequencyPart.end(),
            [](unsigned char ch) { return std::isdigit(ch) != 0; }
        );

        if (!isNumber) {
            outError = "Invalid frequency";
            return false;
        }

        try {
            frequency = std::stoi(frequencyPart);
        } catch (...) {
            outError = "Frequency out of range";
            return false;
        }

        if (frequency <= 0) {
            outError = "Frequency must be positive";
            return false;
        }

        if (frequency > 1000000) {
            outError = "Frequency too large";
            return false;
        }
    }

    outSentence = sentencePart;
    outFrequency = frequency;
    return true;
}

SentenceLoadResult SentenceLoader::loadFromString(const std::string& fileContent) {
    SentenceLoadResult result;
    result.totalLines = 0;
    result.sentencesLoaded = 0;
    result.skippedLines = 0;
    result.success = false;

    trie.clear(); // fresh dataset load ke liye purana data hatao

    std::istringstream stream(fileContent);
    std::string line;
    constexpr int kMaxErrorsShown = 20;

    while (std::getline(stream, line)) {
        ++result.totalLines;

        const std::string trimmed = normalize(line);
        if (trimmed.empty() || trimmed[0] == '#') { // blank/comment lines skip
            continue;
        }

        std::string sentence;
        int frequency = 1;
        std::string error;

        if (parseLine(line, sentence, frequency, error)) {
            trie.insert(sentence, frequency);
            ++result.sentencesLoaded;
        } else {
            ++result.skippedLines;
            if (static_cast<int>(result.errors.size()) < kMaxErrorsShown) {
                result.errors.push_back("Line " + std::to_string(result.totalLines) + ": " + error); // capped error list maintain
            }
        }
    }

    result.success = result.sentencesLoaded > 0; // at least ek valid sentence hona chahiye
    return result;
}

std::string SentenceLoader::loadResultToJSON(const SentenceLoadResult& result) const {
    std::ostringstream json;

    json << "{";
    json << "\"success\":" << (result.success ? "true" : "false") << ",";
    json << "\"totalLines\":" << result.totalLines << ",";
    json << "\"sentencesLoaded\":" << result.sentencesLoaded << ",";
    json << "\"skippedLines\":" << result.skippedLines << ",";
    json << "\"errors\":[";

    for (size_t i = 0; i < result.errors.size(); ++i) {
        json << "\"" << result.errors[i] << "\"";
        if (i + 1 < result.errors.size()) {
            json << ",";
        }
    }

    json << "]";
    json << "}";

    return json.str(); // frontend ko compact json payload
}
