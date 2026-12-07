#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"


#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"


typedef enum {
    LOC_INVALID = 0,
    LOC_ABS,
    LOC_REL,
    LOC_MID,
} Loc_Type;

typedef struct Loc Loc;


struct Loc {
    Loc_Type type;
    String_View name;

    union {
    struct {
        int64_t x;
        int64_t y;
    } abs;
    struct {
        int64_t dx;
        int64_t dy;
        Loc *anchor;
    } rel;
    struct {
        Loc *anchor1;
        Loc *anchor2;
    } mid;
    } as;
};

typedef struct {
    Loc *items;
    size_t count;
} Loc_Array;

typedef struct {
    int64_t x;
    int64_t y;
} V2;

uint64_t count_nl(const String_View *sv) {
    uint64_t nls = 0;
    for (size_t i = 0; i < sv->count; i++) {
        if (sv->items[i] == '\n') nls++;
    }
    return nls;
}

Loc *loc_find_by_name(const Loc_Array *locs, const String_View *name) {
    for (size_t i = 0; i < locs->count; i++) {
        if (sv_eq(locs->items[i].name, *name)) {
            return &locs->items[i];
        } else {
        }
    }
    return NULL;
}

int64_t sv_to_int64_t(String_View *sv_num, char polarity) {
    int64_t pol = 1;
    if (polarity == '+') pol = 1;
    else if (polarity == '-') pol = -1;
    else UNREACHABLEF("sv_to_int64_t: expected polarity (+ or -) and got %c", polarity);

    int64_t result = 0;
    for (size_t i = 0; i < sv_num->count; i++) {
        int8_t digit = (int8_t)(sv_num->data[i] - '0');
        result = result * 10 + digit;
    }
    return result * pol;
}

Loc_Array lex_content(String_View *content) {
    uint64_t size = count_nl(content);
    Loc_Array locs = {
        .items = (Loc *)malloc(size * sizeof(Loc)),
        .count = 0,
    };

    // Name lexing
    for (size_t i = 0; i < content->count;) {
        size_t start = i;
        while (content->items[i] != ' ') i++;
        String_View name = {
            .data = content->data + start,
            .count = i - start,
        };
        locs.items[locs.count++].name = name;

        while (content->items[i] != '\n') i++;
        i++;
    }

    // Value lexing
    while (content->count > 0) {
        String_View name = sv_chop_by_delim(content, ' ');
        Loc *loc = loc_find_by_name(&locs, &name);
        sv_chop_by_delim(content, ' '); // chop out the "is"
        char top = content->items[0];
        if (top == 'a') { // absolute
            sv_chop_by_delim(content, ' '); // chop out the "at"
            String_View sv_num1 = sv_chop_by_delim(content, ',');
            String_View sv_num2 = sv_chop_by_delim(content, '\n');
            int64_t num1 = sv_to_int64_t(&sv_num1, '+');
            int64_t num2 = sv_to_int64_t(&sv_num2, '+');
            loc->type = LOC_ABS;
            loc->as.abs.x = num1;
            loc->as.abs.y = num2;
        } else if (top == '+' || top == '-') { // relative
            char polarity1 = sv_chop_left(content, 1).data[0];
            String_View sv_num1 = sv_chop_by_delim(content, ',');
            char polarity2 = sv_chop_left(content, 1).data[0];
            String_View sv_num2 = sv_chop_by_delim(content, ' ');
            sv_chop_by_delim(content, ' '); // chop out "from"
            String_View anchor_name = sv_chop_by_delim(content, '\n');

            int64_t num1 = sv_to_int64_t(&sv_num1, polarity1);
            int64_t num2 = sv_to_int64_t(&sv_num2, polarity2);
            Loc *anchor = loc_find_by_name(&locs, &anchor_name);
            if (anchor == NULL) {
                loc->type = LOC_INVALID;
            } else {
                loc->type = LOC_REL;
                loc->as.rel.dx = num1;
                loc->as.rel.dy = num2;
                loc->as.rel.anchor = anchor;
            }

        } else if (top == 'b') { // between
            sv_chop_by_delim(content, ' '); // chop out the "between"
            String_View anchor1_name = sv_chop_by_delim(content, ' ');
            sv_chop_by_delim(content, ' '); // chop out the "and"
            String_View anchor2_name = sv_chop_by_delim(content, '\n');
            Loc *anchor1 = loc_find_by_name(&locs, &anchor1_name);
            Loc *anchor2 = loc_find_by_name(&locs, &anchor2_name);
            if (anchor1 == NULL || anchor2 == NULL) {
                loc->type = LOC_INVALID;
            } else {
                loc->type = LOC_MID;
                loc->as.mid.anchor1 = anchor1;
                loc->as.mid.anchor2 = anchor2;
            }
        } else {
            UNREACHABLEF("parse_content: "SV_Fmt, loc->name);
        }
    }
    return locs;
}

void locs_print(Loc_Array *locs) {
    for (size_t i = 0; i < locs->count; i++) {
        Loc loc = locs->items[i];
        switch (loc.type) {
        case LOC_ABS: {
            printf(SV_Fmt" ABS %ld, %ld\n", SV_Arg(loc.name), loc.as.abs.x, loc.as.abs.y);
        } break;
        case LOC_REL: {
            printf(SV_Fmt " REL %ld, %ld from " SV_Fmt "\n", SV_Arg(loc.name),
                   loc.as.rel.dx, loc.as.rel.dy,
                   SV_Arg(loc.as.rel.anchor->name));
        } break;
        case LOC_MID: {
            printf(SV_Fmt " MID BETWEEN " SV_Fmt " and " SV_Fmt "\n",
                   SV_Arg(loc.name), SV_Arg(loc.as.mid.anchor1->name),
                   SV_Arg(loc.as.mid.anchor2->name));
        } break;
        case LOC_INVALID: {
            printf(SV_Fmt " INVALID\n", SV_Arg(loc.name));
        } break;
        }
    }
}

V2 parse_value(Loc *loc) {
    V2 result = {0};
    switch (loc->type) {
    case LOC_ABS: {
        result.x = loc->as.abs.x;
        result.y = loc->as.abs.y;
    } break;
    case LOC_REL: {
        V2 origin = parse_value(loc->as.rel.anchor);
        result.x = origin.x + loc->as.rel.dx;
        result.y = origin.y + loc->as.rel.dy;
loc->as.rel.dy, result.x, result.y);
    } break;
    case LOC_MID: {
        V2 anchor1 = parse_value(loc->as.mid.anchor1);
        V2 anchor2 = parse_value(loc->as.mid.anchor2);
        result.x = (anchor1.x + anchor2.x)/2;
        result.y = (anchor1.y + anchor2.y)/2;
anchor1.y, anchor2.x, anchor2.y, result.x, result.y);
    } break;
    case LOC_INVALID: {
        result.x = INT64_MAX;
        result.y = INT64_MAX; // SENTINEL VALUES
    } break;
    }
    return result;
}

V2 loc_find_coords_by_name(Loc_Array *locs, String_View *name) {
    return parse_value(loc_find_by_name(locs, name));
}

void loc_free(Loc_Array *locs) {
    free(locs->items);
    locs->count = 0;
}

int main(void) {
    String_Builder sb = {0};
    read_entire_file(INPUT_FILE, &sb);
    String_View content = sb_to_sv(sb);
    Loc_Array locs = lex_content(&content);
    V2 shovel = loc_find_coords_by_name(&locs, &SVLIT("SHOVEL"));
    printf("SHOVEL = %ld,%ld\n", shovel.x, shovel.y);
    loc_free(&locs);
}
