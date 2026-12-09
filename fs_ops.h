#ifndef FS_OPS_H
#define FS_OPS_H

#include <stddef.h>

#define MAX_EXT_TYPES 32

typedef struct {
    char ext[16];
    long count;
    unsigned long long total_bytes;
} ExtStat;

typedef struct {
    long total_files;
    long total_dirs;
    unsigned long long total_bytes;
    char largest_file[1024];
    unsigned long long largest_size;
    ExtStat ext_stats[MAX_EXT_TYPES];
    int ext_count;
} ScanStats;

typedef struct {
    long files_copied;
    long dirs_created;
    unsigned long long bytes_copied;
    int errors;
} CopyStats;

/**
 * Katalogni rekursiv aylanib, daraxt ko'rinishida chiqaradi va statistika yig'adi.
 */
int scan_directory(const char *path, int show_tree, ScanStats *stats);

/**
 * Fayl yoki katalogni (rekursiv) manbadan manzilga buferli I/O bilan nusxalaydi.
 */
int copy_path(const char *src, const char *dst, CopyStats *stats);

/**
 * Katalog ichidan nomida `query` qatnashgan fayl va papkalarni rekursiv qidiradi.
 */
int find_in_directory(const char *path, const char *query, long *match_count);

/**
 * Baytlarni o'qishga qulay formatga (B, KB, MB, GB) o'giradi.
 */
void format_size(unsigned long long bytes, char *buf, size_t buf_size);

#endif /* FS_OPS_H */
