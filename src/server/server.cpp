#include "server.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>

namespace {

std::string trimAndLower(const std::string& input) {
	std::string value = input;

	const size_t start = value.find_first_not_of(" \t\r\n");
	if (start == std::string::npos) {
		return {};
	}
	value = value.substr(start);

	const size_t end = value.find_last_not_of(" \t\r\n");
	value = value.substr(0, end + 1);

	for (char& ch : value) { // sentence matching consistent rakhne ke liye lowercase
		ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
	}

	return value;
}

bool isLowerAlphaOrSpaceQuery(const std::string& value) {
	for (char ch : value) { // suggest route me sirf letters + space allow
		if ((ch >= 'a' && ch <= 'z') || ch == ' ') {
			continue;
		}
		return false;
	}
	return true;
}

bool isValidSentenceSelection(const std::string& sentence) {
	if (sentence.empty()) {
		return false;
	}

	std::istringstream stream(sentence);
	std::string word;
	int wordCount = 0;

	while (stream >> word) { // select-sentence pe har token verify karo
		++wordCount;
		for (char ch : word) {
			if (ch < 'a' || ch > 'z') {
				return false;
			}
		}
	}

	return wordCount >= 2; // single word yahan allowed nahi
}

std::string extractJsonStringField(const std::string& body, const std::string& key) {
	const std::string token = "\"" + key + "\""; // minimal json body se string field nikalne ka helper
	const size_t keyPos = body.find(token);
	if (keyPos == std::string::npos) {
		return {};
	}

	const size_t colonPos = body.find(':', keyPos + token.size());
	if (colonPos == std::string::npos) {
		return {};
	}

	const size_t firstQuote = body.find('"', colonPos + 1);
	if (firstQuote == std::string::npos) {
		return {};
	}

	const size_t secondQuote = body.find('"', firstQuote + 1);
	if (secondQuote == std::string::npos) {
		return {};
	}

	return body.substr(firstQuote + 1, secondQuote - firstQuote - 1);
}

}  // namespace

AutocompleteServer::AutocompleteServer(
	Trie& trie,
	Ranker& ranker,
	Loader& loader,
	SentenceLoader& sentenceLoader
)
	: trie_(trie),
	  ranker_(ranker),
	  loader_(loader),
	  sentenceLoader_(sentenceLoader) {
	registerRoutes(); // saare endpoints ek baar setup krdo
}

std::string AutocompleteServer::readFile(const std::string& path) {
	std::ifstream file(path); // frontend file read krne ke liye stream kholo
	if (!file.is_open()) {
		return {};
	}

	std::ostringstream contents;
	contents << file.rdbuf(); // poori file memory me load krdo
	return contents.str();
}

void AutocompleteServer::registerRoutes() {
	server_.Get("/img6.png", [](const httplib::Request&, httplib::Response& res) {
		std::ifstream image("public/img6.png", std::ios::binary);
		if (!image.is_open()) {
			res.status = 404;
			return;
		}

		std::string data((std::istreambuf_iterator<char>(image)), std::istreambuf_iterator<char>());
		res.set_content(data, "image/png");
	});

	server_.Get("/", [](const httplib::Request&, httplib::Response& res) {
		std::string html = AutocompleteServer::readFile(app::kIndexFilePath); // index.html bhejna hai root pe
		if (html.empty()) {
			res.status = 500;
			res.set_content("Frontend not found", "text/plain");
			return;
		}

		res.set_content(html, "text/html; charset=utf-8");
	});

	server_.Post("/upload", [this](const httplib::Request& req, httplib::Response& res) {
		if (req.body.empty()) {
			res.status = 400;
			res.set_content("{\"success\":false,\"error\":\"Empty file\"}", "application/json");
			return;
		}

		const LoadResult result = loader_.loadFromString(req.body); // uploaded text ko parse + insert kro
		res.status = result.success ? 200 : 422;
		res.set_content(loader_.loadResultToJSON(result), "application/json");
	});

	server_.Post("/upload-sentences", [this](const httplib::Request& req, httplib::Response& res) {
		if (req.body.empty()) {
			res.status = 400;
			res.set_content("{\"success\":false,\"error\":\"Empty file\"}", "application/json");
			return;
		}

		const SentenceLoadResult result = sentenceLoader_.loadFromString(req.body); // sentence dataset parse + load
		res.status = result.success ? 200 : 422;
		res.set_content(sentenceLoader_.loadResultToJSON(result), "application/json");
	});

	server_.Get("/suggest", [this](const httplib::Request& req, httplib::Response& res) {
		if (!req.has_param("q")) {
			res.set_content("[]", "application/json");
			return;
		}

		const std::string query = req.get_param_value("q"); // typed text same as frontend input
		if (query.empty()) {
			res.set_content("[]", "application/json");
			return;
		}

		if (!isLowerAlphaOrSpaceQuery(query)) { // invalid chars aaye to empty suggestions do
			res.set_content("[]", "application/json");
			return;
		}

		std::vector<Suggestion> suggestions;

		if (query.find(' ') != std::string::npos) {
			suggestions = ranker_.getCombinedSuggestions(query); // multi-word query pe sentence + word merge
		} else {
			const ValidationResult validation = loader_.validateWord(query);
			if (!validation.valid) {
				res.set_content("[]", "application/json");
				return;
			}

			suggestions = ranker_.getSuggestions(validation.normalizedWord); // single-word path normal ranking
		}

		res.set_content(ranker_.toJSON(suggestions), "application/json");
	});

	server_.Post("/select", [this](const httplib::Request& req, httplib::Response& res) {
		if (!req.has_param("word")) {
			res.status = 400;
			res.set_content("{\"ok\":false,\"error\":\"Missing word\"}", "application/json");
			return;
		}

		const ValidationResult validation = loader_.validateWord(req.get_param_value("word")); // selected word sanitize krke lo
		if (!validation.valid) {
			res.status = 400;
			res.set_content("{\"ok\":false,\"error\":\"" + validation.errorMessage + "\"}",
							"application/json");
			return;
		}

		ranker_.onWordSelected(validation.normalizedWord); // click hone par frequency boost
		res.set_content("{\"ok\":true}", "application/json");
	});

	server_.Post("/select-sentence", [this](const httplib::Request& req, httplib::Response& res) {
		std::string sentence;
		if (req.has_param("sentence")) {
			sentence = req.get_param_value("sentence"); // query-param based clients ke liye
		} else {
			sentence = extractJsonStringField(req.body, "sentence"); // json body based frontend ke liye
		}

		sentence = trimAndLower(sentence); // compare/update se pehle normalize
		if (!isValidSentenceSelection(sentence)) {
			res.status = 400;
			res.set_content("{\"ok\":false,\"error\":\"Invalid sentence\"}", "application/json");
			return;
		}

		ranker_.onSentenceSelected(sentence); // selected sentence frequency update
		res.set_content("{\"ok\":true}", "application/json");
	});

	server_.Delete("/delete", [this](const httplib::Request& req, httplib::Response& res) {
		if (!req.has_param("word")) {
			res.status = 400;
			res.set_content("{\"ok\":false,\"error\":\"Missing word\"}", "application/json");
			return;
		}

		const ValidationResult validation = loader_.validateWord(req.get_param_value("word")); // delete se pehle word validate kro
		if (!validation.valid) {
			res.status = 400;
			res.set_content("{\"ok\":false,\"error\":\"" + validation.errorMessage + "\"}",
							"application/json");
			return;
		}

		if (trie_.deleteWord(validation.normalizedWord)) { // trie se word mila to delete success
			res.set_content("{\"ok\":true}", "application/json");
			return;
		}

		res.status = 404;
		res.set_content("{\"ok\":false,\"error\":\"Word not found\"}", "application/json");
	});
}

int AutocompleteServer::run() {
	std::cout << "Autocomplete server running at http://" << app::kServerDisplayHost << ':'
			  << app::kServerPort << std::endl;
	return server_.listen(app::kServerHost, app::kServerPort) ? 0 : 1; // server start hua to 0 warna fail code
}