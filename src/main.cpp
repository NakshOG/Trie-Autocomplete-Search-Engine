#include "core/trie.h"
#include "persistence/loader.h"
#include "ranking/ranker.h"
#include "server/server.h"

int main() {
	Trie trie; // central trie object jisme saare words rahenge
	Ranker ranker(trie); // trie reference ke saath ranking module attach
	Loader loader(trie); // same trie pe load/validation module attach

	AutocompleteServer app(trie, ranker, loader); // modules wire karke server instance banao
	return app.run(); // app ko run mode me daal do
}