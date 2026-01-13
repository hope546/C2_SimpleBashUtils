#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
#include <getopt.h>

typedef struct {
    int ignore_case;  // -i
    int invert_match;  // -v
    int count_only;  // -c
    int files_with_matches;  // -l
    int line_number;  // -n
    int pattern_count;
    char **patterns;
} Flags;

int match_line(const char *line, Flags *flags) {
    int matched = 0;
    regex_t regex;
    int cflags = REG_EXTENDED | (flags->ignore_case ? REG_ICASE : 0);

    for (int i = 0; i < flags->pattern_count; i++) {
        if (regcomp(&regex, flags->patterns[i], cflags) != 0) {
            continue;
        }
        if (regexec(&regex, line, 0, NULL, 0) == 0) {
            matched = 1;
            regfree(&regex);
            break;
        }
        regfree(&regex);
    }
    return matched;
}

int process_file(const char *filename, Flags *flags) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        perror(filename);
        return 0;
    }

    char *line = NULL;
    size_t len = 0;
    ssize_t read;
    int line_num = 0;
    int match_count = 0;

    while ((read = getline(&line, &len, fp)) != -1) {
        line_num++;
        if (read > 0 && line[read - 1] == '\n') {
            line[read - 1] = '\0';
        }

        int is_match = match_line(line, flags);
        if (flags->invert_match) is_match = !is_match;

        if (is_match) {
            match_count++;
            if (flags->count_only || flags->files_with_matches) {
            } else {
                if (flags->line_number) {
                    printf("%s:%d:", filename, line_num);
                } else {
                    printf("%s:", filename);
                }
                printf("%s\n", line);
            }
        }
    }

    free(line);
    fclose(fp);
    return match_count;
}

int main(int argc, char *argv[]) {
    Flags flags = {0};
    flags.patterns = malloc(sizeof(char*) * argc);
    if (!flags.patterns) return 1;

    int opt;
    while ((opt = getopt(argc, argv, "e:ivcln")) != -1) {
        switch (opt) {
            case 'e':
                flags.patterns[flags.pattern_count++] = optarg;
                break;
            case 'i':
                flags.ignore_case = 1;
                break;
            case 'v':
                flags.invert_match = 1;
                break;
            case 'c':
                flags.count_only = 1;
                break;
            case 'l':
                flags.files_with_matches = 1;
                break;
            case 'n':
                flags.line_number = 1;
                break;
            default:
                fprintf(stderr, "Usage: s21_grep [-e pattern] [-i] [-v] [-c] [-l] [-n] pattern [file...]\n");
                free(flags.patterns);
                return 1;
        }
    }

    if (flags.pattern_count == 0) {
        if (optind >= argc) {
            fprintf(stderr, "s21_grep: no pattern specified\n");
            free(flags.patterns);
            return 1;
        }
        flags.patterns[flags.pattern_count++] = argv[optind++];
    }

    if (optind >= argc) {
        fprintf(stderr, "s21_grep: no input files\n");
        free(flags.patterns);
        return 1;
    }

    for (int i = optind; i < argc; i++) {
        int matches = process_file(argv[i], &flags);

        if (flags.files_with_matches && matches > 0) {
            printf("%s\n", argv[i]);
        } else if (flags.count_only) {
            if (argc - optind > 1) {
                printf("%s:%d\n", argv[i], matches);
            } else {
                printf("%d\n", matches);
            }
        }
    }

    free(flags.patterns);
    return 0;
}