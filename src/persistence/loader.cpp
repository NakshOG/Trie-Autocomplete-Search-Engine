#include "loader.h"
#include <sstream>
#include <algorithm>
#include <cctype>

// constructor
Loader::Loader(Trie& trie) : trie(trie) {} // existing trie ka reference le rahe hain taaki same data structure reuse ho, naya create nahi karna

// normalize function → input string ko trim + lowercase karta hai
std::string Loader::normalize(const std::string& input) const {
    std::string result = input; // original input ki copy bana rahe hain taaki usko directly modify na karein

    size_t start = result.find_first_not_of(" \t\r\n"); // first non-whitespace character ka index find kar rahe hain
    if (start == std::string::npos) return ""; // agar pura string whitespace hai to directly empty return kar dete hain
    result = result.substr(start); // starting ke saare whitespace remove kar diye

    size_t end = result.find_last_not_of(" \t\r\n"); // last non-whitespace character ka index find kar rahe hain
    result = result.substr(0, end + 1); // ending ke baad ka extra whitespace hata diya

    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); }); // har character ko lowercase me convert kar rahe hain for uniformity

    return result; // final cleaned aur normalized string return
}

// word validation function
bool Loader::isValidWord(const std::string& word, std::string& error) const {

    if (word.empty()) { error = "Word cannot be empty"; return false; } // empty word ka koi use nahi isliye invalid mark kar dete hain

    if (word.length() > 50) { error = "Word too long"; return false; } // constraint ke hisaab se max length 50 rakhi hai

    for (char ch : word) { // har character individually validate kar rahe hain
        if (ch < 'a' || ch > 'z') { error = "Invalid character"; return false; } // sirf lowercase alphabets allow hain, kuch aur nahi
    }

    return true; // agar saari checks pass ho gayi to word valid hai
}

// ek line ko parse karne ke liye
bool Loader::parseLine(const std::string& line,
                       std::string& outWord,
                       int& outFrequency,
                       std::string& outError) {

    if (!line.empty() && line[0] == '#') return false; // agar line '#' se start ho rahi hai to usko comment maan ke ignore kar dete hain

    std::string normalized = normalize(line); // line ko trim aur lowercase kar rahe hain taaki consistent parsing ho
    if (normalized.empty()) return false; // agar normalize ke baad kuch nahi bacha to ye blank line hai, skip kar do

    size_t commaPos = normalized.find(','); // comma ka position find karte hain taaki word aur frequency separate kar sakein

    std::string wordPart; // yahan actual word store hoga
    std::string freqPart; // yahan frequency ka string part store hoga

    if (commaPos == std::string::npos) { wordPart = normalized; freqPart = ""; } // agar comma nahi mila to pura word hi hai aur frequency default hogi
    else { wordPart = normalize(normalized.substr(0, commaPos)); freqPart = normalize(normalized.substr(commaPos + 1)); } // comma ke left word aur right frequency le rahe hain

    std::string wordError;
    if (!isValidWord(wordPart, wordError)) { outError = wordError; return false; } // agar word invalid hai to error set karke line reject kar dete hain

    int frequency = 1; // default frequency 1 maan rahe hain agar explicitly di nahi hai

    if (!freqPart.empty()) { // agar frequency part diya gaya hai tab hi validate karna hai

        bool isNumber = std::all_of(freqPart.begin(), freqPart.end(), ::isdigit); // check kar rahe hain ki freqPart me sirf digits hi hain ya nahi

        if (!isNumber) { outError = "Invalid frequency"; return false; } // agar digits nahi hain to invalid frequency hai

        try { frequency = std::stoi(freqPart); } // string ko integer me convert karne ki koshish kar rahe hain
        catch (...) { outError = "Out of range"; return false; } // agar conversion fail ho gaya to error return

        if (frequency <= 0) { outError = "Must be positive"; return false; } // frequency zero ya negative nahi ho sakti

        if (frequency > 1000000) { outError = "Too large"; return false; } // upper limit define ki hui hai taaki overflow ya misuse na ho
    }

    outWord = wordPart; // validated word assign kar rahe hain
    outFrequency = frequency; // validated frequency assign kar rahe hain

    return true; // parsing successfully complete ho gayi
}

// string se data load karna
LoadResult Loader::loadFromString(const std::string& fileContent) {

    LoadResult result; // result structure initialize kar rahe hain
    result.totalLines = 0; // total lines processed count
    result.wordsLoaded = 0; // successfully inserted words count
    result.skippedLines = 0; // invalid ya skipped lines count
    result.success = false; // initial state false hai jab tak koi word load nahi hota

    trie.clear(); // load se pehle existing data clear karna zaroori hai taaki duplication na ho

    std::istringstream stream(fileContent); // input string ko stream me convert kar rahe hain for line-by-line reading
    std::string line;
    const int MAX_ERRORS_SHOWN = 20; // maximum 20 errors hi store karenge taaki memory aur output controlled rahe

    while (std::getline(stream, line)) { // har line ko sequentially read kar rahe hain

        result.totalLines++; // har read ke saath line counter increment ho raha hai

        std::string trimmed = normalize(line); // line ko clean kar rahe hain for validation
        if (trimmed.empty() || trimmed[0] == '#') continue; // blank ya comment line ko skip kar dete hain

        std::string word;
        int frequency;
        std::string error;

        if (parseLine(line, word, frequency, error)) { // agar line correctly parse ho gayi
            trie.insert(word, frequency); // word ko trie me insert kar dete hain
            result.wordsLoaded++; // successful insert count badha dete hain
        } else {
            result.skippedLines++; // invalid line count badha dete hain

            if ((int)result.errors.size() < MAX_ERRORS_SHOWN) // sirf limited errors hi store karte hain
                result.errors.push_back("Line " + std::to_string(result.totalLines) + ": " + error); // error message with line number add karte hain
        }
    }

    result.success = (result.wordsLoaded > 0); // success tabhi true hoga jab kam se kam ek word successfully load hua ho

    return result; // final aggregated result return karte hain
}

// single word validation API
ValidationResult Loader::validateWord(const std::string& word) const {

    ValidationResult result;

    result.normalizedWord = normalize(word); // pehle input word ko normalize karte hain taaki consistent validation ho

    std::string error;
    if (isValidWord(result.normalizedWord, error)) { result.valid = true; result.errorMessage = ""; } // agar valid hai to success flag set
    else { result.valid = false; result.errorMessage = error; } // warna error message assign kar dete hain

    return result; // validation result return
}

// JSON conversion
std::string Loader::loadResultToJSON(const LoadResult& result) const {

    std::ostringstream json; // string stream use kar rahe hain taaki efficiently JSON build ho

    json << "{"; // JSON object start

    json << "\"success\":" << (result.success ? "true" : "false") << ","; // success field add kar rahe hain
    json << "\"totalLines\":" << result.totalLines << ","; // total processed lines add
    json << "\"wordsLoaded\":" << result.wordsLoaded << ","; // successfully loaded words add
    json << "\"skippedLines\":" << result.skippedLines << ","; // skipped lines add

    json << "\"errors\":["; // errors array start

    for (size_t i = 0; i < result.errors.size(); ++i) { // saare errors iterate kar rahe hain
        json << "\"" << result.errors[i] << "\""; // har error string add kar rahe hain
        if (i < result.errors.size() - 1) json << ","; // last element ke baad comma nahi lagana
    }

    json << "]"; // errors array close
    json << "}"; // JSON object close

    return json.str(); // final JSON string return kar rahe hain
}