// ranker datastructure header file
#pragma once    //prevents multiple inclusion of the same header files
#include "../core/trie.h"
#include <string>
#include <vector>
using namespace std;

struct Suggestion
{ 
    string word ; // actual word
    int frequency ; // word ka frequency
};


class Ranker {
    public:
        explicit Ranker(Trie& trie) ; //constructor jo shared trie ka reference leta h

        vector<Suggestion> getSuggestions(const string& prefix) const; // prefix par based max 5 sorted suggestion deta h 
        void onWordSelected(const string& word); // suggestion click hone par frequency update krta hai 
        string toJSON(const vector<Suggestion>& suggestions) const; // data json format me string m convert krta hai 

    private: 
        // internally functions 
        Trie& trie; // copy na banke shared trie ka hi reference h 
        static bool compareSuggestions(const Suggestion& a, const Suggestion& b); // sorting rules comparator helper 
};