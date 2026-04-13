// trie datastructure class code

#include "trie.h"
#include <algorithm>
//constructor
Trie::Trie() {
    root = new Trienode(); 
}

//destructor
Trie::~Trie() {
    clear();
    delete root;
}
void Trie::insert(const string&word,int frequency){
    if(word.empty()) return; //invalid output m return
    Trienode* current = root; //initialise a current node at root ( root ko kuch nahi krna )
    for(char ch : word){
        if(ch < 'a' || ch > 'z') return; // considering only lowercase letters 
        if(current->children.find(ch) == current->children.end())  // check kro ki pehle wo word ke character one by one ki koi same to nahi arha if yes to jab tk same h iterate kro baad m new node bana do 
        current->children[ch] = new Trienode(); 
        current = current->children[ch]; 
        current->isEnd = true; //end me true mark krdo
        current->frequency = max(current->frequency, frequency); //frequency update 
    }
}
// tc O(L) L = lenth of word //sc (worst case) o(L)
bool Trie::search(const string& word) const {
    Trienode* node = getNode(word); 
    if(node != NULL && node->isEnd){  // check krrha path exist krta hai ya nahi and end of word bhi true h agar dono true to true return 
        return true;
    }
    else return false;
}

bool Trie::startsWith(const string& prefix) const {
    if(getNode(prefix) != NULL){  // only check for pack full word horha ya nahi ussey farak nahi padta 
        return true;
    }
    else return false;
}

Trienode* Trie::getNode(const string& prefix) const {
    Trienode* current = root;
    for (char ch : prefix) { // iterate thorugh characters 
        auto it = current->children.find(ch); // check in children ki koi ch hai 
        // agar same h to current ke next pe move kro end m return krdo nahi to current end tak nhi mila to null return krdo 
        if (it == current->children.end()) return NULL;
        current = it->second; 
    }
    return current;
}

void Trie::collectWords(Trienode* node, string currentWord,vector<pair<string, int>>& results) const { // current node node se denoted h  // currentworod m jo word tab tk bana h wo stored h // result m sare answers h
    // recursively call krke dfs follow krke words store krne h 
    if (node == NULL) return;
    if (node->isEnd) // agar end true h to valid word ban gya isko store krlo 
        results.push_back({currentWord, node->frequency});
    for (auto& pair : node->children) //dfs logic 
    collectWords(pair.second, currentWord + pair.first, results); // pehla word add krke current me dubara call krdo 
}

vector<pair<string, int>>Trie::getWordsWithPrefix(const string& prefix) const { //prefix dia h ussey saare words banne wale dene h 
    vector<pair<string, int>> results;
    Trienode* prefixNode = getNode(prefix);  // prefix dia h to getnode se wo node mil jaegi jaha wo prefix ka last word end horha hoga 
    if (prefixNode == NULL) return results; // No words with this prefix
    collectWords(prefixNode, prefix, results); // fir uss node se collectwords ko call krdo wo check krke result vector dedega 
    return results;
}

bool Trie::deleteWord(const string& word) {
    if (!search(word)) return false; // Word exist nahi karta 
    deleteHelper(root, word, 0); // helper ko call 
    return true;
}

bool Trie::deleteHelper(Trienode* node, const string& word, int depth) {
    if (node == NULL) return false;
    if (depth == (int)word.size()) {
        if (!node->isEnd) return false;
        node->isEnd = false;
        node->frequency = 0;
        return node->children.empty();
    }
    char ch = word[depth];
    auto it = node->children.find(ch);
    if (it == node->children.end()) return false;
    bool shouldDeleteChild = deleteHelper(it->second, word, depth + 1);
    if (shouldDeleteChild) {
        delete it->second;
        node->children.erase(it);
        return (!node->isEnd && node->children.empty());
    }
    return false;
}

void Trie::updateFrequency(const string& word, int delta) {
    Trienode* node = getNode(word);
    if (node != nullptr && node->isEnd) { // same as search bas isme frequency ko increase krdena hai if iteration complete hojata to
        node->frequency += delta;
    }
}
void Trie::clearHelper(Trienode* node) { //delete nodes in trie recursively pehle uska subtree fir wo node bhi 
for (auto& pair : node->children) {
    clearHelper(pair.second); // pehle child ke subtree delete 
    delete pair.second; // fir wo child bhi delete
}
    node->children.clear(); // map se entries clear krdo 9dangling pointer reh jate even after deleting the node 
    node->isEnd = false; // reset krdo end wale ko false pe 
    node->frequency = 0; // freq ko bhi reset 
}
void Trie::clear() {
    clearHelper(root); //clearhelper ko call krdeta hai bas poora trie clear krdeta 
}

bool Trie::isEmpty() const {
    if(root->children.empty()){ // empty pe true return else false return
        return true;
    }
    else return false; 
}