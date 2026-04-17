#pragma once

#include "../core/trie.h"
#include "../persistence/loader.h"
#include "../persistence/sentence_loader.h"
#include "../ranking/ranker.h"
#include "../utils/constants.h"
#include "../../external/httplib.h"

class AutocompleteServer {
public:
	AutocompleteServer(
		Trie& trie,
		Ranker& ranker,
		Loader& loader,
		SentenceLoader& sentenceLoader
	); // shared modules ko connect karke server banata hai

	int run(); // listen start karke request handle krta hai

private:
	Trie& trie_; // words ka main datastore
	Ranker& ranker_; // suggestions ko sort/rank krne wala module
	Loader& loader_; // validation + bulk load handle krta hai
	SentenceLoader& sentenceLoader_; // sentence dataset load + validate handle krta hai
	httplib::Server server_; // http routes serve krne wala actual server

	void registerRoutes(); // GET/POST/DELETE endpoints register krta hai
	static std::string readFile(const std::string& path); // static helper se file content string me laata hai
};