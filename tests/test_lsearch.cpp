#include "check.h"
#include "../core/lsearch.h"
using namespace yt;

// UTF-8 (2-byte sequences enough here) to UTF-16
static int U16(const char* s, UChar* out)
{
    int n = 0;
    const unsigned char* p = (const unsigned char*)s;
    while (*p) {
        if (*p < 0x80) out[n++] = *p++;
        else if ((*p & 0xE0) == 0xC0) { out[n++] = (UChar)(((p[0] & 0x1F) << 6) | (p[1] & 0x3F)); p += 2; }
        else { out[n++] = (UChar)(((p[0] & 0x0F) << 12) | ((p[1] & 0x3F) << 6) | (p[2] & 0x3F)); p += 3; }
    }
    return n;
}

static bool M(const char* q, const char* title, const char* artist = "", const char* album = "")
{
    UChar qb[128], t[128], a[128], al[128];
    int ql = U16(q, qb), tl = U16(title, t), alen = U16(artist, a), all = U16(album, al);
    const UChar* f[3] = { t, a, al };
    int lens[3] = { tl, alen, all };
    return LocalMatch(qb, ql, f, lens, 3);
}

static int S(const char* q, const char* title)
{
    UChar qb[128], t[128];
    int ql = U16(q, qb), tl = U16(title, t);
    return LocalScore(qb, ql, t, tl);
}

int main()
{
    CHECK(M("love", "Love Story", "Taylor Swift"));
    CHECK(M("LOVE", "love story"));
    CHECK(M("taylor love", "Love Story", "Taylor Swift"));      // words in any field, any order
    CHECK(!M("taylor hate", "Love Story", "Taylor Swift"));
    CHECK(M("fearless", "Love Story", "Taylor Swift", "Fearless"));
    CHECK(M("  swift  ", "Love Story", "Taylor Swift"));
    CHECK(!M("", "Love Story"));
    CHECK(!M("   ", "Love Story"));
    CHECK(M("beyonce", "Halo", "Beyoncé"));                     // accents ignored
    CHECK(M("BEYONCÉ", "Halo", "Beyonce"));
    CHECK(M("motorhead", "Ace of Spades", "Motörhead"));
    CHECK(M("dvorak", "Symphony 9", "Antonín Dvořák"));           // Latin Extended-A
    CHECK(M("кино", "Группа крови", "КИНО"));                    // Cyrillic case
    CHECK(M("ΑΓΑΠΗ", "αγαπη"));                                  // Greek case
    CHECK(M("ἀ", "ἀ"));                                          // other characters as they are
    CHECK(M("tum hi ho", "Tum Hi Ho", "Arijit Singh"));
    CHECK(M("aashiqui_2", "Tum Hi Ho", "Arijit", "Aashiqui 2"));  // '_' counts as a space
    CHECK(!M("xyz", "Tum Hi Ho"));
    CHECK(FoldChar('A') == 'a');
    CHECK(FoldChar(0x00C9) == 'e');
    CHECK(FoldChar(0x0161) == 's');
    CHECK(FoldChar(0x0416) == 0x0436);
    CHECK(FoldChar(0x0401) == 0x0451);
    CHECK(S("love", "Love") == 3);
    CHECK(S("love", "Love Story") == 2);
    CHECK(S("story", "Love Story") == 1);
    CHECK(S("taylor", "Love Story") == 0);
    CHECK(S("love", "Love Story") > S("story", "Love Story"));
    TEST_DONE("lsearch");
}
