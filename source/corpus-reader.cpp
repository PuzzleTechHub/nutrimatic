#include "corpus.h"

#include <stdlib.h>
#include <string.h>

static const int TITLE_MULTIPLIER = 10;

static const std::string article_begin = "BEGIN ARTICLE:";
static const std::string article_end = "END ARTICLE:";
static const std::string doc_begin = "<doc ";
static const std::string doc_end = "</doc>";


CorpusReader::CorpusReader(FILE* f):
    text(NULL), length(0), weight(0),
    fp(f), line(NULL), line_alloc(0), next_line_is_title(false) {
}

CorpusReader::~CorpusReader() {
  free(line);
}

bool CorpusReader::next() {
  for (;;) {
    ssize_t len = getline(&line, &line_alloc, fp);
    if (len < 0) {
      text = NULL;
      length = 0;
      weight = 0;
      return false;
    }

    text = line;
    length = len;
    weight = 1;
    if (!strncmp(line, article_begin.c_str(), article_begin.length())) {
      text += article_begin.length();
      length -= article_begin.length();
      weight = TITLE_MULTIPLIER;
      return true;
    } else if (!strncmp(line, doc_begin.c_str(), doc_begin.length())) {
      next_line_is_title = true;
    } else if (next_line_is_title) {
      next_line_is_title = false;
      weight = TITLE_MULTIPLIER;
      return true;
    } else if (strncmp(line, article_end.c_str(), article_end.length()) &&
               strncmp(line, doc_end.c_str(), doc_end.length())) {
      return true;
    }
  }
}
