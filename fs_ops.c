#define _POSIX_C_SOURCE 200809L

#include "fs_ops.h"

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#ifdef _WIN32
#include <direct.h>
#define PATH_SEP '\\'
#define MAKE_DIR(p) _mkdir(p)
#else
#include <unistd.h>
#define PATH_SEP '/'
#define MAKE_DIR(p) mkdir((p), 0755)
#endif

#define COPY_BUFFER_SIZE 8192
#define MAX_PATH_LEN 1024

static void join_path(char *out, size_t out_size, const char *base, const char *name) {
    size_t len = strlen(base);
    if (len > 0 && (base[len - 1] == '/' || base[len - 1] == '\\')) {
        snprintf(out, out_size, "%s%s", base, name);
    } else {
        snprintf(out, out_size, "%s%c%s", base, PATH_SEP, name);
    }
}

static int is_dot_entry(const char *name) {
    return strcmp(name, ".") == 0 || strcmp(name, "..") == 0;
}

static const char *get_extension(const char *filename) {
    const char *dot = strrchr(filename, '.');
    if (!dot || dot == filename || strlen(dot) >= 16) {
        return "(no-ext)";
    }
    return dot;
}

static void record_extension(ScanStats *stats, const char *filename, unsigned long long size) {
    const char *ext = get_extension(filename);
    for (int i = 0; i < stats->ext_count; i++) {
        if (strcmp(stats->ext_stats[i].ext, ext) == 0) {
            stats->ext_stats[i].count++;
            stats->ext_stats[i].total_bytes += size;
            return;
        }
    }
    if (stats->ext_count < MAX_EXT_TYPES) {
        ExtStat *entry = &stats->ext_stats[stats->ext_count++];
        snprintf(entry->ext, sizeof(entry->ext), "%s", ext);
        entry->count = 1;
        entry->total_bytes = size;
    }
}

void format_size(unsigned long long bytes, char *buf, size_t buf_size) {
    const char *units[] = {"B", "KB", "MB", "GB", "TB"};
    double value = (double)bytes;
    int unit_idx = 0;
    while (value >= 1024.0 && unit_idx < 4) {
        value /= 1024.0;
        unit_idx++;
    }
    if (unit_idx == 0) {
        snprintf(buf, buf_size, "%llu %s", bytes, units[unit_idx]);
    } else {
        snprintf(buf, buf_size, "%.2f %s", value, units[unit_idx]);
    }
}

static void format_permissions(mode_t mode, char *out, size_t out_size) {
    snprintf(out, out_size, "%c%c%c%c",
             S_ISDIR(mode) ? 'd' : '-',
             (mode & S_IRUSR) ? 'r' : '-',
             (mode & S_IWUSR) ? 'w' : '-',
             (mode & S_IXUSR) ? 'x' : '-');
}

static void print_indent(int depth) {
    for (int i = 0; i < depth; i++) {
        printf("|   ");
    }
}

static int scan_recursive(const char *path, int depth, int show_tree, ScanStats *stats) {
    DIR *dir = opendir(path);
    if (!dir) {
        fprintf(stderr, "Xato: '%s' katalogini ochib bo'lmadi (%s)\n", path, strerror(errno));
        return -1;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (is_dot_entry(entry->d_name)) {
            continue;
        }

        char full_path[MAX_PATH_LEN];
        join_path(full_path, sizeof(full_path), path, entry->d_name);

        struct stat st;
        if (stat(full_path, &st) != 0) {
            fprintf(stderr, "Ogohlantirish: '%s' holatini o'qib bo'lmadi (%s)\n",
                    full_path, strerror(errno));
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            stats->total_dirs++;
            if (show_tree) {
                print_indent(depth);
                printf("+-- [DIR] %s/\n", entry->d_name);
            }
            scan_recursive(full_path, depth + 1, show_tree, stats);
        } else if (S_ISREG(st.st_mode)) {
            unsigned long long size = (unsigned long long)st.st_size;
            stats->total_files++;
            stats->total_bytes += size;
            record_extension(stats, entry->d_name, size);

            if (size >= stats->largest_size) {
                stats->largest_size = size;
                snprintf(stats->largest_file, sizeof(stats->largest_file), "%s", full_path);
            }

            if (show_tree) {
                char size_str[32];
                char perm_str[8];
                format_size(size, size_str, sizeof(size_str));
                format_permissions(st.st_mode, perm_str, sizeof(perm_str));
                print_indent(depth);
                printf("+-- %s  (%s, %s)\n", entry->d_name, size_str, perm_str);
            }
        }
    }

    closedir(dir);
    return 0;
}

int scan_directory(const char *path, int show_tree, ScanStats *stats) {
    memset(stats, 0, sizeof(*stats));
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Xato: '%s' mavjud katalog emas.\n", path);
        return -1;
    }
    if (show_tree) {
        printf("[ROOT] %s\n", path);
    }
    return scan_recursive(path, 0, show_tree, stats);
}

static int copy_single_file(const char *src, const char *dst, CopyStats *stats) {
    FILE *in = fopen(src, "rb");
    if (!in) {
        fprintf(stderr, "Xato: manba faylni ochib bo'lmadi '%s' (%s)\n", src, strerror(errno));
        stats->errors++;
        return -1;
    }

    FILE *out = fopen(dst, "wb");
    if (!out) {
        fprintf(stderr, "Xato: manzil faylni yaratib bo'lmadi '%s' (%s)\n", dst, strerror(errno));
        fclose(in);
        stats->errors++;
        return -1;
    }

    unsigned char buffer[COPY_BUFFER_SIZE];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), in)) > 0) {
        size_t written = fwrite(buffer, 1, bytes_read, out);
        if (written != bytes_read) {
            fprintf(stderr, "Xato: '%s' fayliga yozishda xatolik (%s)\n", dst, strerror(errno));
            fclose(in);
            fclose(out);
            stats->errors++;
            return -1;
        }
        stats->bytes_copied += written;
    }

    if (ferror(in)) {
        fprintf(stderr, "Xato: '%s' faylini o'qishda xatolik\n", src);
        fclose(in);
        fclose(out);
        stats->errors++;
        return -1;
    }

    fclose(in);
    fclose(out);
    stats->files_copied++;
    return 0;
}

static int ensure_dir_exists(const char *path, CopyStats *stats) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            return 0;
        }
        fprintf(stderr, "Xato: '%s' papka emas, fayl sifatida mavjud.\n", path);
        stats->errors++;
        return -1;
    }
    if (MAKE_DIR(path) != 0 && errno != EEXIST) {
        fprintf(stderr, "Xato: '%s' papkasini yaratib bo'lmadi (%s)\n", path, strerror(errno));
        stats->errors++;
        return -1;
    }
    stats->dirs_created++;
    return 0;
}

static int copy_directory_recursive(const char *src, const char *dst, CopyStats *stats) {
    if (ensure_dir_exists(dst, stats) != 0) {
        return -1;
    }

    DIR *dir = opendir(src);
    if (!dir) {
        fprintf(stderr, "Xato: '%s' katalogini ochib bo'lmadi (%s)\n", src, strerror(errno));
        stats->errors++;
        return -1;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (is_dot_entry(entry->d_name)) {
            continue;
        }

        char src_child[MAX_PATH_LEN];
        char dst_child[MAX_PATH_LEN];
        join_path(src_child, sizeof(src_child), src, entry->d_name);
        join_path(dst_child, sizeof(dst_child), dst, entry->d_name);

        struct stat st;
        if (stat(src_child, &st) != 0) {
            fprintf(stderr, "Ogohlantirish: '%s' o'tkazib yuborildi (%s)\n",
                    src_child, strerror(errno));
            stats->errors++;
            continue;
        }

        if (S_ISDIR(st.st_mode)) {
            copy_directory_recursive(src_child, dst_child, stats);
        } else if (S_ISREG(st.st_mode)) {
            copy_single_file(src_child, dst_child, stats);
        }
    }

    closedir(dir);
    return (stats->errors == 0) ? 0 : -1;
}

int copy_path(const char *src, const char *dst, CopyStats *stats) {
    memset(stats, 0, sizeof(*stats));

    struct stat src_st;
    if (stat(src, &src_st) != 0) {
        fprintf(stderr, "Xato: manba topilmadi '%s' (%s)\n", src, strerror(errno));
        stats->errors++;
        return -1;
    }

    if (S_ISDIR(src_st.st_mode)) {
        return copy_directory_recursive(src, dst, stats);
    }

    if (S_ISREG(src_st.st_mode)) {
        struct stat dst_st;
        if (stat(dst, &dst_st) == 0 && S_ISDIR(dst_st.st_mode)) {
            const char *slash = strrchr(src, '/');
            const char *bslash = strrchr(src, '\\');
            const char *base = src;
            if (slash && (!bslash || slash > bslash)) {
                base = slash + 1;
            } else if (bslash) {
                base = bslash + 1;
            }
            char target[MAX_PATH_LEN];
            join_path(target, sizeof(target), dst, base);
            return copy_single_file(src, target, stats);
        }
        return copy_single_file(src, dst, stats);
    }

    fprintf(stderr, "Xato: qo'llab-quvvatlanmaydigan fayl turi '%s'\n", src);
    stats->errors++;
    return -1;
}

static void find_recursive(const char *path, const char *query, long *match_count) {
    DIR *dir = opendir(path);
    if (!dir) {
        return;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (is_dot_entry(entry->d_name)) {
            continue;
        }

        char full_path[MAX_PATH_LEN];
        join_path(full_path, sizeof(full_path), path, entry->d_name);

        struct stat st;
        if (stat(full_path, &st) != 0) {
            continue;
        }

        if (strstr(entry->d_name, query) != NULL) {
            char size_str[32];
            if (S_ISDIR(st.st_mode)) {
                printf("  [DIR]  %s\n", full_path);
            } else {
                format_size((unsigned long long)st.st_size, size_str, sizeof(size_str));
                printf("  [FILE] %s (%s)\n", full_path, size_str);
            }
            (*match_count)++;
        }

        if (S_ISDIR(st.st_mode)) {
            find_recursive(full_path, query, match_count);
        }
    }

    closedir(dir);
}

int find_in_directory(const char *path, const char *query, long *match_count) {
    *match_count = 0;
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Xato: '%s' mavjud katalog emas.\n", path);
        return -1;
    }
    find_recursive(path, query, match_count);
    return 0;
}
