#include <stdint.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"

#define DEBUGGING false



uint64_t count_nls(const String_View *sv) {
    uint64_t nls = 0;
    for (size_t i = 0; i < sv->count; i++) {
        if (sv->data[i] == '\n') nls++;
    }
    return nls;
}


bool barcode_is_eq(char first, char second) {
    if (first == second) return true;
    if (first == '?' || second == '?') return true;
    return false;
}

// ACTUALLY a pointer to a char, not strings
bool barcode_force_eq(char *first, char *second) {
    if (*first == *second) return true;
    if (*first == '?') {
        *first = *second;
        return true;
    }
    if (*second == '?') {
        *second = *first;
        return true;
    }
    return false;
}

bool barcode_check_candidate(String_View barcode, String_View *candidate) {
    if (DEBUGGING) printf("    barcode = "SV_Fmt", candidate = "SV_Fmt"\n", SV_Arg(barcode), SV_Arg(*candidate));
    for (size_t i = 0; i < barcode.count; i++) {
        size_t candidate_idx = i % candidate->count;
        if (!barcode_force_eq(&barcode.data[i], &candidate->data[candidate_idx])) {
            if (DEBUGGING) printf("      Not equal %c != %c (at %lu, %lu)\n", barcode.data[i],
                   candidate->data[candidate_idx], i, candidate_idx);
            return false;
        }
    }
    if (DEBUGGING) printf("      Candidate found -> "SV_Fmt"\n", SV_Arg(*candidate));
    return true;
}

// Passes a copy so we can "modify it" it
uint64_t barcode_check_region(String_View barcode, uint64_t end) {
    if (DEBUGGING) printf("  Checking region `"SV_Fmt"`\n", end, barcode.data);

    uint64_t start_idx = 0;
    uint64_t end_idx = end;
    while (end_idx < barcode.count) {
        if (barcode_is_eq(barcode.data[start_idx], barcode.data[end_idx])) {
            if (start_idx == end - 1) break; // we found a possible candidate
            start_idx++;
            end_idx++;
            continue;
        }
        return 0;
    }
    String_View candidate = {
        .data = malloc(end * sizeof(char)),
        .count = end,
    };
    strncpy(candidate.data, &barcode.data[0], end * sizeof(char));

    String_View barcodecpy = {
        .data = malloc(barcode.count * sizeof(char)),
        .count = barcode.count,
    };
    strncpy(barcodecpy.data, &barcode.data[0], barcode.count * sizeof(char));

    if (barcode_check_candidate(barcodecpy, &candidate)) {
        free(candidate.data);
        return end;
    }
    free(candidate.data);
    return 0;
}


// This passes a copy which is not ideal but its fine
uint64_t get_line_min_barcode_instructions(String_View file_content) {
    uint64_t total_instructs = 0;
    while (file_content.count > 0) {
        String_View next = sv_chop_by_delim(&file_content, '\n');
        if (DEBUGGING) printf("Parsing: "SV_Fmt"\n", SV_Arg(next));

        uint64_t end_idx = 1;
        bool found = false;

        while (end_idx < next.count) {
            if (!barcode_is_eq(next.data[end_idx], next.data[0])) {
                end_idx++;
                continue;
            }
            if (DEBUGGING) printf("  "SV_Fmt": end_idx = %d (%c = %c)\n", SV_Arg(next), end_idx, next.data[0], next.data[end_idx]);
            uint64_t region_reps = barcode_check_region(next, end_idx);
            if (region_reps > 0) {
                found = true;
                total_instructs += region_reps;
                break;
            }
            end_idx++;
        }
        if (!found) {
            // if not found, then it means theres no repetitions and must add all
            total_instructs += next.count;
        }

    }
    return total_instructs;
}

uint64_t get_min_barcode_instruction(String_View file_content) {
    uint64_t nls = count_nls(&file_content);
    char *data = (char*)malloc((file_content.count - nls) * sizeof(char));
    String_View full_barcode = {
        .count = file_content.count - nls,
    };
    size_t bcd_idx = 0;
    for (size_t i = 0; i < file_content.count; i++) {
        if (file_content.data[i] == '\n') continue;
        data[bcd_idx++] = file_content.data[i];
    }
    full_barcode.data = data;
    printf(SV_Fmt"\n", SV_Arg(full_barcode));

    uint64_t end_idx = 1;
    bool found = false;

    while (end_idx < full_barcode.count) {
        if (!barcode_is_eq(full_barcode.data[end_idx], full_barcode.data[0])) {
            end_idx++;
            continue;
        }
        if (DEBUGGING) printf("  "SV_Fmt": end_idx = %d (%c = %c)\n", SV_Arg(full_barcode), end_idx, full_barcode.data[0], full_barcode.data[end_idx]);
        uint64_t region_reps = barcode_check_region(full_barcode, end_idx);
        if (region_reps > 0) {
            return region_reps;
        }
        end_idx++;
    }
    return (uint64_t)full_barcode.count;
}



int main(void) {
    String_Builder sb = {0};
    read_entire_file(INPUT_FILE, &sb);
    String_View sv = sb_to_sv(sb);
    uint64_t line_min_instructions = get_line_min_barcode_instructions(sv);
    printf("Line min instructions = %lu\n", line_min_instructions);

    uint64_t min_instruction = get_min_barcode_instruction(sv);
    printf("Single line instruction = %lu\n", min_instruction);

    return 0;
}
