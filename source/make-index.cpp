#include "corpus.h"
#include "index.h"

#include <algorithm>
#include <string>
#include <vector>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace std;

static const size_t CHAINS_PER_FILE = 1000000;
static const size_t HISTORY_WINDOW_SIZE = 40;

static void do_buffer(char *text, int *len, std::vector<string>* out) {
  out->push_back(std::string(text, *len));
  char* space = (char*) memchr(text, ' ', *len);
  if (space == NULL) space = text + *len - 1;
  *len -= space + 1 - text;
  memmove(text, space + 1, *len);
}

static void do_line(std::string const& line, std::vector<string>* out) {
  char buf[HISTORY_WINDOW_SIZE];
  int buflen = 0;

  for (size_t i = 0; i < line.size(); ++i) {
    if (buflen == sizeof(buf)) do_buffer(buf, &buflen, out);

    if (line[i] != ' ') {
      buf[buflen++] = line[i];
    } else if (buflen > 0 && buf[buflen - 1] != ' ') {
      buf[buflen++] = ' ';
    }
  }

  while (buflen > 0) do_buffer(buf, &buflen, out);
}

static void write_index(char const* prefix, int num,
                        std::vector<string>* chains) {
  size_t buf_len = strlen(prefix) + 32;
  char filename[buf_len];
  snprintf(filename, buf_len, "%s.%05d.index", prefix, num);
  FILE *fp = fopen(filename, "w");
  if (fp == NULL) {
    fprintf(stderr, "error: can't open \"%s\"\n", filename);
    exit(1);
  }

  IndexWriter writer(fp);
  sort(chains->begin(), chains->end());
  for (size_t i = 0; i < chains->size(); ++i) {
    int same = 0;
    if (i > 0) {
      int len = min((*chains)[i - 1].size(), (*chains)[i].size());
      while (same < len && (*chains)[i - 1][same] == (*chains)[i][same]) ++same;
    }
    writer.next((*chains)[i].c_str(), same, 1);
  }

  writer.next(NULL, 0, 0);
  chains->clear();
  fclose(fp);
}

int main(int argc, char* argv[]) {
  if (argc != 2 || argv[1][0] == '-') {
    fprintf(stderr, "usage: %s outfileprefix < textfile.txt\n", argv[0]);
    return 2;
  }

  int filecount = 0;
  CorpusReader reader(stdin);
  FoldFilter filter;
  std::string words;
  std::vector<string> chains;
  while (reader.next()) {
    words.clear();
    filter.filter(reader.text, reader.length, words);
    for (int i = 0; i < reader.weight; ++i) do_line(words, &chains);

    if (chains.size() >= CHAINS_PER_FILE) {
      write_index(argv[1], filecount++, &chains);
      if (filecount % 100 == 0)
        fprintf(stderr, "make-index %s: %d files written\n",
                argv[1], filecount);
    }
  }

  if (chains.size() > 0) write_index(argv[1], filecount++, &chains);
  fprintf(stderr, "make-index %s: done, %d files written\n", argv[1], filecount);
  return 0;
}
