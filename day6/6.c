#include <stdbool.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"

#define TEST_DATA_SIZE 9
#define DATA_SIZE 1681




typedef struct ID ID;
struct ID {
    String_View name;
    uint64_t closest_corner_distance[4];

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
    ids_free(&ids);
}
