/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
 *
 * `Float128`, IEEE 754 binary128, in software (spec 2026-12-19-elya-float128).
 * A value is a heap object of three words, [tag][low][high], its 128 bits
 * (sign, 15 exponent bits, 112 fraction bits) in the last two; the tag is the
 * string's, so nothing in it is traced. Every operation rounds to nearest,
 * ties to even, as the standard says; no library is used, so a Windows build
 * (whose C library has no binary128) gives the same bits as a Linux one.
 *
 * Inside, a finite nonzero value is (sign, e, sig): the biased exponent and a
 * significand whose leading one is at bit 124, the twelve bits below the
 * 113 the format keeps being round bits, the lowest of them sticky. Needs a
 * compiler with `unsigned __int128` (every 64-bit target, and wasm32);
 * elsewhere each operation stops the program by name. */

#if defined(__SIZEOF_INT128__)

typedef unsigned __int128 u128;

#define F128_FRAC_BITS 112
#define F128_EXP_MAX 0x7fff
#define F128_BIAS 16383
#define F128_LEAD 124

static u128 f128_bits(void *p) {
    const int64_t *w = (const int64_t *)p;
    return ((u128)(uint64_t)w[2] << 64) | (uint64_t)w[1];
}

static void *f128_box(int64_t tag, u128 v) {
    int64_t *p = (int64_t *)elya_alloc(3);
    p[0] = tag;
    p[1] = (int64_t)(uint64_t)v;
    p[2] = (int64_t)(uint64_t)(v >> 64);
    return p;
}

static u128 f128_frac_mask(void) { return ((u128)1 << F128_FRAC_BITS) - 1; }
static u128 f128_inf(int sign) { return ((u128)sign << 127) | ((u128)F128_EXP_MAX << F128_FRAC_BITS); }
static u128 f128_nan(void) { return ((u128)F128_EXP_MAX << F128_FRAC_BITS) | ((u128)1 << (F128_FRAC_BITS - 1)); }

static int f128_is_nan(u128 v) {
    return ((int)(v >> F128_FRAC_BITS) & F128_EXP_MAX) == F128_EXP_MAX && (v & f128_frac_mask()) != 0;
}
static int f128_is_inf(u128 v) {
    return ((int)(v >> F128_FRAC_BITS) & F128_EXP_MAX) == F128_EXP_MAX && (v & f128_frac_mask()) == 0;
}
static int f128_is_zero(u128 v) { return (v << 1) == 0; }

/* Shifts right, any bit shifted out kept in the lowest bit (sticky). */
static u128 f128_shr_sticky(u128 x, int n) {
    if (n <= 0) return x;
    if (n >= 128) return x != 0;
    return (x >> n) | ((x & (((u128)1 << n) - 1)) != 0);
}

static int f128_top_bit(u128 x) {
    int n = 0;
    uint64_t hi = (uint64_t)(x >> 64);
    if (hi) { x = hi; n = 64; }
    uint64_t lo = (uint64_t)x;
    while (lo >>= 1) n++;
    return n;
}

/* A finite nonzero value, unpacked: its sign, biased exponent and its
 * significand with the leading one at bit 124 (a subnormal normalised, its
 * exponent going below 1). */
static void f128_unpack(u128 v, int *sign, int *e, u128 *sig) {
    *sign = (int)(v >> 127);
    int ex = (int)(v >> F128_FRAC_BITS) & F128_EXP_MAX;
    u128 f = v & f128_frac_mask();
    if (ex == 0) {
        int top = f128_top_bit(f);
        *e = 1 - (F128_FRAC_BITS - top);
        *sig = f << (F128_LEAD - top);
    } else {
        *e = ex;
        *sig = (f | ((u128)1 << F128_FRAC_BITS)) << (F128_LEAD - F128_FRAC_BITS);
    }
}

/* Rounds (sign, e, sig) to the format: `sig`'s leading one at bit 124, or
 * zero. A result below the normal range is shifted into a subnormal first,
 * so it is rounded once, where the format keeps it. */
static u128 f128_round_pack(int sign, int e, u128 sig) {
    if (sig == 0) return (u128)sign << 127;
    if (e <= 0) {
        sig = f128_shr_sticky(sig, 1 - e);
        e = 0;
    }
    unsigned rbits = (unsigned)(sig & 0xfff);
    sig >>= 12;
    if (rbits > 0x800 || (rbits == 0x800 && (sig & 1))) sig++;
    if (e == 0) {
        if (sig >> F128_FRAC_BITS) e = 1; /* rounded up into the normals */
    } else if (sig >> (F128_FRAC_BITS + 1)) {
        sig >>= 1;
        e++;
    }
    if (e >= F128_EXP_MAX) return f128_inf(sign);
    return ((u128)sign << 127) | ((u128)e << F128_FRAC_BITS) | (sig & f128_frac_mask());
}

/* Puts any nonzero magnitude's leading one at bit 124, `e` following. */
static void f128_normalise(int *e, u128 *sig) {
    int top = f128_top_bit(*sig);
    if (top > F128_LEAD) {
        *sig = f128_shr_sticky(*sig, top - F128_LEAD);
        *e += top - F128_LEAD;
    } else if (top < F128_LEAD) {
        *sig <<= F128_LEAD - top;
        *e -= F128_LEAD - top;
    }
}

static u128 f128_add_bits(u128 a, u128 b) {
    if (f128_is_nan(a) || f128_is_nan(b)) return f128_nan();
    int sa = (int)(a >> 127), sb = (int)(b >> 127);
    if (f128_is_inf(a)) return (f128_is_inf(b) && sa != sb) ? f128_nan() : a;
    if (f128_is_inf(b)) return b;
    if (f128_is_zero(a) && f128_is_zero(b)) return (u128)(sa & sb) << 127;
    if (f128_is_zero(a)) return b;
    if (f128_is_zero(b)) return a;
    int ea, eb;
    u128 ma, mb;
    f128_unpack(a, &sa, &ea, &ma);
    f128_unpack(b, &sb, &eb, &mb);
    /* a is the larger magnitude */
    if (eb > ea || (eb == ea && mb > ma)) {
        int ts = sa; sa = sb; sb = ts;
        int te = ea; ea = eb; eb = te;
        u128 tm = ma; ma = mb; mb = tm;
    }
    mb = f128_shr_sticky(mb, ea - eb);
    int e = ea;
    u128 m;
    if (sa == sb) {
        m = ma + mb; /* below 2^126: no overflow */
    } else {
        m = ma - mb;
        if (m == 0) return 0; /* x - x is +0 */
    }
    f128_normalise(&e, &m);
    return f128_round_pack(sa, e, m);
}

/* 113 by 113 bits, into 256: (hi, lo). */
static void f128_mul_wide(u128 a, u128 b, u128 *hi, u128 *lo) {
    uint64_t a0 = (uint64_t)a, a1 = (uint64_t)(a >> 64);
    uint64_t b0 = (uint64_t)b, b1 = (uint64_t)(b >> 64);
    u128 p00 = (u128)a0 * b0, p01 = (u128)a0 * b1, p10 = (u128)a1 * b0, p11 = (u128)a1 * b1;
    u128 mid = (p00 >> 64) + (uint64_t)p01 + (uint64_t)p10;
    *lo = (mid << 64) | (uint64_t)p00;
    *hi = p11 + (p01 >> 64) + (p10 >> 64) + (mid >> 64);
}

static u128 f128_mul_bits(u128 a, u128 b) {
    if (f128_is_nan(a) || f128_is_nan(b)) return f128_nan();
    int sign = (int)((a ^ b) >> 127);
    if (f128_is_inf(a) || f128_is_inf(b)) {
        if (f128_is_zero(a) || f128_is_zero(b)) return f128_nan();
        return f128_inf(sign);
    }
    if (f128_is_zero(a) || f128_is_zero(b)) return (u128)sign << 127;
    int s, ea, eb;
    u128 ma, mb;
    f128_unpack(a, &s, &ea, &ma);
    f128_unpack(b, &s, &eb, &mb);
    ma >>= 12; /* the 113 significant bits, leading at 112 */
    mb >>= 12;
    u128 hi, lo;
    f128_mul_wide(ma, mb, &hi, &lo);
    /* The product's leading one is at bit 224 or 225 of (hi, lo). Take the
     * top as a 128-bit value: bits 225..98, the rest sticky. */
    u128 top = (hi << 30) | (lo >> 98);
    if ((lo & (((u128)1 << 98) - 1)) != 0) top |= 1;
    /* With the product's leading one at 224, top's is at 126 and the
     * biased exponent is ea + eb - bias: normalising to 124 adds the 2 back
     * (and 3 for a leading one at 225, the product being twice as large). */
    int e = ea + eb - F128_BIAS - 2;
    f128_normalise(&e, &top);
    return f128_round_pack(sign, e, top);
}

static u128 f128_div_bits(u128 a, u128 b) {
    if (f128_is_nan(a) || f128_is_nan(b)) return f128_nan();
    int sign = (int)((a ^ b) >> 127);
    if (f128_is_inf(a)) return f128_is_inf(b) ? f128_nan() : f128_inf(sign);
    if (f128_is_inf(b)) return (u128)sign << 127;
    if (f128_is_zero(b)) return f128_is_zero(a) ? f128_nan() : f128_inf(sign);
    if (f128_is_zero(a)) return (u128)sign << 127;
    int s, ea, eb;
    u128 ma, mb;
    f128_unpack(a, &s, &ea, &ma);
    f128_unpack(b, &s, &eb, &mb);
    ma >>= 12;
    mb >>= 12;
    int e = ea - eb + F128_BIAS;
    if (ma < mb) { ma <<= 1; e--; }
    /* ma / mb in [1, 2): 125 quotient bits, leading at 124, then sticky. */
    u128 q = 0, r = ma;
    for (int i = F128_LEAD; i >= 0; i--) {
        if (r >= mb) { r -= mb; q |= (u128)1 << i; }
        r <<= 1;
    }
    if (r) q |= 1;
    return f128_round_pack(sign, e, q);
}

static u128 f128_sqrt_bits(u128 a) {
    if (f128_is_nan(a)) return f128_nan();
    if (f128_is_zero(a)) return a;
    if (a >> 127) return f128_nan();
    if (f128_is_inf(a)) return a;
    int s, e;
    u128 m;
    f128_unpack(a, &s, &e, &m);
    m >>= 12;               /* 113 bits, value m * 2^(E - 112), E = e - bias */
    int E = e - F128_BIAS;
    if (E & 1) { m <<= 1; E--; }
    /* The radicand m * 2^136, below 2^250, as (hi, 0): its root, 125 bits
     * with the leading one at 124, digit by digit, two radicand bits each. */
    u128 hi = m << 8, res = 0, rem = 0;
    for (int k = 124; k >= 0; k--) {
        int b1 = 2 * k + 1, b0 = 2 * k;
        unsigned two = (unsigned)(((b1 >= 128 ? (hi >> (b1 - 128)) : 0) & 1) << 1)
                     | (unsigned)((b0 >= 128 ? (hi >> (b0 - 128)) : 0) & 1);
        rem = (rem << 2) | two;
        u128 trial = (res << 2) | 1;
        if (rem >= trial) { rem -= trial; res = (res << 1) | 1; } else { res <<= 1; }
    }
    if (rem) res |= 1;
    return f128_round_pack(0, E / 2 + F128_BIAS, res);
}

static int f128_cmp(u128 a, u128 b) {
    /* both not NaN: -1, 0, 1 */
    if (f128_is_zero(a) && f128_is_zero(b)) return 0;
    int sa = (int)(a >> 127), sb = (int)(b >> 127);
    if (sa != sb) return sa ? -1 : 1;
    u128 ma = a & ~((u128)1 << 127), mb = b & ~((u128)1 << 127);
    if (ma == mb) return 0;
    int less = ma < mb;
    return (less ^ sa) ? -1 : 1;
}

static u128 f128_of_double_bits(uint64_t u) {
    int sign = (int)(u >> 63);
    int ex = (int)(u >> 52) & 0x7ff;
    uint64_t f = u & UINT64_C(0xfffffffffffff);
    if (ex == 0x7ff) return f ? f128_nan() : f128_inf(sign);
    if (ex == 0 && f == 0) return (u128)sign << 127;
    u128 sig = ex ? (f | (UINT64_C(1) << 52)) : f;
    /* value = sig * 2^((ex or 1) - 1075); its leading one at `top`. */
    int top = f128_top_bit(sig);
    int e = (ex ? ex : 1) - 1075 + top + F128_BIAS;
    return f128_round_pack(sign, e, sig << (F128_LEAD - top));
}

/* The nearest double, ties to even, through its subnormals. */
static uint64_t f128_to_double_bits(u128 v) {
    int sign = (int)(v >> 127);
    if (f128_is_nan(v)) return UINT64_C(0x7ff8000000000000);
    if (f128_is_inf(v)) return ((uint64_t)sign << 63) | UINT64_C(0x7ff0000000000000);
    if (f128_is_zero(v)) return (uint64_t)sign << 63;
    int s, e;
    u128 m;
    f128_unpack(v, &s, &e, &m);
    int de = e - F128_BIAS + 1023;
    if (de <= 0) {
        m = f128_shr_sticky(m, 1 - de);
        de = 0;
    }
    /* leading at 124; a double keeps 53 bits: round at bit 72 */
    u128 rmask = ((u128)1 << 72) - 1, half = (u128)1 << 71;
    u128 rb = m & rmask;
    uint64_t sig = (uint64_t)(m >> 72);
    if (rb > half || (rb == half && (sig & 1))) sig++;
    if (de == 0) {
        if (sig >> 52) de = 1;
    } else if (sig >> 53) {
        sig >>= 1;
        de++;
    }
    if (de >= 0x7ff) return ((uint64_t)sign << 63) | UINT64_C(0x7ff0000000000000);
    return ((uint64_t)sign << 63) | ((uint64_t)de << 52) | (sig & UINT64_C(0xfffffffffffff));
}

static u128 f128_of_int_bits(int64_t i) {
    if (i == 0) return 0;
    int sign = i < 0;
    u128 mag = sign ? (u128)(-(uint64_t)i) : (u128)(uint64_t)i;
    int top = f128_top_bit(mag);
    /* value = mag = 2^top * 1.xxx: exponent bias + top */
    return f128_round_pack(sign, F128_BIAS + top, mag << (F128_LEAD - top));
}

/* ---- Exact decimals, for the shortest text (F6) -------------------------
 * A nonnegative integer as 32-bit limbs, least significant first. */
typedef struct { uint32_t *w; int n, cap; } f128_big;

/* No allocator below the runtime's own heap: the work space is static
 * (one conversion at a time; the runtime is single-threaded). Five numbers
 * of 1,320 limbs: 5^16496 is under 38,400 bits, 2^16384 under 16,500. */
#define F128_LIMBS 1320
static uint32_t f128_space[5][F128_LIMBS];
static void f128_big_init(f128_big *b, int slot) {
    b->w = f128_space[slot];
    b->n = 0;
    b->cap = F128_LIMBS;
}
static void f128_big_of(f128_big *b, u128 v, int slot) {
    f128_big_init(b, slot);
    while (v) { b->w[b->n++] = (uint32_t)v; v >>= 32; }
}
static void f128_big_trim(f128_big *b) { while (b->n && !b->w[b->n - 1]) b->n--; }
static void f128_big_mul_small(f128_big *b, uint32_t m) {
    uint64_t carry = 0;
    for (int i = 0; i < b->n; i++) {
        uint64_t t = (uint64_t)b->w[i] * m + carry;
        b->w[i] = (uint32_t)t;
        carry = t >> 32;
    }
    if (carry) b->w[b->n++] = (uint32_t)carry;
}
static void f128_big_shl(f128_big *b, int k) {
    int words = k / 32, bits = k % 32;
    if (b->n == 0) return;
    for (int i = b->n - 1; i >= 0; i--) b->w[i + words] = b->w[i];
    for (int i = 0; i < words; i++) b->w[i] = 0;
    b->n += words;
    if (bits) {
        uint32_t carry = 0;
        for (int i = words; i < b->n; i++) {
            uint32_t t = b->w[i];
            b->w[i] = (t << bits) | carry;
            carry = t >> (32 - bits);
        }
        if (carry) b->w[b->n++] = carry;
    }
}
/* Divides by 10; answers the remainder. */
static unsigned f128_big_div10(f128_big *b) {
    uint64_t r = 0;
    for (int i = b->n - 1; i >= 0; i--) {
        uint64_t t = (r << 32) | b->w[i];
        b->w[i] = (uint32_t)(t / 10);
        r = t % 10;
    }
    f128_big_trim(b);
    return (unsigned)r;
}
static void f128_big_add_small(f128_big *b, uint32_t a) {
    uint64_t carry = a;
    for (int i = 0; carry && i < b->n; i++) {
        uint64_t t = (uint64_t)b->w[i] + carry;
        b->w[i] = (uint32_t)t;
        carry = t >> 32;
    }
    if (carry) b->w[b->n++] = (uint32_t)carry;
}
static void f128_big_sub_one(f128_big *b) {
    for (int i = 0; i < b->n; i++) {
        if (b->w[i]--) break;
    }
    f128_big_trim(b);
}
static int f128_big_cmp(const f128_big *a, const f128_big *b) {
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->w[i] != b->w[i]) return a->w[i] < b->w[i] ? -1 : 1;
    return 0;
}
static int f128_big_is_zero_mod10(const f128_big *b) {
    uint64_t r = 0;
    for (int i = b->n - 1; i >= 0; i--) r = ((r << 32) | b->w[i]) % 10;
    return r == 0;
}
static void f128_big_copy(f128_big *to, const f128_big *from) {
    to->n = from->n;
    for (int i = 0; i < from->n; i++) to->w[i] = from->w[i];
}

/* The value grid * 2^e (e < 0 makes it grid * 5^-e at the decimal
 * exponent e): into the big integer `b`, answering the decimal exponent. */
static int f128_scale(f128_big *b, int e) {
    if (e >= 0) { f128_big_shl(b, e); return 0; }
    for (int i = 0; i < -e; i++) f128_big_mul_small(b, 5);
    return e;
}

/* At most 36 digits are needed to read back; the room is for safety. */
#define F128_DIGITS 64
/* The longest text: a sign, "0.", 4,965 zeros before a subnormal's digits,
 * or 4,933 digits of the largest finite value, a point and a zero. */
#define F128_TEXT 5100
/* The shortest digits that read back as `v` (finite, nonzero): the same
 * search as float_fmt.c's fmt_shortest, on exact big integers. Writes the
 * digits and the decimal exponent of the last one; answers the count. */
static size_t f128_shortest(u128 v, char **digits, int *dexp) {
    int ex = (int)(v >> F128_FRAC_BITS) & F128_EXP_MAX;
    u128 f = v & f128_frac_mask();
    u128 sig = ex ? (f | ((u128)1 << F128_FRAC_BITS)) : f;
    int e = (ex ? ex : 1) - F128_BIAS - F128_FRAC_BITS - 2;
    int tight = f == 0 && ex > 1;
    int even = (sig & 1) == 0;
    u128 center = sig * 4;
    f128_big C, L, H, T, H2;
    f128_big_of(&C, center, 0);
    f128_big_of(&L, center - (tight ? 1 : 2), 1);
    f128_big_of(&H, center + 2, 2);
    f128_big_init(&T, 3);
    f128_big_init(&H2, 4);
    int d = f128_scale(&C, e);
    f128_scale(&L, e);
    f128_scale(&H, e);
    /* [L, H] closed when the significand is even, else open */
    if (!even) { f128_big_add_small(&L, 1); f128_big_sub_one(&H); }
    /* Coarsen while the interval still holds a multiple of ten: n is the
     * center, rounded half up on its first discarded digit. */
    int up = 0;
    for (;;) {
        /* next_low = ceil(L / 10), next_high = floor(H / 10) */
        f128_big_copy(&T, &L);
        int exact = f128_big_is_zero_mod10(&T);
        f128_big_div10(&T);
        if (!exact) f128_big_add_small(&T, 1);
        f128_big_copy(&H2, &H);
        f128_big_div10(&H2);
        if (f128_big_cmp(&T, &H2) > 0) break;
        unsigned r = f128_big_div10(&C);
        up = r >= 5;
        f128_big_copy(&L, &T);
        f128_big_copy(&H, &H2);
        d++;
    }
    if (up) f128_big_add_small(&C, 1);
    /* clamp into [L, H] */
    if (f128_big_cmp(&C, &L) < 0) f128_big_copy(&C, &L);
    if (f128_big_cmp(&C, &H) > 0) f128_big_copy(&C, &H);
    static char out[F128_DIGITS];
    size_t count = 0;
    do {
        out[count++] = (char)('0' + f128_big_div10(&C));
    } while (C.n && count < F128_DIGITS);
    /* reverse⁠​‌​​​‌​‌​‌‌​‌‌​​​‌‌‌​‌‌​​‌‌​‌​​‌​‌‌​‌‌‌​​​‌​​​​​​‌​​​‌​‌​‌‌​‌‌​​​‌‌​​​​‌​‌‌​‌​‌‌​‌‌​‌​‌‌​‌‌​​​​‌​‌‌‌​‌​​​‌‌‌​‌​​​‌‌‌​‌​‌⁠ */
    for (size_t i = 0; i < count / 2; i++) { char t = out[i]; out[i] = out[count - 1 - i]; out[count - 1 - i] = t; }
    *digits = out;
    *dexp = d;
    return count;
}

void *elya_f128_of_float(int64_t tag, int64_t bits) { return f128_box(tag, f128_of_double_bits((uint64_t)bits)); }
int64_t elya_f128_to_float(void *a) { return (int64_t)f128_to_double_bits(f128_bits(a)); }
void *elya_f128_of_int(int64_t tag, int64_t i) { return f128_box(tag, f128_of_int_bits(i)); }
void *elya_f128_add(int64_t tag, void *a, void *b) { return f128_box(tag, f128_add_bits(f128_bits(a), f128_bits(b))); }
void *elya_f128_sub(int64_t tag, void *a, void *b) { return f128_box(tag, f128_add_bits(f128_bits(a), f128_bits(b) ^ ((u128)1 << 127))); }
void *elya_f128_mul(int64_t tag, void *a, void *b) { return f128_box(tag, f128_mul_bits(f128_bits(a), f128_bits(b))); }
void *elya_f128_div(int64_t tag, void *a, void *b) { return f128_box(tag, f128_div_bits(f128_bits(a), f128_bits(b))); }
void *elya_f128_sqrt(int64_t tag, void *a) { return f128_box(tag, f128_sqrt_bits(f128_bits(a))); }
void *elya_f128_neg(int64_t tag, void *a) { return f128_box(tag, f128_bits(a) ^ ((u128)1 << 127)); }
int64_t elya_f128_lt(void *a, void *b) {
    u128 x = f128_bits(a), y = f128_bits(b);
    return !f128_is_nan(x) && !f128_is_nan(y) && f128_cmp(x, y) < 0;
}
int64_t elya_f128_le(void *a, void *b) {
    u128 x = f128_bits(a), y = f128_bits(b);
    return !f128_is_nan(x) && !f128_is_nan(y) && f128_cmp(x, y) <= 0;
}
int64_t elya_f128_eq(void *a, void *b) {
    u128 x = f128_bits(a), y = f128_bits(b);
    return !f128_is_nan(x) && !f128_is_nan(y) && f128_cmp(x, y) == 0;
}
/* The 64 bits of each half, for tests and for the curious: `high` holds the
 * sign and the exponent. */
int64_t elya_f128_high(void *a) { return ((const int64_t *)a)[2]; }
int64_t elya_f128_low(void *a) { return ((const int64_t *)a)[1]; }
void *elya_f128_of_halves(int64_t tag, int64_t hi, int64_t lo) {
    return f128_box(tag, ((u128)(uint64_t)hi << 64) | (uint64_t)lo);
}

/* `float128.to_string`: the shortest digits that read back as the value,
 * written as `float.to_string` writes a Float (a point, no exponent; `.0`
 * when whole; `nan`, `inf`, `-inf`). */
void *elya_f128_to_string(int64_t tag, void *a) {
    u128 v = f128_bits(a);
    if (f128_is_nan(v)) return elya_str_lit(tag, "nan", 3);
    int neg = (int)(v >> 127);
    if (f128_is_inf(v)) return neg ? elya_str_lit(tag, "-inf", 4) : elya_str_lit(tag, "inf", 3);
    if (f128_is_zero(v)) return neg ? elya_str_lit(tag, "-0.0", 4) : elya_str_lit(tag, "0.0", 3);
    char *dg;
    int d;
    size_t count = f128_shortest(v, &dg, &d);
    int point = (int)count + d;
    static char out[F128_TEXT];
    size_t pos = 0;
    if (neg) out[pos++] = '-';
    if (point <= 0) {
        out[pos++] = '0'; out[pos++] = '.';
        for (int i = point; i < 0; ++i) out[pos++] = '0';
    }
    for (size_t i = 0; i < count; ++i) {
        if (i && (int)i == point) out[pos++] = '.';
        out[pos++] = dg[i];
    }
    for (int i = 0; i < d; ++i) out[pos++] = '0';
    if (point >= (int)count) { out[pos++] = '.'; out[pos++] = '0'; }
    return elya_str_lit(tag, out, (int64_t)pos);
}

#else

static void f128_missing(void) {
    rt_puts(2, "elya: Float128 is not available on this target\n");
    elya_platform_exit(1);
}
void *elya_f128_of_float(int64_t tag, int64_t bits) { (void)tag; (void)bits; f128_missing(); return 0; }
int64_t elya_f128_to_float(void *a) { (void)a; f128_missing(); return 0; }
void *elya_f128_of_int(int64_t tag, int64_t i) { (void)tag; (void)i; f128_missing(); return 0; }
void *elya_f128_add(int64_t tag, void *a, void *b) { (void)tag; (void)a; (void)b; f128_missing(); return 0; }
void *elya_f128_sub(int64_t tag, void *a, void *b) { (void)tag; (void)a; (void)b; f128_missing(); return 0; }
void *elya_f128_mul(int64_t tag, void *a, void *b) { (void)tag; (void)a; (void)b; f128_missing(); return 0; }
void *elya_f128_div(int64_t tag, void *a, void *b) { (void)tag; (void)a; (void)b; f128_missing(); return 0; }
void *elya_f128_sqrt(int64_t tag, void *a) { (void)tag; (void)a; f128_missing(); return 0; }
void *elya_f128_neg(int64_t tag, void *a) { (void)tag; (void)a; f128_missing(); return 0; }
int64_t elya_f128_lt(void *a, void *b) { (void)a; (void)b; f128_missing(); return 0; }
int64_t elya_f128_le(void *a, void *b) { (void)a; (void)b; f128_missing(); return 0; }
int64_t elya_f128_eq(void *a, void *b) { (void)a; (void)b; f128_missing(); return 0; }
int64_t elya_f128_high(void *a) { (void)a; f128_missing(); return 0; }
int64_t elya_f128_low(void *a) { (void)a; f128_missing(); return 0; }
void *elya_f128_of_halves(int64_t tag, int64_t hi, int64_t lo) { (void)tag; (void)hi; (void)lo; f128_missing(); return 0; }
void *elya_f128_to_string(int64_t tag, void *a) { (void)tag; (void)a; f128_missing(); return 0; }

#endif
