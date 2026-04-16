#include "server.h"

#include <fstream>
#include <iostream>
#include <sstream>

AutocompleteServer::AutocompleteServer(Trie& trie, Ranker& ranker, Loader& loader)
	: trie_(trie), ranker_(ranker), loader_(loader) {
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

	server_.Get("/suggest", [this](const httplib::Request& req, httplib::Response& res) {
		if (!req.has_param("q")) {
			res.set_content("[]", "application/json");
			return;
		}

		const std::string prefix = req.get_param_value("q"); // query param se user ka typed prefix lo
		if (prefix.empty()) {
			res.set_content("[]", "application/json");
			return;
		}

		const ValidationResult validation = loader_.validateWord(prefix); // invalid input pe suggestion mat do
		if (!validation.valid) {
			res.set_content("[]", "application/json");
			return;
		}

		const std::vector<Suggestion> suggestions = ranker_.getSuggestions(validation.normalizedWord); // ranked top suggestions lao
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