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
    do {
        wp->pos = pos_mod(wp->pos + 1, size);
        length++;
    } while (wp->pts.items[wp->pos] != dest);
    return length;
}

uint8_t waypoint_dist(const Waypoints *wp, const char start, const char end) {
    size_t size = wp->pts.count;
    uint8_t curr_pos = 0;
    while (wp->pts.data[curr_pos] != start) {
        curr_pos = pos_mod(curr_pos + 1, size); // start pos
    }
    uint8_t length = 0;
    while (length == 0 || wp->pts.data[curr_pos] != end) {
        curr_pos = pos_mod(curr_pos + 1, size);
        length++;
    }
    return length;
}

uint32_t get_distance(String_View program, const char *wp_order) {
    String_View pts = sv_from_cstr(wp_order);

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

uint32_t get_opt_distance(String_View program, const char *wp_order) {
    String_View pts = sv_from_cstr(wp_order);
    Waypoints wp = {
        .pts = sv_from_cstr(wp_order),
        .pos = 0,
    };
    uint32_t *waypoint_counts = (uint32_t *)malloc(pts.count * sizeof(uint32_t));
    memset(waypoint_counts, 0, pts.count * sizeof(uint32_t));

    // Count frequency of each char in program
    for (size_t i = 0; i < program.count; i++) {
        for (size_t j = 0; j < pts.count; j++) {
            if (program.data[i] == pts.data[j]) {
                waypoint_counts[j] += 1;
            }
        }
    }

    uint32_t length = 0;
    size_t last_valid_index = 0;

    // This takes advantage of the fact that all distances between the steps
    // are 6 ALWAYS, except for the last one. So we multiply count - 1 by * then
    // calculate the last distance
    for (size_t i = 0; i < pts.count; i++) {
        size_t j = pos_mod(pts.count - i, pts.count);
        if (waypoint_counts[j] > 0) {
            length += (waypoint_counts[j] - 1) * pts.count;
            if (j != 0) {
                uint32_t extra = waypoint_dist(&wp, pts.data[last_valid_index], pts.data[j]);
                length += extra;
            } else {
                length += pts.count;
            }
            last_valid_index = j;
        }
    }
    free(waypoint_counts);
    return length;
}

int main(void) {
    String_Builder sb = {0};
    read_entire_file("input.txt", &sb);
    String_View program = sb_to_sv(sb);
    const char *wp_order = "roygbv";

    uint32_t total_distance = get_distance(program, wp_order);
    printf("(Part 1) Total distance     = %d\n", total_distance);
    uint32_t opt_distance = get_opt_distance(program, wp_order);
    printf("(Part 2) Optimized distance = %u\n", opt_distance);

    return 0;
}
