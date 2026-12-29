/* words_time.c — see words_time.h. */
#include "words_time.h"
#include <string.h>
#include "i18n.h"

static const char *const NL[WT_ROWS] = {
    "HETZISKVIJF", "TIENMAKWART", "OVERMEEVOOR", "HALFZONEENS", "TWEEMAADRIE",
    "VIERVIJFZES", "ZEVENGNEGEN", "ACHTTIENELF", "TWAALFLICHT", "MOOIEDAGUUR",
};
static const char *const EN[WT_ROWS] = {
    "ITKISBHALFW", "AQUARTERTEN", "TWENTYXFIVE", "PASTBTOMOON", "ONETWOTHREE",
    "FOURFIVESIX", "SEVENEIGHTK", "NINEXELEVEN", "TENRTWELVEB", "SUNSOCLOCKS",
};
static const char *const FR[WT_ROWS] = {
    "ILVESTADEUX", "QUATRETROIS", "NEUFUNESEPT", "HUITSIXCINQ", "MIDIXMINUIT",
    "ONZEUHEURES", "MOINSOLEDIX", "ETLQUARTSUR", "VINGTETCINQ", "BONDEMIEAMI",
};

const char *const *wt_grid(int lang) { return lang == LANG_NL ? NL : lang == LANG_EN ? EN : FR; }

typedef struct { const char *const *g; uint16_t *lit; int n; bool bad; } ctx_t;

static void on(ctx_t *c, int row, const char *w)
{
    const char *p = strstr(c->g[row], w);
    if (!p) { c->bad = true; return; }
    c->lit[row] |= (uint16_t)(((1u << strlen(w)) - 1) << (p - c->g[row]));
    c->n++;
}

typedef struct { uint8_t row; const char *w; } word_t;

static void nl(ctx_t *c, int h, int m5)
{
    static const word_t H[12] = { {8,"TWAALF"},{3,"EEN"},{4,"TWEE"},{4,"DRIE"},{5,"VIER"},{5,"VIJF"},
                                  {5,"ZES"},{6,"ZEVEN"},{7,"ACHT"},{6,"NEGEN"},{7,"TIEN"},{7,"ELF"} };
    on(c, 0, "HET"); on(c, 0, "IS");
    switch (m5) {                       /* vijf, tien, kwart ... */
    case 1: case 5: case 7: case 11: on(c, 0, "VIJF"); break;
    case 2: case 4: case 8: case 10: on(c, 1, "TIEN"); break;
    case 3: case 9: on(c, 1, "KWART"); break;
    default: break;
    }
    if (m5 == 1 || m5 == 2 || m5 == 3 || m5 == 7 || m5 == 8) on(c, 2, "OVER");
    if (m5 == 4 || m5 == 5 || m5 >= 9) on(c, 2, "VOOR");
    if (m5 >= 4 && m5 <= 8) on(c, 3, "HALF");
    if (m5 >= 4) h++;                   /* tien voor half drie = 2:20 */
    on(c, H[h % 12].row, H[h % 12].w);
    if (m5 == 0) on(c, 9, "UUR");
}

static void en(ctx_t *c, int h, int m5)
{
    static const word_t H[12] = { {8,"TWELVE"},{4,"ONE"},{4,"TWO"},{4,"THREE"},{5,"FOUR"},{5,"FIVE"},
                                  {5,"SIX"},{6,"SEVEN"},{6,"EIGHT"},{7,"NINE"},{8,"TEN"},{7,"ELEVEN"} };
    on(c, 0, "IT"); on(c, 0, "IS");
    int k = m5 > 6 ? 12 - m5 : m5;
    if (k == 4 || k == 5) on(c, 2, "TWENTY");
    if (k == 1 || k == 5) on(c, 2, "FIVE");
    if (k == 2) on(c, 1, "TEN");
    if (k == 3) { on(c, 1, "A"); on(c, 1, "QUARTER"); }
    if (k == 6) on(c, 0, "HALF");
    if (m5 >= 1 && m5 <= 6) on(c, 3, "PAST");
    if (m5 > 6) { on(c, 3, "TO"); h++; }
    on(c, H[h % 12].row, H[h % 12].w);
    if (m5 == 0) on(c, 9, "OCLOCK");
}

static void fr(ctx_t *c, int h, int m5)
{
    static const word_t H[12] = { {0,""},{2,"UNE"},{0,"DEUX"},{1,"TROIS"},{1,"QUATRE"},{3,"CINQ"},
                                  {3,"SIX"},{2,"SEPT"},{3,"HUIT"},{2,"NEUF"},{4,"DIX"},{5,"ONZE"} };
    on(c, 0, "IL"); on(c, 0, "EST");
    if (m5 > 6) h++;
    h %= 24;
    if (h == 0) on(c, 4, "MINUIT");
    else if (h == 12) on(c, 4, "MIDI");
    else {
        on(c, H[h % 12].row, H[h % 12].w);
        on(c, 5, h % 12 == 1 ? "HEURE" : "HEURES");
    }
    if (m5 > 6) on(c, 6, "MOINS");
    switch (m5 > 6 ? 12 - m5 : m5) {
    case 1: on(c, 8, "CINQ"); break;
    case 2: on(c, 6, "DIX"); break;
    case 3: on(c, m5 > 6 ? 6 : 7, m5 > 6 ? "LE" : "ET"); on(c, 7, "QUART"); break;
    case 4: on(c, 8, "VINGT"); break;
    case 5: on(c, 8, "VINGT"); on(c, 8, "CINQ"); break;
    case 6: on(c, 7, "ET"); on(c, 9, h == 0 || h == 12 ? "DEMI" : "DEMIE"); break;
    default: break;
    }
}

int wt_light(int lang, int hour, int min, uint16_t lit[WT_ROWS])
{
    memset(lit, 0, WT_ROWS * sizeof(lit[0]));
    ctx_t c = { .g = wt_grid(lang), .lit = lit };
    (lang == LANG_NL ? nl : lang == LANG_EN ? en : fr)(&c, hour, min / 5);
    return c.bad ? 0 : c.n;
}
