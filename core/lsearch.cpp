#include "lsearch.h"

namespace yt {

UChar FoldChar(UChar c)
{
    if (c >= 'A' && c <= 'Z') return (UChar)(c + 32);
    if (c < 0xC0) return c;
    if (c <= 0xFF) {
        // Latin-1: letters with accents to the plain letter
        static const char KMap[64 + 1] =
            "aaaaaaaceeeeiiii" "dnooooo*ouuuuyts"      // C0..DF (D7 x, DF sharp s -> s)
            "aaaaaaaceeeeiiii" "dnooooo/ouuuuyty";     // E0..FF
        char m = KMap[c - 0xC0];
        if (m == '*') return 0xD7;
        if (m == '/') return 0xF7;
        return (UChar)m;
    }
    if (c >= 0x100 && c <= 0x17F) {
        // Latin Extended-A: pairs (upper even, lower odd) with a few exceptions; map to the base letter
        static const char KExtA[0x80 + 1] =
            "aaaaaaccccccccdd" "ddeeeeeeeeeegggg"      // 100..11F
            "gggghhhhiiiiiiii" "iiiijjkkklllllll"      // 120..13F
            "lllnnnnnnnnnoooo" "oooorrrrrrssssss"      // 140..15F
            "ssttttttuuuuuuuu" "uuuuwwyyyzzzzzzs";     // 160..17F (17F long s)
        return (UChar)KExtA[c - 0x100];
    }
    if (c >= 0x391 && c <= 0x3A9 && c != 0x3A2) return (UChar)(c + 32);   // Greek capitals
    if (c >= 0x386 && c <= 0x38F) {                                       // Greek capitals with tonos
        switch (c) {
        case 0x386: return 0x3B1; case 0x388: return 0x3B5; case 0x389: return 0x3B7;
        case 0x38A: return 0x3B9; case 0x38C: return 0x3BF; case 0x38E: return 0x3C5; case 0x38F: return 0x3C9;
        default: return c;
        }
    }
    if (c == 0x3C2) return 0x3C3;                                         // final sigma
    if (c >= 0x410 && c <= 0x42F) return (UChar)(c + 32);                 // Cyrillic capitals
    if (c >= 0x400 && c <= 0x40F) return (UChar)(c + 80);                 // Cyrillic capitals Ѐ..Џ
    return c;
}

static bool IsSpace(UChar c) { return c == ' ' || c == '\t' || c == '_' || c == 0xA0; }

// aWord (already folded) inside aText (folded on the fly)
static bool Contains(const UChar* aText, int aLen, const UChar* aWord, int aWordLen)
{
    if (aWordLen <= 0) return true;
    for (int i = 0; i + aWordLen <= aLen; i++) {
        int k = 0;
        while (k < aWordLen && FoldChar(aText[i + k]) == aWord[k]) k++;
        if (k == aWordLen) return true;
    }
    return false;
}

bool LocalMatch(const UChar* aQuery, int aQueryLen,
                const UChar* const* aFields, const int* aFieldLens, int aFieldCount)
{
    UChar word[64];
    int words = 0;
    int i = 0;
    while (i < aQueryLen) {
        while (i < aQueryLen && IsSpace(aQuery[i])) i++;
        int n = 0;
        while (i < aQueryLen && !IsSpace(aQuery[i])) {
            if (n < 64) word[n++] = FoldChar(aQuery[i]);
            i++;
        }
        if (n == 0) continue;
        words++;
        bool found = false;
        for (int f = 0; f < aFieldCount && !found; f++)
            if (aFields[f] && Contains(aFields[f], aFieldLens[f], word, n)) found = true;
        if (!found) return false;
    }
    return words > 0;
}

int LocalScore(const UChar* aQuery, int aQueryLen, const UChar* aTitle, int aTitleLen)
{
    int s = 0;
    int q0 = 0;
    while (q0 < aQueryLen && IsSpace(aQuery[q0])) q0++;
    int ql = aQueryLen;
    while (ql > q0 && IsSpace(aQuery[ql - 1])) ql--;
    int n = ql - q0;
    if (n <= 0 || !aTitle) return 0;
    UChar w[64];
    if (n > 64) n = 64;
    for (int i = 0; i < n; i++) w[i] = FoldChar(aQuery[q0 + i]);
    if (aTitleLen >= n) {
        int k = 0;
        while (k < n && FoldChar(aTitle[k]) == w[k]) k++;
        if (k == n) s += aTitleLen == n ? 3 : 2;        // the whole title / the title starts with it
    }
    if (s == 0 && Contains(aTitle, aTitleLen, w, n)) s = 1;
    return s;
}

}
