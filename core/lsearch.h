// lsearch: search on the phone (RetroTube: the downloaded videos). Portable, no Symbian. Text is UTF-16
// (unsigned short). Every word of the query must appear somewhere in the given fields (title, channel)
// (case and most Latin accents ignored, Greek and Cyrillic case too), in any order.
#ifndef YT_LSEARCH_H
#define YT_LSEARCH_H

namespace yt {

typedef unsigned short UChar;

// lower case + accents dropped for one character (Latin-1, Latin Extended-A, Greek, Cyrillic)
UChar FoldChar(UChar c);

// ETrue when every word of aQuery is found in one of the aFieldCount fields.
// An empty query (only spaces) matches nothing.
bool LocalMatch(const UChar* aQuery, int aQueryLen,
                const UChar* const* aFields, const int* aFieldLens, int aFieldCount);

// a score to sort matches: higher = better (a title starting with the query first)
int LocalScore(const UChar* aQuery, int aQueryLen, const UChar* aTitle, int aTitleLen);

}
#endif
