#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include <stdlib.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"


#define MAX(a, b) (a) < (b) ? (b) : (a)
#define MIN(a, b) (a) < (b) ? (a) : (b)
#define MAX3(a, b, c) MAX(MAX((a), (b)), (c))

#define ENTRYMAX(a, b) (a).value < (b).value ? (b) : (a)
#define ENTRYMIN(a, b) (a).value < (b).value ? (a) : (b)


typedef struct {
    String_View key;
    uint64_t value;
} MapEntry;

typedef struct {
    MapEntry *items;
    size_t count;
    size_t capacity;
} Map;

Map map_init(size_t capacity) {
    Map m = {
        .items = malloc(capacity * sizeof(MapEntry)),
        .count = 0,
        .capacity = capacity,
    };
    assert(m.items != NULL);
    return m;
}

void map_free(Map *m) {
    free(m->items);
    m->count = 0;
}

bool map_exists_key(const Map *m, String_View key) {
    for (size_t i = 0; i < m->count; i++) {
        if (sv_eq(m->items[i].key, key)) return true;
    }
    return false;
}

MapEntry *map_get_entry(Map *m, String_View key) {
    if (!map_exists_key(m, key)) {
        fprintf(stderr, "ERROR: key `"SV_Fmt"` doesnt exist", SV_Arg(key));
        return NULL;
    }
    for (size_t i = 0; i < m->count; i++) {
        if (sv_eq(m->items[i].key, key)) {
            return &m->items[i];
        }
    }

    return NULL; // Unreachable

}

bool map_set(Map *m, String_View key, uint64_t value) {
    if (map_exists_key(m, key)) {
        if (m->count == m->capacity) {
            fprintf(stderr, "ERROR: Could not add key `"SV_Fmt"`: No more memory\n", SV_Arg(key));
            return false;
        }
        MapEntry *entry = map_get_entry(m, key);
        entry->value = value;
        return true;
    }

    MapEntry h = {
        .key = key,
        .value = value,
    };
    m->items[m->count++] = h;
    return true;
}

uint64_t map_get(Map *m, String_View key) {
    return map_get_entry(m, key)->value;
}

void map_print(const Map *m) {
    for (size_t i = 0; i < m->count; i++) {
        MapEntry h = m->items[i];
        printf(SV_Fmt": %ld\n", SV_Arg(h.key), h.value);
    }
}


size_t count_lines(const String_View *sv) {
    size_t lines_count = 0;
    for (size_t i = 0; i < sv->count; i++) {
        if (sv->items[i] == '\n') lines_count++;
    }
    return lines_count;
}

Map build_map(char *file_name) {
    String_Builder sb = {0};
    read_entire_file(file_name, &sb);
    String_View content = sb_to_sv(sb);
    size_t lines_count = count_lines(&content);

    Map m = map_init(lines_count);
    while (content.count > 0) {
        String_View line = sv_chop_by_delim(&content, '\n');
        if (line.count == 0) continue;
        // printf(SV_Fmt"\n", SV_Arg(line));
        if (map_exists_key(&m, line)) {
            map_set(&m, line, map_get(&m, line) + 1);
        } else {
            map_set(&m, line, 1);
        }
    }

    return m;
}


int compare_map_vals(const void* pentry1, const void* pentry2) {
    MapEntry *entry1 = (MapEntry*) pentry1;
    MapEntry *entry2 = (MapEntry*) pentry2;
    if (entry1->value < entry2->value) return -1;
    else if (entry1->value > entry2->value) return 1;
    return 0;

}

void map_sort(Map *m) {
    assert(m->count > 0);
    qsort(m->items, m->count, sizeof(m->items[0]), compare_map_vals);
}

uint64_t sv_to_uint64(String_View sv) {
    uint64_t result = 0;
    while (sv.count > 0) {
        char curr = *sv.data;
        if (isdigit(curr)) {
            uint8_t digit = (uint8_t)(curr - '0');
            result = result * 10 + digit;
            sv_chop_left(&sv, 1);
        } else {
            assert(false && "sv_to_uint64: Not a number");
        }
    }
    return result;
}

uint64_t get_sorted_three_most_common(const Map *m) {
    assert(m->count > 3);
    size_t last = m->count - 1;
    uint64_t nl1 = sv_to_uint64(m->items[last--].key);
    uint64_t nl2 = sv_to_uint64(m->items[last--].key);
    uint64_t nl3 = sv_to_uint64(m->items[last--].key);
    return nl1 * nl2 * nl3;
}

uint64_t get_sorted_three_least_common(const Map *m) {
    assert(m->count > 3);
    uint64_t nl1 = sv_to_uint64(m->items[0].key);
    uint64_t nl2 = sv_to_uint64(m->items[1].key);
    uint64_t nl3 = sv_to_uint64(m->items[2].key);
    return nl1 * nl2 * nl3;
}

uint64_t get_three_most_common(const Map *m) {
    assert(m->count > 3);
    MapEntry l1 = m->items[0];
    MapEntry l2 = m->items[1];
    MapEntry l3 = m->items[2];
    MapEntry temp = {0};
    if (MAX3(l1.value, l2.value, l3.value) == l1.value) {
        l1.value = l1.value;
        temp = ENTRYMAX(l2, l3);
        l3 = ENTRYMIN(l2, l3);
        l2 = temp;
    } else if (MAX3(l1.value, l2.value, l3.value) == l2.value) {
        temp = l2;
        l2 = ENTRYMAX(l1, l3);
        l3 = ENTRYMIN(l1, l3);
        l1 = temp;
    } else {
        temp = l3;
        l2= ENTRYMAX(l1, l2);
        l3= ENTRYMIN(l1, l2);
        l1= temp;
    }

    for (size_t i = 3; i < m->count; i++) {
        if (m->items[i].value > l1.value) {
            l3 = l2;
            l2 = l1;
            l1 = m->items[i];
        } else if (m->items[i].value > l2.value) {
            l3 = l2;
            l2 = m->items[i];
        } else if (m->items[i].value > l3.value) {
            l3 = m->items[i];
        }
    }
    uint64_t nl1 = sv_to_uint64(l1.key);
    uint64_t nl2 = sv_to_uint64(l2.key);
    uint64_t nl3 = sv_to_uint64(l3.key);
    return nl1 * nl2 * nl3;
}

uint64_t get_three_least_common(const Map *m) {
    assert(m->count > 3);
    MapEntry l1 = m->items[0];
    MapEntry l2 = m->items[1];
    MapEntry l3 = m->items[2];
    MapEntry temp = {0};
    if (MAX3(l1.value, l2.value, l3.value) == l1.value) {
        l1.value = l1.value;
        temp = ENTRYMAX(l2, l3);
        l3 = ENTRYMIN(l2, l3);
        l2 = temp;
    } else if (MAX3(l1.value, l2.value, l3.value) == l2.value) {
        temp = l2;
        l2 = ENTRYMAX(l1, l3);
        l3 = ENTRYMIN(l1, l3);
        l1 = temp;
    } else {
        temp = l3;
        l2= ENTRYMAX(l1, l2);
        l3= ENTRYMIN(l1, l2);
        l1= temp;
    }

    for (size_t i = 3; i < m->count; i++) {
        if (m->items[i].value < l3.value) {
            l1 = l2;
            l2 = l3;
            l3 = m->items[i];
        } else if (m->items[i].value < l2.value) {
            l1 = l2;
            l2 = m->items[i];
        } else if (m->items[i].value < l1.value) {
            l1 = m->items[i];
        }
    }
    uint64_t nl1 = sv_to_uint64(l1.key);
    uint64_t nl2 = sv_to_uint64(l2.key);
    uint64_t nl3 = sv_to_uint64(l3.key);
    return nl1 * nl2 * nl3;
}

int main() {
    Map m = build_map("input.txt");
    uint64_t most_common_total = get_three_most_common(&m);
    printf("Most common multiplied = %ld\n", most_common_total);
    uint64_t least_common_total = get_three_least_common(&m);
    printf("Least common multiplied = %ld\n", least_common_total);

    // After doing the python version I realized I could just
    // sort them for an easier implementation
    map_sort(&m);
    uint64_t sorted_most_common_total = get_sorted_three_most_common(&m);
    printf("Sorted most common multiplied = %ld\n", sorted_most_common_total);
    uint64_t sorted_least_common_total = get_sorted_three_least_common(&m);
    printf("Sorted least common multiplied = %ld\n", sorted_least_common_total);
    return 0;
}
