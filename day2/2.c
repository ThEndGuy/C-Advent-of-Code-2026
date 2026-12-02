#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"


typedef struct {
    String_View pts;
    uint8_t pos;
} Waypoints;

uint8_t pos_mod(uint8_t num, uint8_t mod) {
    int8_t r = num % mod;
    return r >= 0 ? r : r + mod;
}

uint8_t waypoint_find(Waypoints *wp, const char dest) {
    size_t size = wp->pts.count;
    size_t length = 0;
    while (true) {
        wp->pos = pos_mod(wp->pos + 1, size);
        length++;
        // printf("%d -> %c\n", wp->pos, wp->pts.items[wp->pos]);
        if (wp->pts.items[wp->pos] == dest) break;
    }
    return length;
}

uint32_t get_distance(const char *file_name, const char *waypoints) {
    String_Builder sb = {0};
    read_entire_file(file_name, &sb);

    String_View program = sb_to_sv(sb);
    String_View pts = sv_from_cstr(waypoints);
    Waypoints wp = {
        .pts = pts,
        .pos = 0,
    };
    uint32_t total_distance = 0;
    while (program.count > 0) {
        char dest = *program.data;
        if (dest == '\n') break; // end
        total_distance += waypoint_find(&wp, dest);
        sv_chop_left(&program, 1);
    }
    return total_distance;
}

int main(void) {

    uint32_t total_distance = get_distance("input.txt", "roygbv");
    printf("(Part 1) Total distance  = %d\n", total_distance);

    return 0;
}
