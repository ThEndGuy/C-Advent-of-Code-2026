#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE1 "test_input1.txt"
#define TEST_INPUT_FILE2 "test_input2.txt"
#define TEST_INPUT_FILE3 "test_input3.txt"

#define MBAT(mb, x, y) (mb)->tiles[(x) + ((y) * (mb)->width)]


typedef enum {
    TRACE_DAMAGED = 0,
    TRACE_OBSTRUCT = 1,

    TRACE_DU = 2,
    TRACE_LR = 3,
    TRACE_DR = 5,
    TRACE_DL = 7,
    TRACE_UR = 11,
    TRACE_UL = 13,
} Trace;

void trace_print(Trace trace) {
    switch (trace) {
    case TRACE_DAMAGED:  printf("%s", "."); break;
    case TRACE_OBSTRUCT: printf("%s", "#"); break;
    case TRACE_DU:       printf("%s", "│"); break;
    case TRACE_LR:       printf("%s", "─"); break;
    case TRACE_DR:       printf("%s", "┌"); break;
    case TRACE_DL:       printf("%s", "┐"); break;
    case TRACE_UR:       printf("%s", "└"); break;
    case TRACE_UL:       printf("%s", "┘"); break;
    }
}

typedef struct {
    Trace *tiles;
    uint64_t width;
    uint64_t height;
} Mainboard;

Mainboard mainboard_from_sv(String_View *sv) {
    // get sizes
    uint64_t width = 0;
    uint64_t height = 0;
    for (size_t i = 0; i < sv->count; i++) {
      if (sv->items[i] == '\n') {
          height++;
          if (width == 0) width = i;
      }
    }
    Mainboard mb = {
        .tiles = (Trace*)malloc(height * width * sizeof(Trace)),
        .width = width,
        .height = height,
    };
    for (size_t y = 0; y < mb.height; y++) {
        for (size_t x = 0; x < mb.width; x++) {
            switch (sv->data[x + y * (mb.width+1)]) {
            case '#': {
                MBAT(&mb, x, y) = TRACE_OBSTRUCT;
            } break;
            case '.': {
                MBAT(&mb, x, y) = TRACE_DAMAGED;
            } break;
            case '|': {
                MBAT(&mb, x, y) = TRACE_DU;
            } break;
            case '-': {
                MBAT(&mb, x, y) = TRACE_LR;
            } break;
            case 'F': {
                MBAT(&mb, x, y) = TRACE_DR;
            } break;
            case '7': {
                MBAT(&mb, x, y) = TRACE_DL;
            } break;
            case 'L': {
                MBAT(&mb, x, y) = TRACE_UR;
            } break;
            case 'J': {
                MBAT(&mb, x, y) = TRACE_UL;
            } break;
            default: {
                UNREACHABLEF("mainboard_from_sv: got %c", sv->data[x + y * (mb.width+1)]);
            } break;
            }
        }
    }
    return mb;
}

bool mainboard_is_valid(const Mainboard *mb, uint64_t x, uint64_t y) {
    return ((uint64_t)x < mb->width && (uint64_t)y < mb->height);
}

bool mainboard_solve_pos(Mainboard *mb, uint64_t x, uint64_t y) {
    if (MBAT(mb, x, y) != TRACE_DAMAGED) return false;
    bool down   = false;
    bool up     = false;
    bool left   = false;
    bool right  = false;

    bool ddown  = false; // stands for "damaged down"
    bool dup    = false;
    bool dleft  = false;
    bool dright = false;

    if (mainboard_is_valid(mb, x, y - 1)) { // UP
        Trace mbup = MBAT(mb, x, y - 1);
        if (mbup == TRACE_DL || mbup == TRACE_DR || mbup == TRACE_DU) {
            up = true;
        } else if (mbup == TRACE_DAMAGED) {
            dup = true;
        }
    }
    if (mainboard_is_valid(mb, x, y + 1)) { // DOWN
        Trace mbdown = MBAT(mb, x, y + 1);
        if (mbdown == TRACE_UL || mbdown == TRACE_UR || mbdown == TRACE_DU) {
            down = true;
        } else if (mbdown == TRACE_DAMAGED) {
            ddown = true;
        }
    }
    if (mainboard_is_valid(mb, x - 1, y)) { // LEFT
        Trace mbleft = MBAT(mb, x - 1, y);
        if (mbleft == TRACE_UR || mbleft == TRACE_DR || mbleft == TRACE_LR) {
            left = true;
        } else if (mbleft == TRACE_DAMAGED) {
            dleft = true;
        }
    }
    if (mainboard_is_valid(mb, x + 1, y)) { // RIGHT
        Trace mbright = MBAT(mb, x + 1, y);
        if (mbright == TRACE_UL || mbright == TRACE_DL || mbright == TRACE_LR) {
            right = true;
        } else if (mbright == TRACE_DAMAGED) {
            dright = true;
        }
    }
    //printf("At (%lu, %lu) -> %d %d %d %d | %d %d %d %d\n", x, y, up, down, left, right, dup, ddown, dleft, dright);
    Trace result;
    if (up + down + left + right == 2) {
        // we're sure about the two directions
        if (down && up) result = TRACE_DU;

        if (down && left) result = TRACE_DL;
        if (down && right) result = TRACE_DR;

        if (up && left) result = TRACE_UL;
        if (up && right) result = TRACE_UR;

        if (left && right) result = TRACE_LR;
    } else if (up + down + left + right == 1 &&
               dup + ddown + dleft + dright == 1) {// 1 direction unknown
        if (up) {
            if (ddown) result = TRACE_DU;
            if (dleft) result = TRACE_UL;
            if (dright) result = TRACE_UR;
        } else if (down) {
            if (dup) result = TRACE_DU;
            if (dleft) result = TRACE_DL;
            if (dright) result = TRACE_DR;
        } else if (left) {
            if (dright) result = TRACE_LR;
            if (dup) result = TRACE_UL;
            if (ddown) result = TRACE_DL;
        } else if (right) {
          if (dleft) result = TRACE_LR;
          if (dup) result = TRACE_UR;
          if (ddown) result = TRACE_DR;
        }
    } else if (up + down + left + right == 0 && dup + ddown + dleft + dright == 2) {
        if (ddown && dup) result = TRACE_DU;
        if (ddown && dleft) result = TRACE_DL;

        if (ddown && dright) result = TRACE_DR;
        if (dup && dleft) result = TRACE_UL;

        if (dup && dright) result = TRACE_UR;
        if (dleft && dright) result = TRACE_LR;
    } else {
        return false;
        //UNREACHABLEF("mainboard_solve_pos: Should not reach this: %d %d %d %d | %d %d %d %d", down, up, left, right, ddown, dup, dleft, dright);
    }
    MBAT(mb, x, y) = result;
    return true;
}

bool mainboard_solve_step(Mainboard *mb) {
    bool changed = false;
    for (size_t y = 0; y < mb->height; y++) {
        for (size_t x = 0; x < mb->width; x++) {
            if (mainboard_solve_pos(mb, x, y)) changed = true;
        }
    }
    return changed;
}

void mainboard_solve(Mainboard *mb) {
    while (mainboard_solve_step(mb));
}

uint64_t mainboard_get_cost(const Mainboard *mb) {
    uint64_t cost = 0;
    for (size_t y = 0; y < mb->height; y++) {
        for (size_t x = 0; x < mb->width; x++) {
            Trace curr = MBAT(mb, x, y);
            if (curr == TRACE_OBSTRUCT) continue;
            uint64_t factor = 1 + (x * 1000) + y;
            cost += (uint64_t)curr * factor;
        }
    }
    return cost;
}

void mainboard_print(const Mainboard *mb) {
    for (size_t y = 0; y < mb->height; y++) {
        for (size_t x = 0; x < mb->width; x++) {
            trace_print(MBAT(mb, x, y));
        }
        printf("\n");
    }
}

int main(void) {
    String_Builder sb = {0};
    read_entire_file(INPUT_FILE, &sb);
    String_View content = sb_to_sv(sb);
    Mainboard mb = mainboard_from_sv(&content);
    //mainboard_print(&mb);
    mainboard_solve(&mb);
    //mainboard_print(&mb);
    uint64_t cost = mainboard_get_cost(&mb);
    printf("cost = %lu\n", cost);

    return 0;
}
