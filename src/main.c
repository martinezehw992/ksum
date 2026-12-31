#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KSUM_VERSION "1.0.0"
#define BUF_SIZE 65536

static uint32_t crc32_table[256];
static int crc32_initialized = 0;

static void init_crc32(void) {
    if (crc32_initialized) {
        return;
    }
    for (uint32_t i = 0; i < 256; i++) {
        uint32_t c = i;
        for (int k = 0; k < 8; k++) {
            c = (c & 1) ? (0xEDB88320U ^ (c >> 1)) : (c >> 1);
        }
        crc32_table[i] = c;
    }
    crc32_initialized = 1;
}

static void print_usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s [options] <file> [file2 ...]\n"
            "Options:\n"
            "  -a <algo>     Algorithm: all (default), crc32, fnv1a, djb2\n"
            "  -v, --version Show version information\n"
            "  -h, --help    Show this help message\n",
            prog);
}

static int hash_file(const char *path, const char *algo) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, "ksum: %s: %s\n", path, strerror(errno));
        return -1;
    }

    init_crc32();

    uint8_t buf[BUF_SIZE];
    uint32_t crc = 0xFFFFFFFFU;
    uint64_t fnv = 14695981039346656037ULL;
    uint64_t djb2 = 5381ULL;
    uint64_t total_bytes = 0;

    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        total_bytes += n;
        for (size_t i = 0; i < n; i++) {
            uint8_t b = buf[i];
            crc = crc32_table[(crc ^ b) & 0xFFU] ^ (crc >> 8);
            fnv ^= (uint64_t)b;
            fnv *= 1099511628211ULL;
            djb2 = ((djb2 << 5) + djb2) + b;
        }
    }

    if (ferror(fp)) {
        fprintf(stderr, "ksum: read error on %s\n", path);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    crc ^= 0xFFFFFFFFU;

    if (strcmp(algo, "crc32") == 0) {
        printf("%08x  %s\n", crc, path);
    } else if (strcmp(algo, "fnv1a") == 0) {
        printf("%016llx  %s\n", (unsigned long long)fnv, path);
    } else if (strcmp(algo, "djb2") == 0) {
        printf("%016llx  %s\n", (unsigned long long)djb2, path);
    } else {
        printf("File:   %s (%llu bytes)\n", path, (unsigned long long)total_bytes);
        printf("CRC32:  %08x\n", crc);
        printf("FNV1a:  %016llx\n", (unsigned long long)fnv);
        printf("DJB2:   %016llx\n", (unsigned long long)djb2);
    }

    return 0;
}

int main(int argc, char *argv[]) {
    const char *algo = "all";
    int file_start = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return EXIT_SUCCESS;
        }
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--version") == 0) {
            printf("ksum %s\n", KSUM_VERSION);
            return EXIT_SUCCESS;
        }
        if (strcmp(argv[i], "-a") == 0) {
            if (i + 1 >= argc) {
                fprintf(stderr, "Error: -a requires an algorithm name\n");
                return EXIT_FAILURE;
            }
            algo = argv[++i];
            if (strcmp(algo, "all") != 0 && strcmp(algo, "crc32") != 0 &&
                strcmp(algo, "fnv1a") != 0 && strcmp(algo, "djb2") != 0) {
                fprintf(stderr, "Error: unknown algorithm '%s'\n", algo);
                return EXIT_FAILURE;
            }
            file_start = i + 1;
            continue;
        }
        if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        }
        file_start = i;
        break;
    }

    if (file_start >= argc) {
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    int status = EXIT_SUCCESS;
    for (int i = file_start; i < argc; i++) {
        if (hash_file(argv[i], algo) != 0) {
            status = EXIT_FAILURE;
        }
    }

    return status;
}
