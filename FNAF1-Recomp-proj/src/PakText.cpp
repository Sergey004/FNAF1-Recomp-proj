#include "PakText.h"
#include "PakLoader.h"
#include <cstring>

namespace fnaf {

static char g_buf[512];

// Cyrillic -> ASCII transliteration (the font atlas has no Cyrillic
// glyphs, so a Russian mod renders as ASCII). Two-letter forms keep
// the capital on the first letter. Returns 0 when no mapping.
static const char* CyrillicMap(u32 cp) {
    switch (cp) {
    case 0x410: return "A";    case 0x430: return "a";
    case 0x411: return "B";    case 0x431: return "b";
    case 0x412: return "V";    case 0x432: return "v";
    case 0x413: return "G";    case 0x433: return "g";
    case 0x414: return "D";    case 0x434: return "d";
    case 0x415: return "E";    case 0x435: return "e";
    case 0x416: return "Zh";   case 0x436: return "zh";
    case 0x417: return "Z";    case 0x437: return "z";
    case 0x418: return "I";    case 0x438: return "i";
    case 0x419: return "J";    case 0x439: return "j";  // Й/й -> J/j
    case 0x41A: return "K";    case 0x43A: return "k";
    case 0x41B: return "L";    case 0x43B: return "l";
    case 0x41C: return "M";    case 0x43C: return "m";
    case 0x41D: return "N";    case 0x43D: return "n";
    case 0x41E: return "O";    case 0x43E: return "o";
    case 0x41F: return "P";    case 0x43F: return "p";
    case 0x420: return "R";    case 0x440: return "r";
    case 0x421: return "S";    case 0x441: return "s";
    case 0x422: return "T";    case 0x442: return "t";
    case 0x423: return "U";    case 0x443: return "u";
    case 0x424: return "F";    case 0x444: return "f";
    case 0x425: return "H";    case 0x445: return "h";
    case 0x426: return "Ts";   case 0x446: return "ts";
    case 0x427: return "Ch";   case 0x447: return "ch";
    case 0x428: return "Sh";   case 0x448: return "sh";
    case 0x429: return "Shch"; case 0x449: return "shch";
    case 0x42A: return "";     case 0x44A: return "";   // hard sign Ъ/ъ
    case 0x42B: return "Y";    case 0x44B: return "y";  // Ы/ы
    case 0x42C: return "'";    case 0x44C: return "'";  // soft sign Ь/ь
    case 0x42D: return "E";    case 0x44D: return "e";  // Э/э
    case 0x42E: return "Yu";   case 0x44E: return "yu"; // Ю/ю
    case 0x42F: return "Ya";   case 0x44F: return "ya"; // Я/я
    case 0x401: return "Yo";   case 0x451: return "yo"; // Ё/ё
    default: return 0;
    }
}

// Append one code point to g_buf (already in ASCII 32..126 or '?').
static void AppendCp(u32 cp) {
    if (cp >= 32 && cp <= 126) {
        const size_t n = strlen(g_buf);
        if (n + 1 < sizeof(g_buf)) { g_buf[n] = (char)cp; g_buf[n + 1] = '\0'; }
        return;
    }
    const char* m = CyrillicMap(cp);
    if (m) {
        strncat(g_buf, m, sizeof(g_buf) - strlen(g_buf) - 1);
    } else {
        const size_t n = strlen(g_buf);
        if (n + 1 < sizeof(g_buf)) { g_buf[n] = '?'; g_buf[n + 1] = '\0'; }
    }
}

const char* PakText_Get(PakLoader* pak, const char* name,
                        const char* fallback) {
    if (!pak || !name) return fallback;
    const PakLoadedText* t = pak->FindText(name);
    if (!t || !t->data || t->dataSize == 0) return fallback;
    g_buf[0] = '\0';
    if (t->encoding == 1) {   // UTF-16LE
        for (u32 i = 0; i + 1 < t->dataSize; i += 2) {
            const u32 cp = (u32)t->data[i] | ((u32)t->data[i + 1] << 8);
            if (cp == 0) break;
            AppendCp(cp);
        }
    } else {                  // UTF-8
        u32 i = 0;
        while (i < t->dataSize) {
            const u8 c = t->data[i];
            if (c == 0) break;
            if (c < 0x80) { AppendCp(c); ++i; }
            else if ((c & 0xE0) == 0xC0 && i + 1 < t->dataSize &&
                     (t->data[i + 1] & 0xC0) == 0x80) {
                AppendCp(((u32)(c & 0x1F) << 6) | (t->data[i + 1] & 0x3F));
                i += 2;
            } else if ((c & 0xF0) == 0xE0 && i + 2 < t->dataSize &&
                       (t->data[i + 1] & 0xC0) == 0x80 &&
                       (t->data[i + 2] & 0xC0) == 0x80) {
                AppendCp(((u32)(c & 0x0F) << 12) |
                         ((u32)(t->data[i + 1] & 0x3F) << 6) |
                         (t->data[i + 2] & 0x3F));
                i += 3;
            } else if ((c & 0xF8) == 0xF0 && i + 3 < t->dataSize &&
                       (t->data[i + 1] & 0xC0) == 0x80 &&
                       (t->data[i + 2] & 0xC0) == 0x80 &&
                       (t->data[i + 3] & 0xC0) == 0x80) {
                AppendCp(((u32)(c & 0x07) << 18) |
                         ((u32)(t->data[i + 1] & 0x3F) << 12) |
                         ((u32)(t->data[i + 2] & 0x3F) << 6) |
                         (t->data[i + 3] & 0x3F));
                i += 4;
            } else {
                AppendCp(0xFFFD);   // malformed lead byte -> '?'
                ++i;
            }
        }
    }
    return g_buf[0] ? g_buf : fallback;
}

} // namespace fnaf
