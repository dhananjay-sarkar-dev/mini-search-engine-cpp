#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include <map>
#include <algorithm>
#include <cctype>
using namespace std;

struct Document { int id; string title, text; };

/* ---------- TRIE (for autocomplete) ---------- */
struct TrieNode {
    map<char, TrieNode*> next;
    bool isWord = false;
};

class Trie {
    TrieNode *root = new TrieNode();

    void freeNode(TrieNode *n) {
        for (auto &p : n->next) freeNode(p.second);
        delete n;
    }
    void collect(TrieNode *node, string &cur, vector<string> &out, size_t limit) const {
        if (out.size() >= limit) return;
        if (node->isWord) out.push_back(cur);
        for (auto &p : node->next) {
            cur.push_back(p.first);
            collect(p.second, cur, out, limit);
            cur.pop_back();
        }
    }
public:
    ~Trie() { freeNode(root); }

    void insert(const string &w) {
        TrieNode *cur = root;
        for (char c : w) {
            if (!cur->next.count(c)) cur->next[c] = new TrieNode();
            cur = cur->next[c];
        }
        cur->isWord = true;
    }

    vector<string> suggest(const string &prefix, size_t limit = 8) const {
        TrieNode *cur = root;
        for (char c : prefix) {
            auto it = cur->next.find(c);
            if (it == cur->next.end()) return {};
            cur = it->second;
        }
        vector<string> out;
        string s = prefix;
        collect(cur, s, out, limit);
        return out;
    }
};

/* ---------- SEARCH ENGINE ---------- */
class SearchEngine {
    vector<Document> docs;
    // Inverted index: word -> { docId -> how many times the word appears }
    unordered_map<string, unordered_map<int, int>> index;
    Trie trie;

public:
    struct Result {
        int id = 0, score = 0;
        vector<pair<string, int>> hits;   // (word, count)
    };

    // lowercase the text and split it into words
    static vector<string> tokenize(const string &text) {
        vector<string> words;
        string cur;
        for (char ch : text) {
            if (isalnum((unsigned char)ch)) cur += tolower((unsigned char)ch);
            else if (!cur.empty()) { words.push_back(cur); cur.clear(); }
        }
        if (!cur.empty()) words.push_back(cur);
        return words;
    }

    int addDocument(const string &title, const string &text) {
        int id = docs.size();
        docs.push_back({id, title, text});
        for (auto &w : tokenize(text)) {
            auto &postings = index[w];
            if (postings.empty()) trie.insert(w);   // first time we see this word
            postings[id]++;
        }
        return id;
    }

    int docCount() const { return docs.size(); }
    int wordCount() const { return index.size(); }

    void listDocuments() const {
        if (docs.empty()) { cout << "No documents yet.\n"; return; }
        for (auto &d : docs)
            cout << "  [" << d.id << "] " << d.title << " (" << tokenize(d.text).size() << " words)\n";
    }

    vector<Result> search(const string &query, bool requireAll) const {
        vector<string> terms = tokenize(query);
        sort(terms.begin(), terms.end());
        terms.erase(unique(terms.begin(), terms.end()), terms.end());
        if (terms.empty()) return {};

        unordered_map<int, Result> found;
        for (auto &t : terms) {
            auto it = index.find(t);                 // O(1) average lookup
            if (it == index.end()) continue;
            for (auto &p : it->second) {
                Result &r = found[p.first];
                r.id = p.first;
                r.score += p.second;                 // rank = total word frequency
                r.hits.push_back({t, p.second});
            }
        }
        vector<Result> out;
        for (auto &p : found)
            if (!requireAll || p.second.hits.size() == terms.size()) out.push_back(p.second);

        sort(out.begin(), out.end(), [](const Result &a, const Result &b) {
            return a.score != b.score ? a.score > b.score : a.id < b.id;
        });
        return out;
    }

    string snippet(const Result &r) const {
        const Document &d = docs[r.id];
        string low = d.text;
        for (char &c : low) c = tolower((unsigned char)c);
        size_t pos = low.find(r.hits[0].first);
        if (pos == string::npos) pos = 0;
        size_t start = pos > 30 ? pos - 30 : 0;
        string s = d.text.substr(start, 90);
        return string(start > 0 ? "..." : "") + s + "...";
    }

    void printResults(const vector<Result> &res) const {
        if (res.empty()) { cout << "\nNo documents found.\n"; return; }
        cout << "\nFound " << res.size() << " document(s), ranked by word frequency:\n";
        int rank = 1;
        for (auto &r : res) {
            cout << "\n#" << rank++ << "  " << docs[r.id].title << "  (score " << r.score << ")\n";
            cout << "    matches: ";
            for (size_t i = 0; i < r.hits.size(); i++)
                cout << r.hits[i].first << " x" << r.hits[i].second << (i + 1 < r.hits.size() ? ", " : "\n");
            cout << "    " << snippet(r) << "\n";
        }
    }

    vector<string> suggest(const string &prefix) const {
        string p;
        for (char c : prefix) p += tolower((unsigned char)c);
        return trie.suggest(p);
    }
};

/* ---------- HELPERS ---------- */
string readLine(const string &prompt) {
    string s;
    cout << prompt;
    getline(cin, s);
    return s;
}

void loadSamples(SearchEngine &e) {
    e.addDocument("Sorting Basics",
        "Sorting arranges data in order. Bubble sort and insertion sort are simple sorting algorithms. "
        "Merge sort and quick sort are faster sorting algorithms that use divide and conquer.");
    e.addDocument("Graph Algorithms",
        "A graph has nodes and edges. Dijkstra algorithm finds the shortest path in a weighted graph "
        "using a priority queue. BFS and DFS are graph traversal algorithms.");
    e.addDocument("Trees and Tries",
        "A tree is a hierarchical data structure. A binary search tree keeps data in order for fast search. "
        "A trie is a tree used to store words and supports fast prefix search and autocomplete.");
    e.addDocument("Dynamic Programming",
        "Dynamic programming solves a problem by storing answers to smaller problems. "
        "Knapsack and edit distance are classic dynamic programming problems. Memoization avoids repeated work.");
    e.addDocument("Hash Maps",
        "A hash map stores key value pairs and gives fast search, insert and delete in average constant time. "
        "A search engine uses a hash map to find a word quickly.");
    e.addDocument("How Search Engines Work",
        "A search engine builds an inverted index that maps each word to the documents containing it. "
        "When you search, the engine looks up each word in the index, then ranks documents by word frequency.");
}

int main() {
    SearchEngine engine;
    loadSamples(engine);
    cout << "=== Mini Search Engine ===\n";
    cout << engine.docCount() << " sample documents loaded, " << engine.wordCount() << " unique words indexed.\n";

    while (true) {
        cout << "\n1. Add document (type text)\n2. Add document (from .txt file)\n3. List documents\n"
                "4. Search (any word, ranked)\n5. Search (all words must match)\n"
                "6. Autocomplete (prefix)\n0. Exit\n";
        string choice = readLine("Choose: ");
        if (choice == "0") break;

        if (choice == "1") {
            string title = readLine("Title: ");
            string text = readLine("Text: ");
            if (title.empty() || text.empty()) { cout << "Title and text cannot be empty.\n"; continue; }
            engine.addDocument(title, text);
            cout << "Document added and indexed.\n";
        } else if (choice == "2") {
            string path = readLine("File path: ");
            ifstream f(path);
            if (!f) { cout << "Could not open that file.\n"; continue; }
            stringstream ss; ss << f.rdbuf();
            engine.addDocument(path, ss.str());
            cout << "File added and indexed.\n";
        } else if (choice == "3") {
            engine.listDocuments();
        } else if (choice == "4" || choice == "5") {
            string q = readLine("Search: ");
            engine.printResults(engine.search(q, choice == "5"));
        } else if (choice == "6") {
            string p = readLine("Type the start of a word: ");
            auto s = engine.suggest(p);
            if (s.empty()) cout << "No suggestions.\n";
            else { cout << "Suggestions: "; for (auto &w : s) cout << w << "  "; cout << "\n"; }
        } else {
            cout << "Invalid choice.\n";
        }
    }
    cout << "Goodbye!\n";
    return 0;
}