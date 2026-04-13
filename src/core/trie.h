// trie datastructure header file
#pragma once    //prevents multiple inclusion of the same header files  (same work as ifndef define and endif)
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

struct Trienode {
    unordered_map<char,Trienode*> children; //key is character and value is the pointer to the next node
    bool isEnd; //checks the end (true if complete word else false)
    int  frequency; // for ranking module for popularity of a word 
    //initialize with defaults 
    Trienode() {
    isEnd = false;
    frequency = 0;
}                   
};

class Trie {
    public:
        Trie(); //constructor 
        ~Trie(); //destructor
        // headers of all the functions 
        void insert(const string& word, int frequency = 1);  // word ko insert karta hai trie m and default frequency word ki defined hai 1 usko overwrite kr skte while calling the function 

        bool search(const string& word) const; //word ko search krne ke liye 
        //const isliye hai taaki bas read kre trie ko edit na kre structure  
        bool startsWith(const string& prefix) const;
        //check krta hai word ki prefix
        bool deleteWord(const string& word);
        //trie se word delete krta returns true if deleted else false 
        void updateFrequency(const string& word, int delta = 1);
        //frequency update ek particular word ki pehle se initialised hai 1 se baaki call pe value dedo 
        vector<pair<string, int>> getWordsWithPrefix(const string& prefix) const;
        // saare words return krega ek vector me jinka prefix ssame h pair me freuqency bhi aegi
        void clear();
        // clears the trie 
        bool isEmpty() const;
        // check krta if empty hai 

    private: //internally functions use krenge inhe directly koi nahi krega 
    // complex structure to if called ese hi to randomly bt na ho bas isliye private h
    Trienode* root; // root initialise (private m isliye taaki koi root seedhe null ya kuch na krde)

    Trienode* getNode(const string& prefix) const; //helper jo travel krta trie m and return krta node at the end 
    void collectWords(Trienode* node, string currentWord,vector<pair<string, int>>& results) const; //dfs krke words collect krta given node se //internally use krenge prefix check krne m 
    bool deleteHelper(Trienode* node, const string& word, int depth); // recursive deletion logic used in delete function 
    void clearHelper(Trienode* node);    // travels every node and frees memory 
};