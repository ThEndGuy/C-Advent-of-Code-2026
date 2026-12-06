#include <stdbool.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"

#define TEST_DATA_SIZE 9
#define DATA_SIZE 1681


typedef struct {
    uint64_t x;
    uint64_t y;
} V2;


typedef struct ID ID;
struct ID {
    String_View name;
    union {
        uint64_t closest_corner_distance[4];
        uint64_t distance; // general distance
    };

    ID *connections[4];
    uint8_t connections_count;
};

typedef struct {
    ID *items;
    size_t count;
} IDs;

bool id_in_ids(const IDs *ids, ID id) {
    for (size_t i = 0; i < ids->count; i++) {
        if (sv_eq(ids->items[i].name, id.name)) {
            return true;
        }
    }
    return false;
}

ID *find_id_by_name(const IDs *ids, String_View name) {
    for (size_t i = 0; i < ids->count; i++) {
        if (sv_eq(ids->items[i].name, name)) {
            return &ids->items[i];
        }
    }
    return NULL;
}

IDs ids_build(String_View *content, uint64_t content_size) {
    IDs ids = {
        .items = (ID*)malloc(content_size * sizeof(ID)),
        .count = 0
    };

    while (content->count > 0) {
        String_View line = sv_chop_by_delim(content, '\n');
        String_View parent_name = sv_chop_by_delim(&line, '-');
        ID *parent = find_id_by_name(&ids, parent_name);
        if (parent == NULL) {
            parent = &ids.items[ids.count++];
            *parent = (ID) {
                .name = parent_name,
            };
        }

        while (line.count > 0) {

            String_View child_name = sv_chop_by_delim(&line, ',');

            ID *child = find_id_by_name(&ids, child_name);
            if (child == NULL) {
                child = &ids.items[ids.count++];
                *child = (ID) {
                    .name = child_name,
                    .connections[0] = parent,
                    .connections_count = 1,
                };
            } else {
                child->connections[child->connections_count++] = parent;
            }
            parent->connections[parent->connections_count++] = child;

        }
    }
    return ids;
}

void ids_free(IDs *ids) {
    free(ids->items);
    ids->count = 0;
}

void ids_calculate_corner_distance(IDs *ids, ID *corner, size_t corner_id) {
    // Set everything to max except the corner
    for (size_t i = 0; i < ids->count; i++) {
        ids->items[i].closest_corner_distance[corner_id] = UINT64_MAX;
    }
    corner->closest_corner_distance[corner_id] = 0;
    ID *queue[DATA_SIZE];

    size_t head = 0;
    size_t tail = 0;
    queue[tail++] = corner;

    while (head < tail) {
        //printf("head, tail = (%zu, %zu)\n", head, tail);
        ID *curr_id = queue[head++];
        for (size_t i = 0; i < curr_id->connections_count; i++) {
            // printf("  added "SV_Fmt"\n", SV_Arg(curr_id->connections[i]->name));

            uint64_t curr_dist = curr_id->closest_corner_distance[corner_id];
            uint64_t next_dist = curr_id->connections[i]->closest_corner_distance[corner_id];
            if (curr_dist != UINT64_MAX && next_dist > curr_dist + 1) {
                curr_id->connections[i]->closest_corner_distance[corner_id] = curr_dist + 1;
                queue[tail++] = curr_id->connections[i];
            }
        }
    }
}


uint64_t ids_calculate_distance_by_name(IDs *ids, ID *start_id, String_View name) {

    for (size_t i = 0; i < ids->count; i++) {
        ids->items[i].distance = UINT64_MAX;
    }
    start_id->distance = 0;

    ID *queue[DATA_SIZE];
    size_t head = 0;
    size_t tail = 0;

    queue[tail++] = start_id;
    while (head < tail) {
        ID *curr_id = queue[head++];
        if (sv_eq(curr_id->name, name)) {
            return curr_id->distance;
        }
        for (size_t i = 0; i < curr_id->connections_count; i++) {

            uint64_t curr_dist = curr_id->distance;
            uint64_t next_dist = curr_id->connections[i]->distance;
            if (curr_dist != UINT64_MAX && next_dist > curr_dist + 1) {
                curr_id->connections[i]->distance = curr_dist + 1;
                queue[tail++] = curr_id->connections[i];
            }
        }
    }
    UNREACHABLE("ids_calculate_distance_by_name");
}

uint64_t abs_sub(uint64_t num1, uint64_t num2) {
    return num1 < num2 ? num2 - num1 : num1 - num2;
}

uint64_t taxi_cab(V2 v1, V2 v2) {
    return abs_sub(v1.x, v2.x) + abs_sub(v1.y, v2.y);
}

V2 ids_find_coordenates_from_distances(IDs *ids, V2 coords[3], String_View target) {
    ID *one_id   = find_id_by_name(ids, SVLIT("1"));
    ID *two_id   = find_id_by_name(ids, SVLIT("2"));
    ID *three_id = find_id_by_name(ids, SVLIT("3"));
    uint64_t dists[3];

    dists[0] = ids_calculate_distance_by_name(ids, one_id, target);
    dists[1] = ids_calculate_distance_by_name(ids, two_id, target);
    dists[2] = ids_calculate_distance_by_name(ids, three_id, target);
    // printf("dists = %lu, %lu, %lu\n", dists[0], dists[1], dists[2]);

    size_t max = 10000;
    for (size_t i = 0; i < max; i++) {
        for (size_t j = 0; j < max; j++) {
            bool found = true;
            for (size_t k = 0; k < 3; k++) {
                if (taxi_cab(coords[k], (V2){i, j}) != dists[k]) {
                    found = false;
                }
            }
            if (found) printf("%zu, %zu\n", i, j);
            //if (found) return (V2){i, j};
        }
    }
    return (V2){};
    UNREACHABLE("ids_find_coordenates_from_distances");
}

ID ids_find_center(IDs *ids) {
    ID *corners[4];
    uint8_t found = 0;
    size_t i = 0;
    while (found < 4) {
        if (ids->items[i].connections_count == 2) {
            corners[found++] = &ids->items[i];
        }
        i++;
    }
    // printf("(" SV_Fmt ", " SV_Fmt ", " SV_Fmt ", " SV_Fmt ")\n",
    //     SV_Arg(corners[0]->name), SV_Arg(corners[1]->name),
    //     SV_Arg(corners[2]->name), SV_Arg(corners[3]->name));

    for (size_t i = 0; i < 4; i++) {
        ids_calculate_corner_distance(ids, corners[i], i);
    }

    for (size_t i = 0; i < ids->count; i++) {
        bool all_equal = true;
        uint64_t first = ids->items[i].closest_corner_distance[0];
        for (size_t j = 1; j < 4; j++) {
            if (ids->items[i].closest_corner_distance[j] != first) {
                all_equal = false;
            }
        }
        if (all_equal) return ids->items[i];
    }
    UNREACHABLE("ids_find_center");
}

void ids_print(const IDs *ids) {
    for (size_t i = 0; i < ids->count; i++) {
        printf("CD:");
        for (size_t j = 0; j < 4; j++) {
            printf(" %lu, ", ids->items[i].closest_corner_distance[j]);
        }
        printf("  ");
        printf(SV_Fmt"->", SV_Arg(ids->items[i].name));
        for (size_t j = 0; j < ids->items[i].connections_count; j++) {
            printf(SV_Fmt", ", SV_Arg(ids->items[i].connections[j]->name));
        }
        printf("\n");
    }
    printf("Total = %zu\n", ids->count);
}


int main(void) {
    String_Builder sb = {0};
    read_entire_file(INPUT_FILE, &sb);
    String_View content = sb_to_sv(sb);

    IDs ids = ids_build(&content, DATA_SIZE);
    ID center = ids_find_center(&ids);

    printf("Center = "SV_Fmt"\n", SV_Arg(center.name));

    //V2 test_coords[3] = {{11, 20}, {10, 22}, {12, 20}};
    V2 coords[3] = {{47, 30}, {29, 59}, {56, 35}};
    V2 found_coords = ids_find_coordenates_from_distances(&ids, coords, SVLIT("2026"));
    //printf("(%lu, %lu)\n", found_coords.x, found_coords.y);

    ids_free(&ids);
}
