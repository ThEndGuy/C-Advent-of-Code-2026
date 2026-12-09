#include <stdio.h>
#include <stdint.h>
#include <string.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"

typedef struct {
    String_View seed;
    uint64_t start;
    uint64_t length;
} PWFile;

uint64_t sv_to_uint64_t(String_View sv_num) {

    int64_t result = 0;
    for (size_t i = 0; i < sv_num.count; i++) {
        uint8_t digit = (uint8_t)(sv_num.data[i] - '0');
        result = result * 10 + digit;
    }
    return result;
}




PWFile get_pwfile_from_file(const char *file_name) {
    String_Builder sb = {0};
    read_entire_file(file_name, &sb);
    String_View content = sb_to_sv(sb);

    sv_chop_by_delim(&content, ' '); // "Seed:"
    String_View seed = sv_chop_by_delim(&content, '\n');
    sv_chop_by_delim(&content, ' '); // "Password"
    sv_chop_by_delim(&content, ' '); // "start:"
    uint64_t pw_start = sv_to_uint64_t(sv_chop_by_delim(&content, '\n'));
    sv_chop_by_delim(&content, ' '); // "Password"
    sv_chop_by_delim(&content, ' '); // "length:"
    uint64_t pw_length = sv_to_uint64_t(sv_chop_by_delim(&content, '\n'));
    PWFile f = {
        .seed = seed,
        .start = pw_start - 1, // 0 indexed
        .length = pw_length, // 0 indexed
    };
    return f;
}

String_View pwfile_to_password_smart(PWFile *pwf, uint64_t extra_length) {
    if (pwf == NULL || pwf->length == 0) {
        return (String_View){0};
    }

    uint64_t first = pwf->start + extra_length;
    uint64_t last = first + pwf->length - 1;

    uint64_t seed_length = pwf->seed.count;
    uint64_t current_length = seed_length;

    uint64_t max_steps = 0;
    while (current_length <= last) {
        max_steps++;
        current_length += max_steps;
    }

    char *result = malloc((size_t)pwf->length);
    if (result == NULL) {
        fprintf(stderr, "ERROR: Could not allocate password buffer with %lu bytes\n", pwf->length);
        return (String_View){0};
    }

    for (uint64_t i = 0; i < pwf->length; i++) {
        uint64_t x_index = first + i; // we're trying to find the index of this

        // Walk backward through the steps until x is in the seed.
        for (uint64_t n = max_steps; n > 0; n--) {

            // String length BEFORE the step n
            uint64_t prev_step_len = seed_length + (n - 1) * n / 2;

            if (x_index >= prev_step_len) {
                // This find where x was in the previous step
                x_index = (2*n - 2) - (x_index - prev_step_len);
            }
        }

        result[i] = pwf->seed.data[x_index];
    }

    return (String_View){
        .data = result,
        .count = pwf->length,
    };
}


void pwfile_print(const PWFile *pwf) {
    printf("Seed = "SV_Fmt"\nStart = %lu\nLength = %lu\n", SV_Arg(pwf->seed), pwf->start, pwf->length);
}

String_View pwfile_to_password(const PWFile *pwf) {
    size_t size = pwf->length + pwf->start;
    char *pwbuffer = (char *)malloc(size + sizeof(char));
    size_t last = pwf->seed.count; // size of the seed
    memcpy(pwbuffer, pwf->seed.data, pwf->seed.count);
    size_t base = 0;
    while (last < size - 1) {
        for (size_t i = 0; i < base; i++) {
            pwbuffer[last++] = pwbuffer[2 * base - i - 2];
            if (last > size - 1) break;
        }
        base++;
    }
    String_View pw = {
        .data = pwbuffer + last - pwf->length,
        .count = pwf->length,
    };
    return pw;
}

int main(void) {
    PWFile f = get_pwfile_from_file(INPUT_FILE);
    String_View pw = pwfile_to_password(&f);
    printf("Password = "SV_Fmt"\n", SV_Arg(pw));
    String_View lpw = pwfile_to_password_smart(&f, 100000000000000);
    printf("Long Password = "SV_Fmt"\n", SV_Arg(lpw));
    return 0;
}
