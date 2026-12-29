/* Word clock: every minute of the day lights words that exist in the grid. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "words_time.h"
#include "i18n.h"

static char *say(int lang, int h, int m)
{
    static char b[WT_ROWS * (WT_COLS + 2)];
    uint16_t lit[WT_ROWS];
    int n = 0;
    assert(wt_light(lang, h, m, lit) >= 3);
    for (int r = 0; r < WT_ROWS; r++)
        for (int c = 0; c < WT_COLS; c++)
            if (lit[r] >> c & 1) {
                b[n++] = wt_grid(lang)[r][c];
                if (c == WT_COLS - 1 || !(lit[r] >> (c + 1) & 1)) b[n++] = ' ';
            }
    b[n ? n - 1 : 0] = 0;
    return b;
}

#define IS(l, h, m, t) do { char *s = say(l, h, m); if (strcmp(s, t)) { printf("%d:%02d « %s » != « %s »\n", h, m, s, t); return 1; } } while (0)

int main(int argc, char **argv)
{
    (void)argv;
    for (int l = 0; l < LANG_COUNT; l++) {
        for (int r = 0; r < WT_ROWS; r++) assert(strlen(wt_grid(l)[r]) == WT_COLS);
        for (int t = 0; t < 1440; t++) say(l, t / 60, t % 60);
        if (argc > 1) for (int m = 0; m < 60; m += 5) printf("%s\n", say(l, 14, m));
    }
    IS(LANG_NL, 9, 45, "HET IS KWART VOOR TIEN");
    IS(LANG_NL, 14, 20, "HET IS TIEN VOOR HALF DRIE");
    IS(LANG_NL, 14, 35, "HET IS VIJF OVER HALF DRIE");
    IS(LANG_NL, 0, 0, "HET IS TWAALF UUR");
    IS(LANG_NL, 23, 59, "HET IS VIJF VOOR TWAALF");
    IS(LANG_NL, 12, 30, "HET IS HALF EEN");
    IS(LANG_EN, 9, 45, "IT IS AQUARTER TO TEN");
    IS(LANG_EN, 9, 25, "IT IS TWENTY FIVE PAST NINE");
    IS(LANG_EN, 23, 35, "IT IS TWENTY FIVE TO TWELVE");
    IS(LANG_EN, 9, 30, "IT IS HALF PAST NINE");
    IS(LANG_FR, 1, 0, "IL EST UNE HEURE");
    IS(LANG_FR, 9, 45, "IL EST DIX HEURES MOINS LE QUART");
    IS(LANG_FR, 12, 30, "IL EST MIDI ET DEMI");
    IS(LANG_FR, 23, 40, "IL EST MINUIT MOINS VINGT");
    IS(LANG_FR, 17, 5, "IL EST CINQ HEURES CINQ");
    printf("Mots : OK\n");
    return 0;
}
