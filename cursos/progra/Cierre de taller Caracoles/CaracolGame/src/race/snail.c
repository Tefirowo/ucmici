#include "race/snail.h"

static const SnailInfo SNAILS[NUM_CARACOLES] = {
    { "Turbo",            "Veloz pero distra\xC3\xAD" "do",     "Verde",    {  60, 180,  75 }, "Turbo"     },
    { "Rayo",             "Met\xC3\xB3" "dico y constante",  "Azul",     {  50, 110, 230 }, "Rayo"      },
    { "Chispa",           "Peque\xC3\xB1o pero valiente",    "Amarillo", { 250, 210,  40 }, "Chispa"    },
    { "Bomb\xC3\xB3n",    "Tranquilo y resistente",          "Rosa",     { 245, 140, 190 }, "Bombon"    },
    { "Rel\xC3\xA1mpago", "Impulsivo y competitivo",         "Rojo",     { 230,  45,  50 }, "Relampago" }
};

const SnailInfo *snail_info(int id)
{
    if (id < 0 || id >= NUM_CARACOLES) return 0;
    return &SNAILS[id];
}
