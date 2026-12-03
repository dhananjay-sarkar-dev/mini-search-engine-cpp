# Mini Search Engine (C++)

A console search engine that indexes documents and returns ranked results, with autocomplete.

## Features
- Add documents by typing text or loading a .txt file
- Inverted index (hash map) for fast word lookup
- Multi-word search: match any word, or require all words
- Results ranked by word frequency, with matched words and a text snippet
- Trie-based autocomplete for word prefixes

## Concepts Used
Hash maps, inverted index, trie, string tokenization, sorting with custom comparator, STL, OOP

## How to Run
```
g++ -std=c++17 main.cpp -o search
./search
```
On Windows PowerShell, run `.\search` instead of `./search`.

## Sample Output
Search: `search engine word` (any word, ranked)

```
#1  How Search Engines Work  (score 7)
    matches: engine x2, search x2, word x3
#2  Hash Maps  (score 4)
    matches: engine x1, search x2, word x1
#3  Trees and Tries  (score 3)
    matches: search x3
```

Autocomplete: `sor` gives `sort  sorting`

## Limitations and Future Work
- No stemming, so "cat" and "cats" are different words
- Raw frequency favors long documents; TF-IDF ranking would improve relevance
