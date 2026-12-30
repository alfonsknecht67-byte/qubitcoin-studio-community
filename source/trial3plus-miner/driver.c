/* Only synthetic fixture headers, no networking, miner service, wallet, or node calls. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "algo/deqode/deqode-gate.h"
#include "algo/sha/sha256-hash.h"

#ifdef LAB_X8
#include "lab_x8.h"
#endif
enum { N = 288, R = 187, G = 24, WITNESS_BYTES = 72 };
static long option(const char *arg, long low, long high)
{
    char *end;
    errno = 0;
    long val = strtol(arg, &end, 10);
    if (errno || *end || arg == end || val < low || val > high) exit(2);
    return val;
}

struct export_state {
    unsigned job;
    uint32_t first;
    uint64_t witnesses;
};

static int digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static double seconds(clockid_t clock)
{
    struct timespec t;
    if (clock_gettime(clock, &t) != 0) exit(3);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static bool witness(void *context, size_t index, const uint64_t *x, const uint64_t *z)
{
    struct export_state *s = context;
    unsigned char bytes[WITNESS_BYTES];
    static const char hex[] = "0123456789abcdef";
    char encoded[2 * WITNESS_BYTES + 1];
    dq_encode_witness(x, z, N, bytes);
    for (size_t j = 0; j < WITNESS_BYTES; ++j) {
        encoded[2*j] = hex[bytes[j] >> 4];
        encoded[2*j+1] = hex[bytes[j] & 15];
    }
    encoded[2*WITNESS_BYTES] = '\0';
    if (printf("{\"job\":%u,\"nonce\":%" PRIu32 ",\"witness_hex\":\"%s\"}\n",
               s->job, s->first + (uint32_t)index, encoded) < 0) exit(4);
    s->witnesses++;
    // Export all witnesses, not only those that would win a block.
    return false;
}

int main(int argc, char **argv)
{
    if (argc != 8 || strlen(argv[1]) != 1 || digit(argv[1][0]) < 0 || digit(argv[1][0]) > 7 ||
        strlen(argv[2]) != 2 * DQ_PREFIX_SIZE) return 2;
    char *end;
    errno = 0;
    double budget = strtod(argv[3], &end);
    if (errno || *end || !isfinite(budget) || budget < 1 || budget > 300) return 2;
    errno = 0;
    const long batch = strtol(argv[4], &end, 10);
    if (errno || *end || batch < 1 || batch > 65536) return 2;
    unsigned char prefix[DQ_PREFIX_SIZE];
    for (size_t i = 0; i < sizeof(prefix); ++i) {
        const int hi = digit(argv[2][2*i]), lo = digit(argv[2][2*i+1]);
        if (hi < 0 || lo < 0) return 2;
        prefix[i] = (unsigned char)((hi << 4) | lo);
    }
    const unsigned job = (unsigned)digit(argv[1][0]);
    const int weight = (int)option(argv[5], 31, 54);
    const int window = (int)option(argv[6], 0, 16);
    const uint64_t limit = (uint64_t)option(argv[7], 0, 50000);
    const dq_params params = {N, R, weight, G};
    const dq_tuning tuning = {.batch = (int)batch, .window_bits = window};
    const double start = seconds(CLOCK_MONOTONIC), cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
    struct export_state state = {job, 0, 0};
    struct dq_solver *solver = dq_solver_new(&params, &tuning, 0x7d35fc22465be24aULL ^ job);
    dq_code code = {0};
    if (!solver || !dq_code_alloc(&code, N, R)) return 3;
    dq_derive_columns(&code, prefix + DQ_PREVHASH_OFFSET, 32, G);
    sha256_context midstate;
    sha256_ctx_init(&midstate);
    sha256_update(&midstate, prefix, 64);
    uint64_t *syndromes = NULL;
    size_t reserved = 0;
    uint64_t done = 0, batches = 0;
    double basis_s = 0, syndrome_s = 0, join_s = 0;
    do {
        double t0 = seconds(CLOCK_MONOTONIC);
        if (!dq_solver_new_information_set(solver, &code)) return 3;
        size_t count = dq_solver_batch_size(solver);
        if (count == 0 || count > (1U << 20) || done + count > UINT32_MAX) return 3;
        if (reserved < count) {
            uint64_t *new_buffer = realloc(syndromes, count * DQ_WORDS(R) * sizeof(*syndromes));
            if (!new_buffer) return 3;
            syndromes = new_buffer;
            reserved = count;
        }
        state.first = (uint32_t)done;
        double t1 = seconds(CLOCK_MONOTONIC);
        size_t i = 0;
#ifdef LAB_X8
        for (; count - i >= 8; i += 8)
            dq_syndromes_x8(&midstate, prefix, state.first + (uint32_t)i,
                            R, syndromes + i * DQ_WORDS(R));
#endif
        for (; i < count; ++i) {
            const uint32_t nonce = state.first + (uint32_t)i;
            for (size_t j = 0; j < 4; ++j) prefix[DQ_NONCE_OFFSET + j] = (unsigned char)(nonce >> (j * 8));
            unsigned char seed[32];
            sha256_context ctx = midstate;
            sha256_update(&ctx, prefix + 64, 16);
            sha256_final(&ctx, seed);
            dq_derive_syndrome(R, seed, sizeof(seed), syndromes + i * DQ_WORDS(R));
        }
        double t2 = seconds(CLOCK_MONOTONIC);
        double progress = 0;
        if (dq_solver_join_batch(solver, syndromes, count, witness, &state, NULL, &progress) || progress < 1.0) {
            fprintf(stderr, "Decoder did not complete its batch.\n");
            return 3;
        }
        basis_s += t1-t0;
        syndrome_s += t2-t1;
        join_s += seconds(CLOCK_MONOTONIC)-t2;
        ++batches;
        done += count;
    } while (limit ? batches < limit : seconds(CLOCK_MONOTONIC) - start < budget);
    if (fflush(stdout) != 0) return 4;
    fprintf(stderr, "{\"job\":%u,\"elapsed_s\":%.6f,\"cpu_s\":%.6f,\"attempts\":%" PRIu64
            ",\"batches\":%" PRIu64 ",\"raw_witnesses\":%" PRIu64
            ",\"basis_s\":%.9f,\"syndrome_s\":%.9f,\"join_s\":%.9f}\n",
            job, seconds(CLOCK_MONOTONIC) - start, seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start,
            done, batches, state.witnesses, basis_s, syndrome_s, join_s);
    free(syndromes);
    dq_code_free(&code);
    dq_solver_free(solver);
    return 0;
}
