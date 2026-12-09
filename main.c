#include "fs_ops.h"

#include <stdio.h>
#include <string.h>

static void print_usage(const char *prog) {
    printf("Foydalanish:\n");
    printf("  %s                    Interaktiv menyuni ochish\n", prog);
    printf("  %s scan <katalog>     Katalogni rekursiv skanerlash va daraxtini chiqarish\n", prog);
    printf("  %s copy <manba> <manzil> Fayl yoki katalogni rekursiv nusxalash\n", prog);
    printf("  %s find <katalog> <nom>  Katalog ichidan fayl/papka qidirish\n", prog);
}

static void print_scan_summary(const ScanStats *stats) {
    char total_str[32];
    char largest_str[32];
    format_size(stats->total_bytes, total_str, sizeof(total_str));
    format_size(stats->largest_size, largest_str, sizeof(largest_str));

    printf("\n--- Katalog statistikasi ---\n");
    printf("Papkalar soni : %ld\n", stats->total_dirs);
    printf("Fayllar soni  : %ld\n", stats->total_files);
    printf("Umumiy hajm   : %s (%llu bayt)\n", total_str, stats->total_bytes);
    if (stats->total_files > 0) {
        printf("Eng katta fayl: %s (%s)\n", stats->largest_file, largest_str);
    }

    if (stats->ext_count > 0) {
        printf("\nFayl kengaytmalari bo'yicha:\n");
        for (int i = 0; i < stats->ext_count; i++) {
            char ext_size[32];
            format_size(stats->ext_stats[i].total_bytes, ext_size, sizeof(ext_size));
            printf("  %-10s : %ld ta fayl (%s)\n",
                   stats->ext_stats[i].ext,
                   stats->ext_stats[i].count,
                   ext_size);
        }
    }
}

static void run_scan(const char *path) {
    ScanStats stats;
    if (scan_directory(path, 1, &stats) == 0) {
        print_scan_summary(&stats);
    }
}

static void run_copy(const char *src, const char *dst) {
    CopyStats stats;
    int rc = copy_path(src, dst, &stats);
    char copied_str[32];
    format_size(stats.bytes_copied, copied_str, sizeof(copied_str));

    printf("\n--- Nusxalash natijasi ---\n");
    printf("Yaratilgan papkalar : %ld\n", stats.dirs_created);
    printf("Nusxalangan fayllar : %ld\n", stats.files_copied);
    printf("Nusxalangan hajm    : %s (%llu bayt)\n", copied_str, stats.bytes_copied);
    printf("Xatolar soni        : %d\n", stats.errors);
    if (rc == 0) {
        printf("Holat: Muvaffaqiyatli yakunlandi.\n");
    }
}

static void run_find(const char *path, const char *query) {
    long matches = 0;
    printf("'%s' ichidan '%s' qidirilmoqda:\n", path, query);
    if (find_in_directory(path, query, &matches) == 0) {
        printf("Jami topildi: %ld ta natija.\n", matches);
    }
}

static void read_line(const char *prompt, char *buf, size_t size) {
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    size_t len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
}

static void interactive_menu(void) {
    char choice[16];
    char path1[512];
    char path2[512];

    while (1) {
        printf("\n========================================\n");
        printf("  Fayl Tizimi Utilitasi (OS 4-topshiriq)\n");
        printf("========================================\n");
        printf("1. Katalogni rekursiv aylanish (scan)\n");
        printf("2. Fayl yoki katalogni nusxalash (copy)\n");
        printf("3. Katalog ichidan qidirish (find)\n");
        printf("0. Chiqish\n");
        read_line("Tanlovni kiriting: ", choice, sizeof(choice));

        if (strcmp(choice, "1") == 0) {
            read_line("Katalog yo'lini kiriting (masalan . ): ", path1, sizeof(path1));
            if (path1[0] != '\0') {
                run_scan(path1);
            }
        } else if (strcmp(choice, "2") == 0) {
            read_line("Manba (fayl yoki papka): ", path1, sizeof(path1));
            read_line("Manzil (yangi yo'l): ", path2, sizeof(path2));
            if (path1[0] != '\0' && path2[0] != '\0') {
                run_copy(path1, path2);
            }
        } else if (strcmp(choice, "3") == 0) {
            read_line("Katalog yo'li: ", path1, sizeof(path1));
            read_line("Qidirilayotgan nom/kengaytma: ", path2, sizeof(path2));
            if (path1[0] != '\0' && path2[0] != '\0') {
                run_find(path1, path2);
            }
        } else if (strcmp(choice, "0") == 0 || choice[0] == '\0') {
            printf("Dastur yakunlandi.\n");
            break;
        } else {
            printf("Noto'g'ri tanlov. Qayta urinib ko'ring.\n");
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc == 1) {
        interactive_menu();
        return 0;
    }

    if (strcmp(argv[1], "scan") == 0 && argc == 3) {
        run_scan(argv[2]);
        return 0;
    }
    if (strcmp(argv[1], "copy") == 0 && argc == 4) {
        run_copy(argv[2], argv[3]);
        return 0;
    }
    if (strcmp(argv[1], "find") == 0 && argc == 4) {
        run_find(argv[2], argv[3]);
        return 0;
    }

    print_usage(argv[0]);
    return 1;
}
