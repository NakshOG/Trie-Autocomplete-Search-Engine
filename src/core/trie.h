// trie datastructure header file
#pragma once    //prevents multiple inclusion of the same header files 
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

struct Trienode {
    unordered_map<char,Trienode*> children; //key is character and value is the pointer to the next node
    bool isEnd; //checks the end (true if complete word else false)
    int  frequency; // for ranking module for popularity of a word 
};

