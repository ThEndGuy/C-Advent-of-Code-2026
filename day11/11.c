#include <assert.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>


#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"

typedef enum {
    COND_NONE,
    COND_LT,
    COND_GT,
} ACC_COND;


int64_t sv_to_int64_t(String_View sv_num) {
    int64_t parity = 1;
    if (sv_num.items[0] == '-') {
        parity = -1;
        sv_chop_left(&sv_num, 1);
    }

    uint64_t result = 0;
    for (size_t i = 0; i < sv_num.count; i++) {
        uint8_t digit = (uint8_t)(sv_num.data[i] - '0');
        result = result * 10 + digit;
    }
    return (int64_t)result * parity;
}


int64_t find_id(String_View *content, int64_t start) {
    int64_t acc = start;


    while (content->count > 0) {
        bool add = false;
        int64_t num, cond_num;
        ACC_COND cond = COND_NONE;

        sv_chop_by_delim(content, ' '); // "acc"
        sv_chop_by_delim(content, ' '); // "="
        char next = content->items[0];
        if (next == 'a') { // Addition
            add = true;
            sv_chop_by_delim(content, ' '); // "acc"
            assert(content->items[0] == '+');
            sv_chop_by_delim(content, ' '); // "+"
            size_t i = 0;
            while (content->items[i] != ' ' && content->items[i] != '\n') {
                i++;
            }
            String_View sv_num = sv_chop_left(content, i);
            num = sv_to_int64_t(sv_num);
        } else {
            assert(isdigit(next) != 0 || next == '-');
            String_View sv_num = sv_chop_by_delim(content, ' ');
            assert(content->items[0] == '-');
            sv_chop_by_delim(content, ' '); // "-"
            while (content->items[0] != ' ' && content->items[0] != '\n') {
                sv_chop_left(content, 1); // "acc"
            }
            num = sv_to_int64_t(sv_num);
        }

        // Now parsing the conditional
        //printf(SV_Fmt"\n", SV_Arg(*content));
        if (content->items[0] == ' ') {
            sv_chop_left(content, 1); // " "
            sv_chop_by_delim(content, ' '); // "if"
            sv_chop_by_delim(content, ' '); // "acc"
            if (content->items[0] == '<') {
                cond = COND_LT;
            } else if (content->items[0] == '>') {
                cond = COND_GT;
            } else {
                UNREACHABLEF("Invalid character `%c`", content->items[0]);
            }
            sv_chop_by_delim(content, ' '); // "> or <"
            String_View sv_cond_num = sv_chop_by_delim(content, '\n');
            cond_num = sv_to_int64_t(sv_cond_num);
        } else {
            sv_chop_by_delim(content, '\n');
            cond_num = 0;
        }
        // Now for parsing
        //printf("acc = %ld, num = %ld, cond_num = %ld ", acc, num, cond_num);

        // condition
        switch (cond) {
        case COND_NONE: {} break;
        case COND_GT: {
            if (acc <= cond_num) continue;
        } break;
        case COND_LT: {
            if (acc >= cond_num) continue;
        } break;
        }

        if (add) {
            acc = acc + num;
        } else {
            acc = num - acc;
        }

    }
    return acc;
}

int main(void) {
    String_Builder sb = {0};
    read_entire_file(INPUT_FILE, &sb);
    String_View content = sb_to_sv(sb);
    uint64_t acc = find_id(&content, 2026);
    printf("Acc = %lu\n", acc);

    return 0;
}
