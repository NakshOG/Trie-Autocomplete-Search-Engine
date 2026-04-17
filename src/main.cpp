#include "core/trie.h"
#include "core/sentence_trie.h"
#include "persistence/loader.h"
#include "persistence/sentence_loader.h"
#include "ranking/ranker.h"
#include "server/server.h"

int main() {
	Trie trie; // central trie object jisme saare words rahenge
	SentenceTrie sentenceTrie; // multi-word sentence suggestions ka separate trie
	Ranker ranker(trie, sentenceTrie); // trie references ke saath ranking module attach
	Loader loader(trie); // same trie pe load/validation module attach
	SentenceLoader sentenceLoader(sentenceTrie); // sentence dataset ko parse/load karne wala module

	AutocompleteServer app(trie, ranker, loader, sentenceLoader); // modules wire karke server instance banao
	return app.run(); // app ko run mode me daal do
}