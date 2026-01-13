#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <getopt.h>
#include <string.h>

typedef struct {
    int number; //-n
    int number_nonblank; //-b
    int show_ends; //-E
    int squeeze_blank; //-s
    int show_tabs; //-T
    int show_nonprinting; //-v
} Flags;

void print_char(unsigned char c, Flags flags) {
    if (flags.show_tabs && c == '\t') {
        printf("^I");
    } else if (flags.show_nonprinting) {
        if (c >= 32 && c != 127) {
            putchar(c);
        } else if (c == 127) {
            printf("^?");
        } else {
            printf("^%c", c ^ 64);
        }
    } else {
        putchar(c);
    }
}

int main(int argc, char *argv[]) {
    Flags flags = {0};
    int opt;
    static struct option long_opts[] = {
        {"number", no_argument, 0, 'n'},
        {"number-nonblank", no_argument, 0, 'b'},
        {"show-ends", no_argument, 0, 'E'},
        {"squeeze-blank", no_argument, 0, 's'},
        {"show-tabs", no_argument, 0, 'T'},
        {"show-nonprinting", no_argument, 0, 'v'},
        {0, 0, 0, 0}
    };
    
    while ((opt = getopt_long(argc, argv, "benstuvET", long_opts, NULL)) != -1) {
        switch (opt) {
            case 'b': flags.number_nonblank = 1; break;
            case 'e': flags.show_ends = 1; flags.show_nonprinting = 1; break;
            case 'E': flags.show_ends = 1; break;
            case 'n': flags.number = 1; break;
            case 's': flags.squeeze_blank = 1; break;
            case 't': flags.show_tabs = 1; flags.show_nonprinting = 1; break;
            case 'T': flags.show_tabs = 1; break;
            case 'v': flags.show_nonprinting = 1; break;
            default: return 1;
        }
    }

    if (optind >= argc) {
        fprintf(stderr, "s21_cat: missing file operand\n");
        return 1;
    }

    int displayed_line_num = 1;
    int prev_was_blank = 0;

    for (int i = optind; i < argc; i++) {
        FILE *fp = fopen(argv[i], "r");
        if (!fp) {
            perror(argv[i]);
            continue;
        }

        char *line = NULL;
        size_t len = 0;
        ssize_t read;

        while ((read = getline(&line, &len, fp)) != -1) {
            int is_blank = (read == 1 && line[0] == '\n');

            if (flags.squeeze_blank && is_blank && prev_was_blank) {
                continue;
            }

            int should_number = 0;

            if (flags.number) {
                should_number = 1;
            } else if (flags.number_nonblank && !is_blank) {
                should_number = 1;
            }

            if (should_number) {
                printf("%6d\t", displayed_line_num);
            }

            for (ssize_t j = 0; j < read; j++) {
                if (line[j] == '\n') {
                    if (flags.show_ends) {
                        putchar('$');
                    }
                    putchar('\n');
                } else {
                    print_char((unsigned char)line[j], flags);
                }
            }

            if (!is_blank || !flags.number_nonblank || flags.number) {
                displayed_line_num++;
            }

            prev_was_blank = is_blank;
        }

        free(line);
        fclose(fp);
    }

    return 0;
}
    