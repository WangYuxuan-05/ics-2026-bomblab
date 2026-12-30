#include "defuser.h"

#include <inttypes.h>
#include <stdio.h>

#define MAX_FIELDS 8

/*
 * 把 values 中的 count 个整数写成一行“空格分隔的无符号十进制整数”，存入 out。
 * 成功返回 0；count 为 0（还没有实现）、snprintf 出错或结果被截断时返回非零。
 */
static int write_answer(char *out, size_t cap, const uint32_t *values, size_t count) {
    size_t used = 0;
    for (size_t i = 0; i < count; ++i) {
        int size = snprintf(out + used, cap - used, "%s%" PRIu32, i ? " " : "", values[i]);
        if (size < 0 || (size_t)size >= cap - used) return 1;
        used += (size_t)size;
    }
    return count == 0;
}

int solve_phase_1(uint64_t challenge, char *out, size_t cap) {
    uint32_t values[MAX_FIELDS] = {0};
    size_t count = 0;

    uint32_t H = (uint32_t)(challenge >> 32);
    uint32_t M = (uint32_t)(challenge >> 16);
    uint32_t L = (uint32_t)challenge;

    uint32_t s1 = (5U * H + M) ^ 0xf122U;
    uint32_t s0 = 5U * (L - H) + 0x14d7U;

    values[0] = 2U * s0 + (s1 ^ 0x13f7U);
    count = 1;

    return write_answer(out, cap, values, count);
}


int solve_phase_2(uint64_t challenge, char *out, size_t cap) {
    uint32_t values[MAX_FIELDS] = {0};

    values[0] = 3 * ((challenge >> 2) & 31);

    for (size_t i = 1; i < 6; i++) {
        values[i] = 3 * (values[i - 1] + i)
                    - ((challenge >> (10 + 4 * (i - 1))) & 15);
    }

    size_t count = 6;

    return write_answer(out, cap, values, count);
}


int solve_phase_3(uint64_t challenge, char *out, size_t cap) {
    uint32_t values[MAX_FIELDS] = {0};
    size_t count = 0;

    uint32_t selector = (uint32_t)(challenge & 7U);
    uint32_t x = (uint32_t)(challenge >> 32) ^
                 (uint32_t)(challenge >> 3);

    values[0] = selector;

    switch (selector) {
        case 0:
            values[1] = 3U * x + 0x3e4cU;
            break;
        case 1:
            values[1] = (2U * x) ^ 0x47d2U;
            break;
        case 2:
            values[1] = 5U * x + 0x12da4U;
            break;
        case 3:
            values[1] = 5U * x + 0xab29U;
            break;
        case 4:
            values[1] = (2U * x) ^ 0x5fe7U;
            break;
        case 5:
            values[1] = (x ^ 0xddfU) + (x >> 1);
            break;
        case 6:
            values[1] = (x ^ 0xdd66U) + (x >> 1);
            break;
        case 7:
            values[1] = 5U * x + 0x40592U;
            break;
        default:
            return 1;
    }

    count = 2;
    return write_answer(out, cap, values, count);
}

static uint32_t p4_walk(uint32_t target,
                        uint32_t low,
                        uint32_t high,
                        uint32_t salt) {
    uint32_t mid = low + (high - low) / 2U;

    if (target == mid) {
        return (mid + 0xf1U) ^ salt;
    }

    if (target > mid) {
        uint32_t r = p4_walk(target, mid + 1U, high, salt);
        r = r * 5U;
        r ^= (mid + salt);
        r ^= 0xeU;
        return r;
    } else {
        uint32_t r = p4_walk(target, low, mid - 1U, salt);
        r = r * 5U;
        r ^= (mid + salt);
        r ^= 0x12U;
        return r;
    }
}

int solve_phase_4(uint64_t challenge, char *out, size_t cap) {
    uint32_t values[MAX_FIELDS] = {0};
    size_t count = 0;

    uint32_t target = (uint32_t)challenge & 0x7fU;
    uint32_t salt = (uint32_t)(challenge >> 7) ^
                    (uint32_t)(challenge >> 32);

    values[0] = p4_walk(target, 0U, 0x7fU, salt);
    count = 1;

    return write_answer(out, cap, values, count);
}

int solve_phase_5(uint64_t challenge, char *out, size_t cap) {
    uint32_t values[MAX_FIELDS] = {0};
    size_t count = 2;

    typedef struct {
        int next;
        uint32_t value;
        uint32_t extra;
    } P5Node;

    const P5Node nodes[12] = {
        { 1,  351,  21960 },   /* 0: 0x405c50 */
        { 2,  1382, 57964 },   /* 1: 0x405c00 */
        { 3,  567,  54657 },   /* 2: 0x405bb0 */
        { 4,  2685, 21593 },   /* 3: 0x405c10 */
        { 5,  2867, 34579 },   /* 4: 0x405ba0 */
        { 6,  1805, 7242  },   /* 5: 0x405c20 */
        { 7,  70,   44815 },   /* 6: 0x405c30 */
        { 8,  1076, 28347 },   /* 7: 0x405bd0 */
        { 9,  1574, 756   },   /* 8: 0x405bf0 */
        { 10, 870,  31981 },   /* 9: 0x405bc0 */
        { 11, 2128, 35198 },   /* 10: 0x405c40 */
        { -1, 2325, 65319 }    /* 11: 0x405be0 */
    };

    int idx = (int)(challenge & 7U);
    uint32_t steps = (uint32_t)((challenge >> 3) & 3U);

    /* 检查起始节点索引 */
    if (idx < 0 || idx >= 12) {
        return 1;
    }

    /* 初始化计算 */
    uint32_t result = (uint32_t)(challenge >> 6);
    result ^= (uint32_t)(challenge >> 32);
    result ^= 0xa7efU;

    result = result * 3U + nodes[idx].extra;
    result ^= nodes[idx].value;

    /* 遍历后续节点 */
    for (uint32_t i = 0U; i < steps; ++i) {
        idx = nodes[idx].next;

        /* 检查后续节点索引 */
        if (idx < 0 || idx >= 12) {
            return 1;
        }

        result = result * 3U + nodes[idx].extra;
        result ^= nodes[idx].value;
    }

    /* 保存两个输出整数 */
    values[0] = result;
    values[1] = nodes[idx].value;

    return write_answer(out, cap, values, count);
}

int solve_phase_6(uint64_t challenge, char *out, size_t cap) {
    uint32_t values[MAX_FIELDS] = {0};
    size_t count = 1;

    uint32_t idx1 = (uint32_t)(challenge & 7U);
    uint32_t idx2 = (uint32_t)((challenge >> 3) & 7U);

    uint32_t arg = (uint32_t)(challenge >> 6)
                 ^ (uint32_t)(challenge >> 32);

    uint32_t r1;
    switch (idx1) {
        case 0:
        case 1:
            r1 = (arg << 7) | (arg >> 25);
            r1 ^= 0xdf8dU;
            break;
        case 2:
        case 3:
            r1 = (arg >> 3) | (arg << 29);
            break;
        case 4:
            r1 = (arg ^ 0x3ae4U) + arg * 8U;
            break;
        case 5:
            r1 = (arg + 0xfefbU) ^ (arg >> 5);
            break;
        case 6:
            r1 = ((arg >> 7) ^ arg) + 0xa056U;
            break;
        case 7:
            r1 = (arg * 8U + 0x13fdU) ^ (arg * 7U);
            break;
        default:
            return 1;
    }

    r1 ^= 0xa93U;

    uint32_t r2;
    switch (idx2) {
        case 0:
        case 1:
            r2 = (r1 << 7) | (r1 >> 25);
            r2 ^= 0xdf8dU;
            break;
        case 2:
        case 3:
            r2 = (r1 >> 3) | (r1 << 29);
            break;
        case 4:
            r2 = (r1 ^ 0x3ae4U) + r1 * 8U;
            break;
        case 5:
            r2 = (r1 + 0xfefbU) ^ (r1 >> 5);
            break;
        case 6:
            r2 = ((r1 >> 7) ^ r1) + 0xa056U;
            break;
        case 7:
            r2 = (r1 * 8U + 0x13fdU) ^ (r1 * 7U);
            break;
        default:
            return 1;
    }

    values[0] = r2 + 0x20bcU;
    count = 1;

    return write_answer(out, cap, values, count);
}

int solve_secret(uint64_t challenge, uint64_t context,
                 char *out, size_t cap) {
    uint32_t challenge_low = (uint32_t)challenge;
    uint32_t challenge_high = (uint32_t)(challenge >> 32);

    uint32_t context_low = (uint32_t)context;
    uint32_t context_high = (uint32_t)(context >> 32);

    uint32_t s = challenge_low ^ challenge_high;
    uint32_t t = context_low ^ context_high;

    uint32_t a = context_low & 3U;

    uint32_t q = (a * 0x3d2fU) ^ (uint32_t)(context >> 16);
    uint32_t v = s ^ t;

    uint32_t mixed = (5U * v + 0x3d2fU) ^ 0x4f0dU;
    uint32_t b = mixed ^ q;

    uint32_t c = b ^ (t + a + 0x4f0dU + (s >> 1));

    const char *prefix = "0123456789abcdef0123456789abcdef";

    int n = snprintf(out, cap,
                     "%sOPEN %" PRIu32 " %" PRIu32 " %" PRIu32,
                     prefix, a, b, c);

    if (n < 0 || (size_t)n >= cap) {
        return 1;
    }

    return 0;
}
