/* fw_fixed.c - Punto fijo 16.16 solo con enteros.
 * Las tablas se calcularon una vez (seno de 0 a 90 grados y arcotangente de
 * 0 a 1, 256 tramos cada una) y estan escritas aca: no dependen de la libm de
 * la maquina. Entre dos entradas se interpola con enteros. */
#include "fw_internal.h"
#include <stdio.h>

static const int32_t SIN_Q[257] = { 0,402,804,1206,1608,2010,2412,2814,3216,3617,4019,4420,4821,5222,5623,6023,6424,6824,7224,7623,8022,8421,8820,9218,9616,10014,10411,10808,11204,11600,11996,12391,12785,13180,13573,13966,14359,14751,15143,15534,15924,16314,16703,17091,17479,17867,18253,18639,19024,19409,19792,20175,20557,20939,21320,21699,22078,22457,22834,23210,23586,23961,24335,24708,25080,25451,25821,26190,26558,26925,27291,27656,28020,28383,28745,29106,29466,29824,30182,30538,30893,31248,31600,31952,32303,32652,33000,33347,33692,34037,34380,34721,35062,35401,35738,36075,36410,36744,37076,37407,37736,38064,38391,38716,39040,39362,39683,40002,40320,40636,40951,41264,41576,41886,42194,42501,42806,43110,43412,43713,44011,44308,44604,44898,45190,45480,45769,46056,46341,46624,46906,47186,47464,47741,48015,48288,48559,48828,49095,49361,49624,49886,50146,50404,50660,50914,51166,51417,51665,51911,52156,52398,52639,52878,53114,53349,53581,53812,54040,54267,54491,54714,54934,55152,55368,55582,55794,56004,56212,56418,56621,56823,57022,57219,57414,57607,57798,57986,58172,58356,58538,58718,58896,59071,59244,59415,59583,59750,59914,60075,60235,60392,60547,60700,60851,60999,61145,61288,61429,61568,61705,61839,61971,62101,62228,62353,62476,62596,62714,62830,62943,63054,63162,63268,63372,63473,63572,63668,63763,63854,63944,64031,64115,64197,64277,64354,64429,64501,64571,64639,64704,64766,64827,64884,64940,64993,65043,65091,65137,65180,65220,65259,65294,65328,65358,65387,65413,65436,65457,65476,65492,65505,65516,65525,65531,65535,65536 };
static const int32_t ATAN_T[257] = { 0,14668,29335,44001,58666,73329,87990,102648,117304,131955,146603,161246,175884,190517,205144,219765,234379,248986,263585,278177,292760,307334,321899,336454,350999,365534,380058,394570,409070,423558,438034,452496,466945,481380,495801,510207,524598,538973,553333,567676,582003,596312,610605,624879,639135,653372,667591,681790,695970,710129,724268,738387,752484,766560,780613,794645,808654,822641,836604,850544,864460,878352,892219,906062,919879,933671,947438,961178,974893,988580,1002241,1015875,1029481,1043060,1056611,1070133,1083627,1097092,1110529,1123936,1137313,1150661,1163979,1177267,1190524,1203751,1216947,1230111,1243245,1256347,1269417,1282455,1295461,1308435,1321376,1334285,1347161,1360004,1372813,1385590,1398332,1411041,1423717,1436358,1448965,1461538,1474076,1486580,1499049,1511483,1523882,1536246,1548575,1560868,1573127,1585349,1597536,1609687,1621803,1633882,1645926,1657933,1669904,1681839,1693738,1705600,1717426,1729215,1740967,1752683,1764362,1776004,1787610,1799179,1810710,1822205,1833663,1845084,1856467,1867814,1879123,1890396,1901631,1912829,1923990,1935113,1946200,1957249,1968261,1979236,1990173,2001074,2011937,2022763,2033552,2044303,2055018,2065695,2076336,2086939,2097505,2108034,2118526,2128981,2139399,2149780,2160125,2170432,2180703,2190937,2201134,2211295,2221419,2231507,2241558,2251572,2261551,2271492,2281398,2291267,2301101,2310898,2320659,2330384,2340074,2349727,2359345,2368927,2378474,2387985,2397460,2406901,2416306,2425675,2435010,2444310,2453574,2462804,2471999,2481159,2490285,2499376,2508433,2517455,2526443,2535397,2544317,2553203,2562055,2570873,2579658,2588409,2597126,2605811,2614461,2623079,2631664,2640215,2648734,2657220,2665673,2674093,2682482,2690837,2699161,2707452,2715711,2723939,2732134,2740298,2748430,2756531,2764600,2772638,2780644,2788620,2796564,2804478,2812361,2820213,2828035,2835826,2843587,2851318,2859019,2866690,2874330,2881941,2889523,2897075,2904597,2912090,2919554,2926989,2934395,2941772,2949120 };

#define DEG90  (90 * FW_FX_ONE)
#define DEG360 (360 * FW_FX_ONE)

static int32_t sat(int64_t v) { return v > INT32_MAX ? INT32_MAX : v < INT32_MIN ? INT32_MIN : (int32_t)v; }

FW_API int32_t FW_CALL fw_fx_int(int32_t whole) { return sat((int64_t)whole * FW_FX_ONE); }

FW_API int32_t FW_CALL fw_fx_ratio(int32_t num, int32_t den)
{
    if (den == 0) { fw__set_error("fw_fx_ratio: division por cero"); return 0; }
    return sat(((int64_t)num * FW_FX_ONE) / den);
}

FW_API int32_t FW_CALL fw_fx_parse(const char *text)
{
    if (!text) return 0;
    while (*text == ' ') text++;
    int neg = 0;
    if (*text == '-' || *text == '+') neg = *text++ == '-';
    int64_t whole = 0, frac = 0, scale = 1;
    while (*text >= '0' && *text <= '9') { whole = whole * 10 + (*text++ - '0'); if (whole > 40000) whole = 40000; }
    if (*text == '.') {
        text++;
        while (*text >= '0' && *text <= '9') {
            if (scale < 1000000000) { frac = frac * 10 + (*text - '0'); scale *= 10; }
            text++;
        }
    }
    int64_t v = whole * FW_FX_ONE + (frac * FW_FX_ONE + scale / 2) / scale;
    return sat(neg ? -v : v);
}

FW_API int32_t FW_CALL fw_fx_from_float(float value)
{
    double v = (double)value * FW_FX_ONE;
    v += v < 0 ? -0.5 : 0.5;
    return v >= 2147483647.0 ? INT32_MAX : v <= -2147483648.0 ? INT32_MIN : (int32_t)v;
}

FW_API float   FW_CALL fw_fx_to_float(int32_t value) { return (float)((double)value / FW_FX_ONE); }
FW_API int32_t FW_CALL fw_fx_to_int(int32_t value) { return value >= 0 ? value / FW_FX_ONE : -((-(int64_t)value + FW_FX_ONE - 1) / FW_FX_ONE); }
FW_API int32_t FW_CALL fw_fx_round(int32_t value) { return fw_fx_to_int(sat((int64_t)value + FW_FX_HALF)); }

FW_API const char *FW_CALL fw_fx_text(int32_t value, int32_t decimals)
{
    static char buf[48];
    if (decimals < 0) decimals = 0;
    if (decimals > 6) decimals = 6;
    int64_t pow10 = 1;
    for (int32_t i = 0; i < decimals; i++) pow10 *= 10;
    int64_t a = value < 0 ? -(int64_t)value : value;
    int64_t scaled = (a * pow10 + FW_FX_HALF) / FW_FX_ONE;       /* redondeo, mitad hacia afuera */
    int64_t whole = scaled / pow10, frac = scaled % pow10;
    const char *sign = value < 0 && scaled != 0 ? "-" : "";
    if (decimals == 0) snprintf(buf, sizeof buf, "%s%lld", sign, (long long)whole);
    else snprintf(buf, sizeof buf, "%s%lld.%0*lld", sign, (long long)whole, (int)decimals, (long long)frac);
    return buf;
}

/* Corrimientos de negativos: con enteros con signo, >> en los compiladores que
 * usamos (gcc, clang, msvc) es aritmetico; igual se evita: se divide hacia abajo. */
static int64_t floor_div(int64_t a, int64_t b) { int64_t q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }

FW_API int32_t FW_CALL fw_fx_mul(int32_t a, int32_t b) { return sat(floor_div((int64_t)a * b, FW_FX_ONE)); }

FW_API int32_t FW_CALL fw_fx_div(int32_t a, int32_t b)
{
    if (b == 0) { fw__set_error("fw_fx_div: division por cero"); return a >= 0 ? INT32_MAX : INT32_MIN; }
    return sat(((int64_t)a * FW_FX_ONE) / b);
}

FW_API int32_t FW_CALL fw_fx_sqrt(int32_t value)
{
    if (value <= 0) return 0;
    uint64_t n = (uint64_t)value << 16, r = 0, bit = (uint64_t)1 << 62;
    while (bit > n) bit >>= 2;
    while (bit) {
        if (n >= r + bit) { n -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return (int32_t)r;
}

FW_API int32_t FW_CALL fw_fx_lerp(int32_t a, int32_t b, int32_t t) { return sat((int64_t)a + floor_div(((int64_t)b - a) * t, FW_FX_ONE)); }

/* seno de 0..90 grados (r en fijo) con la tabla */
static int32_t quarter(int32_t r)
{
    int64_t pos = (int64_t)r * 256 / 90;                      /* indice en 16.16 */
    int32_t i = (int32_t)(pos >> 16), f = (int32_t)(pos & 0xFFFF);
    if (i >= 256) return SIN_Q[256];
    return SIN_Q[i] + (int32_t)(((int64_t)(SIN_Q[i + 1] - SIN_Q[i]) * f) / FW_FX_ONE);
}

static int32_t wrap360(int32_t deg)
{
    int32_t d = deg % DEG360;
    return d < 0 ? d + DEG360 : d;
}

FW_API int32_t FW_CALL fw_fx_sin(int32_t degrees)
{
    int32_t d = wrap360(degrees), q = d / DEG90, r = d % DEG90;
    switch (q) {
    case 0:  return quarter(r);
    case 1:  return quarter(DEG90 - r);
    case 2:  return -quarter(r);
    default: return -quarter(DEG90 - r);
    }
}

FW_API int32_t FW_CALL fw_fx_cos(int32_t degrees) { return fw_fx_sin(sat((int64_t)degrees + DEG90)); }

static int32_t atan01(int32_t t)                             /* t de 0 a 1 (fijo) -> grados */
{
    int64_t pos = (int64_t)t * 256;
    int32_t i = (int32_t)(pos >> 16), f = (int32_t)(pos & 0xFFFF);
    if (i >= 256) return ATAN_T[256];
    return ATAN_T[i] + (int32_t)(((int64_t)(ATAN_T[i + 1] - ATAN_T[i]) * f) / FW_FX_ONE);
}

FW_API int32_t FW_CALL fw_fx_atan2(int32_t y, int32_t x)
{
    if (x == 0 && y == 0) return 0;
    int64_t ax = x < 0 ? -(int64_t)x : x, ay = y < 0 ? -(int64_t)y : y;
    int32_t base = ay <= ax ? atan01((int32_t)((ay * FW_FX_ONE) / ax))
                            : DEG90 - atan01((int32_t)((ax * FW_FX_ONE) / ay));
    int32_t a;
    if (x >= 0 && y >= 0) a = base;
    else if (x < 0 && y >= 0) a = 180 * FW_FX_ONE - base;
    else if (x < 0) a = 180 * FW_FX_ONE + base;
    else a = DEG360 - base;
    return a >= DEG360 ? a - DEG360 : a;
}

FW_API int32_t FW_CALL fw_fx_angle_diff(int32_t from, int32_t to)
{
    int32_t d = wrap360(sat((int64_t)to - from));
    return d > 180 * FW_FX_ONE ? d - DEG360 : d;
}

FW_API int32_t FW_CALL fw_fx_length(int32_t x, int32_t y)
{
    uint64_t s = (uint64_t)((int64_t)x * x) + (uint64_t)((int64_t)y * y);   /* en 32.32 */
    uint64_t r = 0, bit = (uint64_t)1 << 62;
    while (bit > s) bit >>= 2;
    while (bit) {
        if (s >= r + bit) { s -= r + bit; r = (r >> 1) + bit; }
        else r >>= 1;
        bit >>= 2;
    }
    return r > INT32_MAX ? INT32_MAX : (int32_t)r;
}

FW_API int32_t FW_CALL fw_fx_distance(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    return fw_fx_length(sat((int64_t)x2 - x1), sat((int64_t)y2 - y1));
}

FW_API uint32_t FW_CALL fw_fx_signature(void)
{
    uint32_t h = 2166136261u;
    for (int32_t i = -720; i <= 720; i += 7) {
        int32_t a = fw_fx_ratio(i * 13, 10);
        int32_t v[6] = { fw_fx_sin(a), fw_fx_cos(a), fw_fx_atan2(fw_fx_sin(a), fw_fx_cos(a)),
                         fw_fx_sqrt(a < 0 ? -a : a), fw_fx_mul(a, fw_fx_ratio(7, 3)),
                         fw_fx_div(a, fw_fx_ratio(-5, 4)) };
        for (int32_t k = 0; k < 6; k++)
            for (int32_t b = 0; b < 4; b++) { h ^= (uint32_t)(v[k] >> (b * 8)) & 0xFF; h *= 16777619u; }
    }
    return h;
}
