// ranker datastructure header file
#pragma once    //prevents multiple inclusion of the same header files
#include "../core/trie.h"
#include "../core/sentence_trie.h"
#include <string>
#include <vector>
using namespace std;

struct Suggestion
{ 
    string word ; // actual word
    int frequency ; // word ka frequency
    bool isSentence = false; // true matlab sentence suggestion hai
};


class Ranker {
    public:
        Ranker(Trie& wordTrie, SentenceTrie& sentenceTrie) ; //constructor jo dono tries ka shared reference leta h

        vector<Suggestion> getSuggestions(const string& prefix) const; // prefix par based max 5 sorted suggestion deta h 
        vector<Suggestion> getCombinedSuggestions(const string& userInput) const; // sentence + word suggestions merge karke top 5 deta h
        void onWordSelected(const string& word); // suggestion click hone par frequency update krta hai 
        void onSentenceSelected(const string& sentence); // sentence suggestion click hone par sentence frequency update krta hai
        string toJSON(const vector<Suggestion>& suggestions) const; // data json format me string m convert krta hai 

    private: 
        // internally functions 
        Trie& wordTrie; // copy na banke shared word trie ka hi reference h 
        SentenceTrie& sentenceTrie; // shared sentence trie ka reference
        static bool compareSuggestions(const Suggestion& a, const Suggestion& b); // sorting rules comparator helper 

        void parseUserInput(
            const string& userInput,
            vector<string>& completedWords,
            string& partialWord
        ) const; // multi-word input ko completed + current token me split karta
};