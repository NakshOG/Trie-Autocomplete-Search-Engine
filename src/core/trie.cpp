#include "../persistence/loader.h"
#include <sstream>
#include <algorithm>
#include <cctype>

// constructor
Loader::Loader(Trie& trie) : trie(trie) {} // existing trie ka reference le rahe hain taaki same data structure reuse ho, naya create nahi karna

// normalize function → input string ko trim + lowercase karta hai
std::string Loader::normalize(const std::string& input) const {
    std::string result = input; // original input ki copy bana rahe hain taaki usko directly modify na karein

    size_t start = result.find_first_not_of(" \t\r\n"); // first non-whitespace character ka index find kar rahe hain
    if (start == std::string::npos) {
        return ""; // agar pura string whitespace hai to directly empty return kar dete hain
    }

    result = result.substr(start); // starting ke saare whitespace remove kar diye

    size_t end = result.find_last_not_of(" \t\r\n"); // last non-whitespace character ka index find kar rahe hain
    result = result.substr(0, end + 1); // ending ke baad ka extra whitespace hata diya

    std::transform(
        result.begin(),
        result.end(),
        result.begin(),
        [](unsigned char c) {
            return std::tolower(c);
        }
    ); // har character ko lowercase me convert kar rahe hain for uniformity

    return result; // final cleaned aur normalized string return
}

// word validation function
bool Loader::isValidWord(const std::string& word, std::string& error) const {

    if (word.empty()) {
        error = "Word cannot be empty"; // empty word ka koi use nahi isliye invalid mark kar dete hain
        return false;
    }

    if (word.length() > 50) {
        error = "Word too long"; // constraint ke hisaab se max length 50 rakhi hai
        return false;
    }

    for (char ch : word) { // har character individually validate kar rahe hain
        if (ch < 'a' || ch > 'z') {
            error = "Invalid character"; // sirf lowercase alphabets allow hain
            return false;
        }
    }

    return true; // agar saari checks pass ho gayi to word valid hai
}

// ek line ko parse karne ke liye
bool Loader::parseLine(
    const std::string& line,
    std::string& outWord,
    int& outFrequency,
    std::string& outError
) {

    if (!line.empty() && line[0] == '#') {
        return false; // agar line '#' se start ho rahi hai to usko comment maan ke ignore kar dete hain
    }

    std::string normalized = normalize(line); // line ko trim aur lowercase kar rahe hain taaki consistent parsing ho

    if (normalized.empty()) {
        return false; // blank line skip
    }

    size_t commaPos = normalized.find(','); // comma ka position find karte hain taaki word aur frequency separate kar sakein

    std::string wordPart;
    std::string freqPart;

    if (commaPos == std::string::npos) {
        wordPart = normalized; // pura word hi hai
        freqPart = "";         // default frequency case
    } else {
        wordPart = normalize(
            normalized.substr(0, commaPos)
        ); // comma ke left wala part word hai

        freqPart = normalize(
            normalized.substr(commaPos + 1)
        ); // comma ke right wala part frequency hai
    }

    std::string wordError;

    if (!isValidWord(wordPart, wordError)) {
        outError = wordError; // agar word invalid hai to error assign karo
        return false;
    }

    int frequency = 1; // default frequency 1

    if (!freqPart.empty()) {

        bool isNumber = std::all_of(
            freqPart.begin(),
            freqPart.end(),
            ::isdigit
        ); // check kar rahe hain ki freqPart me sirf digits hi hain ya nahi

        if (!isNumber) {
            outError = "Invalid frequency"; // agar digits nahi hain
            return false;
        }

        try {
            frequency = std::stoi(freqPart); // string ko integer me convert karne ki koshish
        } catch (...) {
            outError = "Out of range"; // conversion fail
            return false;
        }

        if (frequency <= 0) {
            outError = "Must be positive"; // frequency positive honi chahiye
            return false;
        }

        if (frequency > 1000000) {
            outError = "Too large"; // upper limit cross nahi karni chahiye
            return false;
        }
    }

    outWord = wordPart;       // validated word assign
    outFrequency = frequency; // validated frequency assign

    return true; // parsing successfully complete ho gayi
}

// string se data load karna
LoadResult Loader::loadFromString(const std::string& fileContent) {

    LoadResult result;
    result.totalLines = 0;   // total lines processed count
    result.wordsLoaded = 0;  // successfully inserted words count
    result.skippedLines = 0; // invalid ya skipped lines count
    result.success = false;  // initial state false

    trie.clear(); // purana data clear kar rahe hain taaki fresh load ho

    std::istringstream stream(fileContent);
    std::string line;

    const int MAX_ERRORS_SHOWN = 20; // maximum 20 errors hi store karenge

    while (std::getline(stream, line)) {

        result.totalLines++; // line counter increment

        std::string trimmed = normalize(line);

        if (trimmed.empty() || trimmed[0] == '#') {
            continue; // blank ya comment skip
        }

        std::string word;
        int frequency;
        std::string error;

        if (parseLine(line, word, frequency, error)) {

            trie.insert(word, frequency); // valid word insert
            result.wordsLoaded++;

        } else {

            result.skippedLines++;

            if ((int)result.errors.size() < MAX_ERRORS_SHOWN) {
                result.errors.push_back(
                    "Line " + std::to_string(result.totalLines) + ": " + error
                ); // limited errors store kar rahe hain
            }
        }
    }

    result.success = (result.wordsLoaded > 0); // success tabhi jab atleast ek word load ho

    return result;
}

// single word validation API
ValidationResult Loader::validateWord(const std::string& word) const {

    ValidationResult result;

    result.normalizedWord = normalize(word); // consistent validation ke liye normalize

    std::string error; // validation ke time agar koi issue aaye to uska message store hoga

    if (isValidWord(result.normalizedWord, error)) {
        result.valid = true;           // word valid hai to flag true set
        result.errorMessage = "";      // koi error nahi hai to empty message
    } else {
        result.valid = false;          // word invalid hai to flag false
        result.errorMessage = error;   // jo exact validation error mila hai wo store karte hain
    }

    return result; // final validation result return
}

// JSON conversion
std::string Loader::loadResultToJSON(const LoadResult& result) const {

    std::ostringstream json; // JSON string build karne ke liye stream use kar rahe hain

    json << "{"; // JSON object start

    json << "\"success\":" << (result.success ? "true" : "false") << ","; // overall success status
    json << "\"totalLines\":" << result.totalLines << ","; // total processed lines
    json << "\"wordsLoaded\":" << result.wordsLoaded << ","; // successfully inserted words
    json << "\"skippedLines\":" << result.skippedLines << ","; // invalid/ignored lines count

    json << "\"errors\":["; // errors array start

    for (size_t i = 0; i < result.errors.size(); ++i) {

        json << "\"" << result.errors[i] << "\""; // har error string JSON me add kar rahe hain

        if (i < result.errors.size() - 1) {
            json << ","; // last element ke alawa sabke baad comma lagta hai (valid JSON ke liye)
        }
    }

    json << "]"; // errors array end
    json << "}"; // JSON object end

    return json.str(); // final JSON string return
}