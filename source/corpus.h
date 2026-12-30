#include <stdio.h>

#include <string>

// Reads the text to index, a line at a time. Handles both output from
// remove-markup (with BEGIN ARTICLE: and END ARTICLE: lines) and
// WikiExtractor.py (with <doc ...> and </doc>).
class CorpusReader {
 public:
  const char* text;  // The current line (not NUL terminated)
  size_t length;
  int weight;        // How many times to count it (titles count extra)

  CorpusReader(FILE*);
  ~CorpusReader();
  bool next();       // False at the end of the input

 private:
  FILE* const fp;
  char* line;
  size_t line_alloc;
  bool next_line_is_title;
};

// Turns text into the words to index.
struct CorpusFilter {
  // Appends the words of some UTF-8 text to out: lowercase ASCII letters
  // and digits, with one or more spaces wherever the text separates words.
  virtual void filter(const char* text,
                      size_t length,
                      std::string& out) const = 0;
  virtual ~CorpusFilter() { }
};

// Folds letters to ASCII, so "Beyonc\u00e9" is "beyonce" and "Stra\u00dfe"
// is "strasse". Characters with no ASCII form (and invalid UTF-8) separate
// words; apostrophes of any kind are dropped.
class FoldFilter : public CorpusFilter {
 public:
  FoldFilter();
  ~FoldFilter();
  void filter(const char* text, size_t length, std::string& out) const;

 private:
  struct Impl;
  Impl* const impl;
};
