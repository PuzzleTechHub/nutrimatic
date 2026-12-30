#include "corpus.h"

#include <stdio.h>
#include <stdlib.h>

#include <unicode/translit.h>
#include <unicode/unistr.h>

// NFKD takes accented letters apart and replaces compatibility forms
// ("\ufb01" is "fi"), then the accents are removed, and Latin-ASCII spells
// out the letters that are left ("\u00df" is "ss", "\u00f8" is "o"). It
// also makes the curly apostrophes "'".
//
// Symbols and other punctuation are kept from both, so they separate words:
// otherwise NFKD makes "Acme\u2122" "AcmeTM", and Latin-ASCII makes
// "\u00a9" "(C)" and a prime "'".
static const char FOLD_RULES[] =
    "[:^S:] NFKD; [:M:] Remove; [[:L:]\\u2018\\u2019] Latin-ASCII";

struct FoldFilter::Impl {
  icu::Transliterator* fold;
};

FoldFilter::FoldFilter(): impl(new Impl) {
  UErrorCode status = U_ZERO_ERROR;
  impl->fold = icu::Transliterator::createInstance(
      FOLD_RULES, UTRANS_FORWARD, status);
  if (U_FAILURE(status)) {
    fprintf(stderr, "error: can't make \"%s\" transliterator: %s\n",
            FOLD_RULES, u_errorName(status));
    exit(1);
  }
}

FoldFilter::~FoldFilter() {
  delete impl->fold;
  delete impl;
}

static void filter_ascii(char ch, std::string& out) {
  if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) {
    out.push_back(ch);
  } else if (ch >= 'A' && ch <= 'Z') {
    out.push_back(ch - 'A' + 'a');
  } else if (ch != '\'') {
    out.push_back(' ');
  }
}

void FoldFilter::filter(const char* text,
                        size_t length,
                        std::string& out) const {
  if (!text) {
    return;
  }

  // ICU is slow next to plain ASCII, so it only gets the words that need it.
  for (size_t i = 0; i < length;) {
    size_t end = i;
    bool is_ascii = true;
    for (; end < length && (unsigned char) text[end] > ' '; ++end) {
      if (text[end] & 0x80) is_ascii = false;
    }

    if (is_ascii) {
      for (; i < end; ++i) filter_ascii(text[i], out);
    } else {
      // Invalid UTF-8 becomes U+FFFD, which separates words like anything
      // else that's still outside ASCII after folding.
      icu::UnicodeString folded =
          icu::UnicodeString::fromUTF8(icu::StringPiece(text + i, end - i));
      impl->fold->transliterate(folded);
      for (int32_t j = 0; j < folded.length(); ++j) {
        const char16_t ch = folded[j];
        filter_ascii(ch < 0x80 ? (char) ch : ' ', out);
      }
      i = end;
    }

    for (; i < length && (unsigned char) text[i] <= ' '; ++i) {
      out.push_back(' ');
    }
  }
}
