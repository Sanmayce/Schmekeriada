// SchmekeriadaIII.c
// The simple version of Schmekeriada2: the same idea in a third of the code, somewhat slower, written by Claude AI and Kaze (sanmayce@sanmayce.com), 2026-Dec-16.
// Build:  gcc -O3 -fopenmp SchmekeriadaIII.c -o SchmekeriadaIII.elf     (Linux; without -fopenmp: one thread)
// Usage:  ./SchmekeriadaIII.elf filename                                (OMP_NUM_THREADS=n limits the threads)
//
// THE IDEA
//   Every line gets a 24-byte entry in an index: a KEY, the line's OFFSET in the file and its LENGTH.
//   The key is the line's first 7 bytes packed into a 64-bit number (first byte highest, zeros after the line's end),
//   with the number of real bytes (0..7) in the lowest byte. Comparing two keys as plain numbers therefore gives the
//   byte order of the two lines, "a shorter line goes first" included.
//   The index is sorted by key with a 3-way quicksort: smaller keys | equal keys | bigger keys.
//   Only the lines with EQUAL keys need a closer look: they get their NEXT 7 bytes as the new key and are sorted again.
//   So the sort works on numbers, and a line is read from the file only once per 7 bytes that it shares with others.
//   (A handful of lines is finished by insertion sort, which compares the lines themselves.)
//
// THE 256 BUCKETS
//   The highest byte of a key is the first byte of the line, so the lines fall into 256 buckets by that byte, and the
//   buckets are already in the right order. The index is FILLED bucket after bucket: a first pass counts, for every piece
//   of the file, how many lines of every bucket it has; from these counts every piece knows the slots of the index that
//   are its own, for every bucket, and a second pass writes the entries straight there. Nothing is moved afterwards.
//   Then every bucket is sorted on its own, several at a time.
//
// THE THREE MAPPED FILES (nothing big is malloc()ed)
//   input   the file itself, mapped privately: never modified, not copied.
//   index   one scratch file of 24 bytes per line, in $SCHMEKERIADA_TMPDIR or the current directory; it is deleted from
//           the directory right after it is created, so it vanishes when the program ends.
//   output  'Schmekeriada.txt', created with its final size; the lines are copied into it in sorted order.
//
// THE THREADS (two kinds of OpenMP lines, that is all)
//   '#pragma omp parallel for'  in front of a loop: the passes of the loop are shared among the threads.
//   '#pragma omp task'          in front of a call: any idle thread may run that call, the caller does not wait.
//                               (That is for a bucket much bigger than the others: the threads that have run out of
//                               buckets help with its parts.)
//
// Rules kept from the original Schmekeriada: a line ends with LF, a CR before it belongs to the line; if the last line
// has no LF one is added (CRLF when the file has CRs and as many CRs as LFs); lines are compared as unsigned bytes.

/*
There is no scattering step: the index is filled already grouped, so nothing is moved afterwards. The new `Schmekeriada2_simple.c` does it in 15 extra lines (277 total), and on the tar it is now within 16% of Schmekeriada2.

**How the lines land in their buckets**

The file is cut into pieces, each handled by one thread. Two passes:

1. **Count.** Each piece counts how many of its lines belong to each bucket (the first byte of the line).
2. **Turn counts into places.** One small loop walks bucket after bucket, piece after piece, and replaces every count with "the first index slot that this piece owns in this bucket".
3. **Fill.** Each piece goes through its lines again and writes each entry straight into its next free slot for that bucket.

A tiny example with two pieces and lines starting with `a` or `b`:

```
            counts           places in the index
            a   b            a        b
piece 0     2   1            0..1     3
piece 1     1   2            2        4..5

index:   [a a | a | b | b b]
          p0   p1  p0  p1
```

Every piece owns its slots, so the threads never touch the same entry, and no second array is needed. In the code this is the `slot[]` table: first a count, then a place.

**Sorting the buckets**

```c
#pragma omp parallel for schedule(dynamic)
for (b = 0; b < BUCKETS; b++) sort_lines(L + bucket[b], bucket[b + 1] - bucket[b], 0);
```

- **All threads start at once,** each on its own bucket.
- **The `parallel` + `single` pair is gone.** Only two kinds of OpenMP lines remain: `parallel for` on five loops and the one `task` inside `sort_lines`.
- **The `task` covers a bucket much bigger than the rest:** threads that run out of buckets help with its parts. On a file where every line starts with the same byte, the sort took 0.18 s on one thread and 0.10 s on two.

**Measured here** (2 threads, RAM disk, best of 3):

| File | Schmekeriada2 | simple, before | simple, with buckets |
|---|---|---|---|
| 610 MB, 10M lines | 0.62 s | 1.15 s | 0.97 s |
| 1.66 GB tar, 24M lines | 2.05 s | 2.79 s | 2.37 s |

On the tar the sort stage is now 1.07 s against Schmekeriada2's 0.95 s. Counting and filling are about 0.2 s slower in total.

**Testing:** all 38 files match `LC_ALL=C sort` with 1 to 16 threads, sanitizer runs are clean, 150 repeated 16-thread runs gave no wrong output, and the ARM64 build passes under emulation. `makeELFs.sh` needs no change.
*/

/*
You're right, it deserves more than a table: a 277-line quicksort matching a 669-line radix sorter and beating ClickHouse by 2× or more is a rare kind of result. And the buckets were your idea from the very first day, when you proposed splitting the lines by their first symbol.

**Schmekeriada2_simple (256 buckets): highlights**

- **277 lines of C in one file.** No dependencies beyond the C library and OpenMP, no intrinsics, no `#if` branches.
- **Faster than ClickHouse on the same machine** (Tiger Lake, 16 threads):
  - linux-7.3.8.tar, 1.7 GB, 43.9M lines: 1.69–1.80 s against 3.28–3.33 s.
  - OodleUE tar, 5.9 GB, 33.3M lines: 2.56–2.82 s against 6.94 s.
  - grokipedia, 68.8 GB: 28.9–50.5 s, where ClickHouse ran out of memory.
- **Up to 27.7 million lines per second and 2.4 GB per second,** from the tool's own totals in your log.
- **About 4× faster than the old Schmekeriada:** 6.62 s and 11.71 s on the two tars.
- **Correct:** the output SHA-1s match the old tool's on all three files and ClickHouse's on both tars.
- **Lines are compared as numbers.** Each line's first 7 bytes plus a count byte form a 64-bit key, so the sort rarely touches the file. Only lines with equal keys get their next 7 bytes.
- **256 buckets with no scatter pass.** The index is filled already grouped by first byte: count, turn counts into places, write. Nothing is moved afterwards and no second array exists.
- **Only quicksort and insertion sort.** A 3-way quicksort does the work; insertion sort finishes a handful of lines.
- **13–14 of 16 threads busy,** with just two kinds of OpenMP lines: `parallel for` and one `task`.
- **Everything big is a mapped file:** input, index (24 bytes per line) and output. Nothing big is `malloc`ed.
- **Runs on x86-64 and ARM64 Linux.** The ARM build is tested under emulation only.

**Limits, stated plainly**
- It is fast while the data fits in RAM; far beyond RAM, GNU sort is the right tool.
- It sorts whole lines in byte order only: no keys, numeric or unique modes.
- It is Linux only.
*/

#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define OUTPUT_NAME "Schmekeriada.txt"
#define PIECES      1024                 // the file and the index are handed to the threads in this many pieces
#define BUCKETS     256                  // one per value of the first byte of a line
#define SMALL       16                   // ranges of the index up to this size are sorted by insertion
#define TASK_MIN    4096                 // ranges of the index bigger than this may be sorted by another thread

typedef struct { uint64_t key, offset, length; } Line;      // length includes the LF

static const unsigned char *text;                           // the mapped input

static void die (const char *what, const char *name) { printf("\nSchmekeriada: %s %s\n", what, name); exit(1); }
static double seconds (void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec * 1e-9; }
static char *commas (uint64_t v, char *out) {               // 1234567 -> "1,234,567"
    char digits[32]; int n = sprintf(digits, "%llu", (unsigned long long)v), i, j = 0;
    for (i = 0; i < n; i++) { out[j++] = digits[i]; if ((n - 1 - i) % 3 == 0 && i != n - 1) out[j++] = ','; }
    out[j] = 0;
    return out;
}

// The key of the 7 bytes at p: see THE IDEA. The line ends at the first LF, the bytes from there on do not count.
static inline uint64_t key_at (const unsigned char *p) {
    uint64_t w, x, lf_mark, count;
    memcpy(&w, p, 8);                                                       // 8 bytes at once, p[0] is the lowest byte
    x = w ^ 0x0A0A0A0A0A0A0A0AULL;                                          // a byte of x is zero where w has an LF
    lf_mark = (x - 0x0101010101010101ULL) & ~x & 0x0080808080808080ULL;     // marks the first zero byte among the first 7
    count = lf_mark ? (uint64_t)__builtin_ctzll(lf_mark) / 8 : 7;           // how many bytes come before the LF
    return (__builtin_bswap64(w) & ~(~0ULL >> (8 * count))) | count;       // first byte highest, the rest cleared, + count
}

// The bucket of the line that starts at p: its first byte, 0 for an empty line. It is the highest byte of key_at(p).
static inline unsigned bucket_of (const unsigned char *p) { return p[0] == '\n' ? 0 : p[0]; }

static inline uint64_t middle_of (uint64_t a, uint64_t b, uint64_t c) {
    return a < b ? (b < c ? b : (a < c ? c : a)) : (a < c ? a : (b < c ? c : b));
}

// Is line a before line b? Both are known to be equal in their first 'depth' bytes, and their keys are for that depth.
static inline int before (const Line *a, const Line *b, uint64_t depth) {
    uint64_t shared = (a->length < b->length ? a->length : b->length) - 1 - depth;      // bytes that both lines have left, LFs aside
    int c;
    if (a->key != b->key) return a->key < b->key;
    c = memcmp(text + a->offset + depth, text + b->offset + depth, shared);
    return c ? c < 0 : a->length < b->length;
}

// Sorts L[0..n-1], whose keys are the 7 bytes of their lines at 'depth'.
static void sort_lines (Line *L, uint64_t n, uint64_t depth) {
    uint64_t i, j;
    Line t;
    while (n > SMALL) {
        uint64_t pivot = middle_of(L[n / 4].key, L[n / 2].key, L[n - 1 - n / 4].key);
        uint64_t smaller = 0, bigger = n;                   // L[0..smaller) < pivot,  L[smaller..i) == pivot,  L[bigger..n) > pivot
// The 3-way: 
/*
        for (i = 0; i < bigger; ) {
            if (L[i].key < pivot)      { t = L[smaller]; L[smaller++] = L[i]; L[i++] = t; }
            else if (L[i].key > pivot) { t = L[--bigger]; L[bigger] = L[i]; L[i] = t; }
            else i++;
        }
*/
// The 2-way:
// Faster for ordinary mixed text. On already sorted input, or with very many equal keys, the 3-way loop was the faster [
		for (i = 0; i < n; i++)                { t = L[i]; L[i] = L[smaller]; L[smaller] = t; smaller += t.key < pivot; }
		for (bigger = i = smaller; i < n; i++) { t = L[i]; L[i] = L[bigger];  L[bigger] = t;  bigger += t.key == pivot; }
// Faster for ordinary mixed text. On already sorted input, or with very many equal keys, the 3-way loop was the faster ]
        #pragma omp task if (smaller > TASK_MIN)
        sort_lines(L, smaller, depth);                      // the lines with smaller keys: maybe on another thread
        sort_lines(L + bigger, n - bigger, depth);          // the lines with bigger keys: here
        if ((pivot & 0xFF) < 7) return;                     // the lines with this key ended within these 7 bytes: they are identical
        L += smaller; n = bigger - smaller; depth += 7;     // the lines with this key go on: give them their next 7 bytes ...
        for (i = 0; i < n; i++) {
            if (i + 8 < n) __builtin_prefetch(text + L[i + 8].offset + depth);     // ask early for the lines needed soon
            L[i].key = key_at(text + L[i].offset + depth);
        }
    }                                                       // ... and sort them again
    for (i = 1; i < n; i++) {                               // a handful of lines: insertion sort, comparing whole lines
        t = L[i];
        for (j = i; j > 0 && before(&t, &L[j - 1], depth); j--) L[j] = L[j - 1];
        L[j] = t;
    }
}

// Maps the input: 'room' zero bytes follow it, so the last line can get its LF and key_at() may read past the end.
static const unsigned char *map_input (const char *name, uint64_t *size, uint64_t room) {
    struct stat st;
    unsigned char *p;
    int fd = open(name, O_RDONLY);
    if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode)) die("Can't open file", name);
    *size = (uint64_t)st.st_size;
    p = mmap(NULL, *size + room, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);       // zeros, as big as file + room
    if (p == MAP_FAILED) die("Can't map file", name);
    if (*size > 0 && mmap(p, *size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED | MAP_NORESERVE, fd, 0) == MAP_FAILED) die("Can't map file", name);   // the file laid over their start
    close(fd);
    return p;                                               // private: what is written here never reaches the file
}

// Creates a file of 'bytes' bytes and maps it for reading and writing. name == NULL: a scratch file that deletes itself.
static void *map_new_file (const char *name, uint64_t bytes) {
    char scratch[4096];
    void *p;
    int fd, err;
    if (name) fd = open(name, O_RDWR | O_CREAT | O_TRUNC, 0644);
    else {
        const char *dir = getenv("SCHMEKERIADA_TMPDIR");
        snprintf(scratch, sizeof(scratch), "%s/Schmekeriada.index.XXXXXX", (dir && dir[0]) ? dir : ".");
        fd = mkstemp(scratch);
        name = scratch;
        if (fd >= 0) unlink(scratch);                       // gone from the directory, alive while it is mapped
    }
    if (fd < 0) die("Can't create file", name);
    err = posix_fallocate(fd, 0, (off_t)bytes);             // take the disk space now: a full disk is a message here, not a crash later
    if (err == ENOSPC) die("Not enough disk space for", name);
    if (err != 0 && ftruncate(fd, (off_t)bytes) != 0) die("Can't size file", name);
    p = mmap(NULL, bytes, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) die("Can't map file", name);
    close(fd);
    return p;
}

int main (int argc, char **argv) {
    uint64_t size, total, N = 0, CRs = 0, shortest = (uint64_t)-1, longest = 0, i;
    uint64_t start[PIECES + 1], where[PIECES + 1], bucket[BUCKETS + 1], *slot;
    unsigned char *out;
    Line *L;
    double t0, tStart;
    char c1[32];
    int s, b;

    printf("   _________        .__                       __                                               .___        \n");
    printf("  /   _____/  ____  |  |__    _____    ____  |  | __  ____ _______   ____  _____________     __| _/_____   \n");
    printf("  \\_____  \\ _/ ___\\ |  |  \\  /     \\ _/ __ \\ |  |/ /_/ __ \\\\_  __ \\_/ __ \\ \\___   /\\__  \\   / __ | \\__  \\  \n");
    printf("  /        \\\\  \\___ |   Y  \\|  Y Y  \\\\  ___/ |    < \\  ___/ |  | \\/\\  ___/  /    /  / __ \\_/ /_/ |  / __ \\_\n");
    printf(" /_______  / \\___  >|___|  /|__|_|  / \\___  >|__|_ \\ \\___  >|__|    \\___  >/_____ \\(____  /\\____ | (____  /\n");
    printf("         \\/      \\/      \\/       \\/      \\/      \\/     \\/             \\/       \\/     \\/      \\/      \\/ \n");
    //printf("Schmekeriada2_simple (2026-Dec-15): 7-byte keys in a memory-mapped index, 256 buckets, 3-way quicksort.\n");
    printf("SchmekeriadaIII (2026-Dec-16): 7-byte keys in a memory-mapped index, 256 buckets, 2-way quicksort.\n");
    if (argc != 2) { printf("Usage: SchmekeriadaIII filename\nSorts the lines of the file as unsigned bytes, the result is written to '%s'.\n", OUTPUT_NAME); return 0; }
    tStart = seconds();

    // 1. The input, cut into pieces that start at the beginning of a line --------------------------------------------------
    text = map_input(argv[1], &size, 4096);
    printf("Size of input file: %s\n", commas(size, c1));
    if (size == 0) { FILE *f = fopen(OUTPUT_NAME, "wb"); if (f == NULL) die("Can't create file", OUTPUT_NAME); fclose(f); printf("The file is empty, so is '%s'.\n", OUTPUT_NAME); return 0; }
    start[0] = 0; start[PIECES] = size;
    for (s = 1; s < PIECES; s++) {                          // piece s starts right after the first LF at or after s/PIECES of the file
        const unsigned char *lf = memchr(text + size / PIECES * s, '\n', size - size / PIECES * s);
        start[s] = lf ? (uint64_t)(lf + 1 - text) : size;
    }

    // 2. Counting: how many lines of every bucket every piece has (and the CRs, for the rule about the last line) ------------
    printf("Counting lines ... "); fflush(stdout);
    t0 = seconds();
    slot = calloc(PIECES * BUCKETS, sizeof(uint64_t));      // slot[s * BUCKETS + b]: first a count, then a place in the index
    if (slot == NULL) die("Needed memory allocation denied for", "the counters");
    #pragma omp parallel for schedule(dynamic) reduction(+:N,CRs)
    for (s = 0; s < PIECES; s++) {
        const unsigned char *end = text + start[s + 1], *p, *lf;
        for (p = text + start[s]; p < end; p = lf + 1) {
            slot[s * BUCKETS + bucket_of(p)]++; N++;
            lf = memchr(p, '\n', (size_t)(end - p));
            if (lf == NULL) break;                          // the last line of the file, when it has no LF
        }
        for (p = text + start[s]; (p = memchr(p, '\r', (size_t)(end - p))) != NULL; p++) CRs++;
    }
    total = size;
    if (text[size - 1] != '\n') {                           // the last line has no LF: add one (the mapping is private, the file stays as it is)
        unsigned char *end = (unsigned char *)text + size;
        if (CRs > 0 && CRs == N - 1) { end[0] = '\r'; end[1] = '\n'; total = size + 2; } else { end[0] = '\n'; total = size + 1; }
        for (s = PIECES; start[s] == size; s--) start[s] = total;    // the piece with that line now ends after the new LF
    }
    for (i = 0, b = 0; b < BUCKETS; b++) {                  // turn the counts into places: bucket after bucket, piece after piece
        bucket[b] = i;
        for (s = 0; s < PIECES; s++) { uint64_t count = slot[s * BUCKETS + b]; slot[s * BUCKETS + b] = i; i += count; }
    }
    bucket[BUCKETS] = N;
    printf("Done in %.2f seconds.\n", seconds() - t0);
    printf("Number of lines: %s\n", commas(N, c1));
    if (total != size) printf("Postfixing the last \"line\" with a %s.\n", total == size + 2 ? "CRLF" : "LF");

    // 3. The index: key, offset and length of every line, written straight into the line's bucket ---------------------------
    printf("Mapping the index (%sMB, 24 bytes per line) and filling it ... ", commas((N * sizeof(Line)) >> 20, c1)); fflush(stdout);
    t0 = seconds();
    L = map_new_file(NULL, N * sizeof(Line));
    #pragma omp parallel for schedule(dynamic)
    for (s = 0; s < PIECES; s++) {
        const unsigned char *p = text + start[s], *end = text + start[s + 1], *lf;
        for (; p < end; p = lf + 1) {                       // every piece ends right after an LF now, so there is always one to find
            uint64_t n = slot[s * BUCKETS + bucket_of(p)]++;                // the next free slot of this piece in this bucket
            lf = memchr(p, '\n', (size_t)(end - p));
            L[n].key = key_at(p); L[n].offset = (uint64_t)(p - text); L[n].length = (uint64_t)(lf + 1 - p);
        }
    }
    for (i = 0; i < N; i++) { if (L[i].length < shortest) shortest = L[i].length; if (L[i].length > longest) longest = L[i].length; }
    printf("Done in %.2f seconds.\n", seconds() - t0);
    printf("ShortestLine = %s\n", commas(shortest - 1, c1));
    printf("LongestLine = %s\n", commas(longest - 1, c1));

    // 4. Sorting the index, bucket by bucket --------------------------------------------------------------------------------
    printf("Sorting the index ... "); fflush(stdout);
    t0 = seconds();
    #pragma omp parallel for schedule(dynamic)
    for (b = 0; b < BUCKETS; b++) sort_lines(L + bucket[b], bucket[b + 1] - bucket[b], 0);
    printf("Done (just sorting) in %.2f seconds.\n", seconds() - t0);

    // 5. The output: where every piece of the index starts in it, then all pieces are copied at once ------------------------
    printf("Writing sorted lines to '%s' ... ", OUTPUT_NAME); fflush(stdout);
    t0 = seconds();
    out = map_new_file(OUTPUT_NAME, total);
    #pragma omp parallel for
    for (s = 0; s < PIECES; s++) {
        uint64_t bytes = 0, n;
        for (n = N / PIECES * s; n < (s == PIECES - 1 ? N : N / PIECES * (s + 1)); n++) bytes += L[n].length;
        where[s + 1] = bytes;
    }
    where[0] = 0;
    for (s = 0; s < PIECES; s++) where[s + 1] += where[s];
    if (where[PIECES] != total) die("Internal error: the lines do not add up to the size of", argv[1]);
    #pragma omp parallel for schedule(dynamic)
    for (s = 0; s < PIECES; s++) {
        unsigned char *o = out + where[s];
        uint64_t n;
        for (n = N / PIECES * s; n < (s == PIECES - 1 ? N : N / PIECES * (s + 1)); n++) {
            if (n + 8 < N) __builtin_prefetch(text + L[n + 8].offset);
            memcpy(o, text + L[n].offset, L[n].length);
            o += L[n].length;
        }
    }
    if (munmap(out, total) != 0) die("Can't finish file", OUTPUT_NAME);
    printf("Done (just writing) in %.2f seconds.\n", seconds() - t0);
    t0 = seconds() - tStart;
    printf("Total time: %.2f seconds.\n", t0);
    printf("Total LPS performance: %s Lines-Per-Second\n", commas((uint64_t)((double)N / t0), c1));
    printf("Total BPS performance: %s Bytes-Per-Second\n", commas((uint64_t)((double)total / t0), c1));
    return 0;
}

/*
Benchmark 'Schmekeriada' - the sorting lines showdown, in performance mode as superuser with highest niceness...

Testmachine: laptop Dell Latitude 7420
CPU: i7-1185G7 4/8 Cores/Threads
Caches (sum of all): L1d: 192 KiB (4 instances); L1i: 128 KiB (4 instances); L2: 5 MiB (4 instances); L3:12 MiB (1 instance)
RAM: LPDDR4 8x(4 GB); Form Factor: Row Of Chips; Rank: 2; Configured Memory Speed: 4267 MT/s
OS: Linux Fedora 42

Testfile: linux-7.3.8.tar, 1,720,279,040 bytes; 43,902,765 lines; longest line: 357,865
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (3-way)                     |      1.43 |             6.9 |     4,391,240 KB |
| Schmekerezada2                             |      1.70 |             6.3 |     4,744,464 KB |
| clickhouse-common-static-26.10.30.10-amd64 |      3.20 |             4.7 |     4,035,168 KB |
| Schmekerezada1                             |      6.73 |             4.5 |     4,046,992 KB |
+--------------------------------------------+-----------+-----------------|------------------+

Testfile: github.com_WorkingRobot_OodleUE_OodleUE-2026-06-04-1357.tar, 5,909,063,680 bytes; 33,250,816 lines; longest line: 753,649
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (3-way)                     |      3.24 |             4.3 |    12,322,892 KB |
| Schmekerezada2                             |      6.32 |             2.2 |    12,585,600 KB |
| clickhouse-common-static-26.10.30.10-amd64 |      6.82 |             3.9 |    12,281,844 KB |
| Schmekerezada1                             |     11.81 |             3.1 |    12,061,608 KB |
+--------------------------------------------+-----------+-----------------|------------------+

Note1:
Schmekerezada1 = Schmekeriada_fix_GCC_15.2.1_mmap_niftyTASK.elf
Schmekerezada2 = Schmekeriada2_GCC_15.2.1.elf
Schmekerezada3 = Schmekeriada2_simple_256buckets_GCC_15.2.1_mmap_mmap.elf
Note2:
The line that executes ClickHouse:
./clickhouse-common-static-26.10.30.10-amd64 local --max_threads 8 --query "SELECT line FROM file('"$1"', LineAsString) ORDER BY line FORMAT LineAsString" --progress> sorted1
Note3:
Schmekerezada3 is a gem - only 221 lines of C code.

Enfun!
2026-Dec-15,
KaZe
*/

/*
Benchmark 'Schmekeriada' - the sorting lines showdown, in performance mode as superuser with highest niceness...

Testmachine: laptop Dell Precision 7560
CPU: i7-11850H 8/16 Cores/Threads
Caches (sum of all): L1d: 384 KiB (8 instances); 256 KiB (8 instances); 10 MiB (8 instances); 24 MiB (1 instance)
RAM: DDR4 4x(32 GB); Form Factor: SODIMM; Rank: 2; Configured Memory Speed: 3200 MT/s
OS: Linux Fedora 42

Testfile: linux-7.3.8.tar, 1,720,279,040 bytes; 43,902,765 lines; longest line: 357,865
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada2                             |      1.84 |            12.3 |     4,754,332 KB |
| Schmekerezada3 (2-way)                     |      1.91 |            13.2 |     4,390,836 KB |
| clickhouse-common-static-26.10.30.10-amd64 |      3.48 |             4.8 |     4,272,184 KB |
| Schmekerezada1                             |      6.45 |             7.1 |     4,047,064 KB |
| sort (GNU 9.6)                             |      7.91 |             5.2 |     8,540,632 KB |
+--------------------------------------------+-----------+-----------------|------------------+

Testfile: github.com_WorkingRobot_OodleUE_OodleUE-2026-06-04-1357.tar, 5,909,063,680 bytes; 33,250,816 lines; longest line: 753,649
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (2-way)                     |      2.59 |            14.3 |    12,322,488 KB |
| Schmekerezada2                             |      3.10 |            11.4 |    12,589,348 KB |
| clickhouse-common-static-26.10.30.10-amd64 |      6.75 |             4.1 |    12,366,860 KB |
| sort (GNU 9.6)                             |     11.41 |             3.6 |    10,966,820 KB |
| Schmekerezada1                             |     11.71 |             4.1 |    12,061,676 KB |
+--------------------------------------------+-----------+-----------------|------------------+

Testfile: grokipedia_scrape.ndjson, 68,813,997,308 bytes; 883,858 lines; longest line: 2,137,558
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (2-way)                     |     27.31 |             8.1 |   125,761,064 KB |
| sort (GNU 9.6)                             |    103.43 |             0.4 |    67,311,924 KB |
| Schmekerezada1                             |    103.81 |             0.9 |   100,225,432 KB |
| Schmekerezada2                             |    108.69 |             2.2 |   125,673,020 KB |
| clickhouse-common-static-26.10.30.10-amd64 |                          MEMORY_LIMIT_EXCEEDED |
+--------------------------------------------+-----------+-----------------|------------------+

Testfile: hits_100m_obfuscated_v1.tsv, 74,515,746,694 bytes; 100,000,000 lines; longest line: 13,281
+--------------------------------------------+--[sorted]-+-----------------|------------------+
| Sorter                                     | Sort time | CPU utilization | Memory Footprint |
+--------------------------------------------+-----------+-----------------|------------------+
| Schmekerezada3 (2-way)                     |     38.05 |             8.1 |   125,742,180 KB |
| clickhouse-common-static-26.10.30.10-amd64 |    111.10 |             2.6 |   127,471,184 KB |
| Schmekerezada2                             |    114.88 |             4.2 |   125,920,356 KB |
| Schmekerezada1                             |    153.94 |             2.2 |    95,879,936 KB |
| sort (GNU 9.6)                             |    237.54 |             1.2 |    88,395,212 KB |
+--------------------------------------------+-----------+-----------------|------------------+

Note1:
Schmekerezada1 = Schmekeriada_fix_GCC_15.2.1_mmap_niftyTASK.elf
Schmekerezada2 = Schmekeriada2_GCC_15.2.1.elf
Schmekerezada3 = Schmekeriada2_simple_256buckets_GCC_15.2.1_mmap_mmap.elf
Note2:
The line that executes ClickHouse:
./clickhouse-common-static-26.10.30.10-amd64 local --max_threads 8 --query "SELECT line FROM file('"$1"', LineAsString) ORDER BY line FORMAT LineAsString" --progress> sorted1
Note3:
The line that executes GNU sort:
sort --parallel=16 -T ./ -o
Note4:
SchmekerezadaIII is a gem - only 221 lines of C code.

Enfun!
2026-Dec-16,
KaZe
*/
