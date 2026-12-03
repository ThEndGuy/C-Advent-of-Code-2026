#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define TEST_INPUT_FILE "test_input.txt"
#define INPUT_FILE "input.txt"


#define MAT_AT(f, x, y) (f)->matrix[((x) * ((f)->width)) + (y)]


typedef struct {
    bool *matrix;
    uint32_t width;
    uint32_t height;
} Forest;


Forest build_forest(const char *file_name) {
    Forest f = {0};
    String_Builder sb = {0};
    read_entire_file(file_name, &sb);
    String_View input = sb_to_sv(sb);
    uint32_t width = 0;
    uint32_t height = 0;
    for (size_t i = 0; i < input.count; i++) {
        if (input.data[i] == '\n') {
            if (width == 0) width = i;
            height++;
        }
    }
    f.width = width;
    f.height = height;
    f.matrix = (bool*)malloc(width * height * sizeof(bool));

    size_t mat_i = 0;
    for (size_t i = 0; i < input.count; i++) {
        switch (input.data[i]) {
        case '\n': continue;
        case '#': {
            f.matrix[mat_i++] = true;
            break;
        }
        case '.': {
            f.matrix[mat_i++] = false;
            break;
        }
        default: {
            printf("ERROR: Should be unreachable. Tried character %c", input.data[i]);
            break;
        }
        }
    }
    //printf("%lu, %u (%u x %u)\n", mat_i, (width * height), width, height);
    assert(mat_i == (width * height));

    sb_free(sb);
    return f;
}

void forest_free(Forest *f) {
    free(f->matrix);
}

// Checks from the top left square
uint64_t forest_check_gridaligned_square(const Forest *f, const uint64_t x, const uint64_t y) {
    uint64_t square_count = 0;
    if (x >= f->height  || y >= f->width) return 0;
    if (!MAT_AT(f, x, y)) return 0;
    for (uint64_t i = 1; i < f->width - y; i++) {
        // Bounds checking
        if (x + i > f->height || y + i > f->width) continue;
        if (MAT_AT(f, x + i, y    ) &&
            MAT_AT(f, x    , y + i) &&
            MAT_AT(f, x + i, y + i)) {

            // printf("Caught one at (%lu, %lu): (%lu, %lu), (%lu, %lu), (%lu, "
            //        "%lu)\n" , x, y, x + i, y, x, y + i, x + i, y + i);
            square_count++;
        }
    }
    return square_count;
}


uint64_t forest_check_all_gridaligned_squares(const Forest *f) {
    uint64_t squares_count = 0;
    for (uint64_t i = 0; i < f->width; i++) {
        for (uint64_t j = 0; j < f->height; j++) {
            squares_count += forest_check_gridaligned_square(f, i, j);
        }
    }
    return squares_count;
}

uint64_t forest_check_square(const Forest *f, const uint64_t x, const uint64_t y) {
    // Check to the right and down
    // Suppose we find (a, b)
    // We then find the vector (a - x, b - y) := (i, j)
    // Then check all the other possible locations:
    // (x, y) + (j, -i) -> Other adjacent vertex
    // (x, y) + (i, j) + (j, -i) -> Opposite vertex

    uint64_t square_count = 0;
    if (x >= f->width  || y >= f->height) return 0;
    if (!MAT_AT(f, x, y)) return 0;
    for (uint64_t i = 0; i < f->height - x; i++) {
        for (uint64_t j = 1; j < f->width - y; j++) {
            if (i == 0 && j == 0) continue;
            if (MAT_AT(f, x + i, y + j)) {
                // Since (x + i, y + j) is our current, then the vector is just (i, j)

                // Bounds checking
                if (x + j >= f->height || y < i ||
                    x + i + j >= f->height ||
                    y - i + j >= f->width) {
                    continue;
                }
                //printf("Checking (%lu, %lu) -> ", x + i, y + i);


                //printf("(i=%lu, j=%lu): (%lu, %lu), (%lu, %lu), (%lu, "
                //        "%lu), (%lu, "
                //        "%lu)->",
                //        i, j, x, y, x + i, y + j, x + j, y - i, x + i + j,
                //        y - i + j);

                if (MAT_AT(f, x + j, y - i) &&
                    MAT_AT(f, x + i + j, y - i + j)) {
                    //printf(" valid\n");
                    square_count++;
                } else {
                    //printf(" invalid\n");
                }
            }
        }
    }
    //if (square_count > 0) printf("Found %lu at (%lu, %lu)\n", square_count, x, y);
    return square_count;
}

uint64_t forest_check_all_squares(const Forest *f) {
    uint64_t squares_count = 0;
    for (uint64_t i = 0; i < f->height; i++) {
        for (uint64_t j = 0; j < f->width; j++) {
            squares_count += forest_check_square(f, i, j);
        }
    }
    return squares_count;
}

void forest_print(const Forest *f) {
    for (uint64_t i = 0; i < f->width; i++) {
        for (uint64_t j = 0; j < f->height; j++) {
            if (MAT_AT(f, i, j) == true) {
                printf("#");
            } else {
                printf(".");
            }
        }
        printf("\n");
    }
}

int main(void) {
    Forest f = build_forest(INPUT_FILE);
    printf("Forest: %u x %u\n", f.width, f.height);
    uint64_t all_ga_sqrs = forest_check_all_gridaligned_squares(&f);
    printf("Grid aligned square count = %lu\n", all_ga_sqrs);
    uint64_t all_sqrs = forest_check_all_squares(&f);
    printf("Square count = %lu\n", all_sqrs);
    // forest_print(&f);
}
