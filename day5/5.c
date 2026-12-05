#include <stdint.h>
#include <stdio.h>

#define NOB_IMPLEMENTATION
#include "../nob.h"

#define INPUT_FILE "input.txt"
#define TEST_INPUT_FILE "test_input.txt"

#define INT_ARRAY_SIZE 2048


typedef enum {
    OP_INVALID = 0,
    OP_APPEND,
    OP_MULT,
    OP_DIV,
    OP_REPL,
    OP_OCT,
    OP_BKSP,
} Op_Type;

typedef struct {
    Op_Type type;
    union {
        uint64_t value;
        struct {
            uint64_t first;
            uint64_t secnd;
        } repl;
    } as;
} Op;

typedef struct {
    Op *data;
    size_t count;
} Ops;

Op get_operation(String_View *sv) {
    char osquare = sv->data[0];
    Op op = {0};

    if (osquare != '[') {
        nob_log(NOB_ERROR, "Invalid operator, expected `[`, got `%c`", osquare);
        return op;
    }
    switch (sv->count) {
    case 3: { // [A]
        op.type = OP_APPEND;
        uint64_t num = (uint64_t)(sv->data[1] - '0');
        op.as.value = num;
    } break;
    case 4: { // [*A], [/A]
        op.type = sv->data[1] == '*' ? OP_MULT : OP_DIV;
        uint64_t num = (uint64_t)(sv->data[2] - '0');
        op.as.value = num;
    } break;
    case 5: { // [oct]
        op.type = OP_OCT;
        // No value needed here
    } break;
    case 6: { // [A->B], [bksp]
        if (sv->data[1] == 'b') {
            op.type = OP_BKSP;
        } else {
            op.type = OP_REPL;
            op.as.repl.first = (uint64_t)(sv->data[1] - '0');
            op.as.repl.secnd = (uint64_t)(sv->data[4] - '0');
        }
    } break;
    default: {
        UNREACHABLEF("get_operation case statement =>|"SV_Fmt"| of size %zu", SV_Arg(*sv), sv->count);
    } break;
    }
    return op;
}

uint64_t op_apply(const Op *op, uint64_t input) {
    uint64_t result = 0;
    switch (op->type) {
    case OP_INVALID: {
        UNREACHABLE("Invalid operation");
    } break;
    case OP_APPEND: {
        result = (input * 10) + op->as.value;
    } break;
    case OP_MULT: {
        result = input * op->as.value;
    } break;
    case OP_DIV: {
        assert(op->as.value != 0);
        result = input / op->as.value;
    } break;
    case OP_REPL: {
        uint64_t place = 1;
        do {
            uint64_t digit = input % 10;
            if (digit == op->as.repl.first) digit = op->as.repl.secnd;
            result += digit * place;
            input /= 10;
            place *= 10;
        } while (input != 0);
    } break;
    case OP_OCT: {
        uint64_t place = 1;
        do {
            result += (input % 8) * place;
            input /= 8;
            place *= 10;
        } while (input != 0);
    } break;
    case OP_BKSP: {
        result = input / 10;
    } break;
    default: {
        UNREACHABLE("op_apply");
    }
    }
    return result;
}

void op_print(const Op *op) {
    switch (op->type) {
    case OP_INVALID: {
        printf("Invalid");
    } break;
    case OP_APPEND: {
        printf("Append %lu", op->as.value);
    } break;
    case OP_MULT: {
        printf("Mult %lu", op->as.value);
    } break;
    case OP_DIV: {
        printf("Div %lu", op->as.value);
    } break;
    case OP_REPL: {
        printf("Repl %lu->%lu", op->as.repl.first, op->as.repl.secnd);
    } break;
    case OP_OCT: {
        printf("As oct");
    } break;
    case OP_BKSP: {
        printf("Backspace");
    } break;
    }
    printf("\n");
}

size_t count_spaces(String_View *sv) {
    size_t spaces = 0;
    for (size_t i = 0; i < sv->count; i++) {
        if (sv->data[i] == ' ') spaces++;
    }
    return spaces;
}


Ops ops_from_sv(String_View *content) {
    Ops ops = {0};
    ops.count = count_spaces(content) + 1;
    ops.data = (Op*)malloc(ops.count * sizeof(Op));
    for (size_t i = 0; i < ops.count; i++) {
        String_View next = sv_chop_by_delim(content, ' ');
        Op op = get_operation(&next);
        ops.data[i] = op;
    }
    return ops;
}

void ops_free(Ops *ops) {
    free(ops->data);
}

uint64_t get_sum_of_reachable_nums_with_three_presses(Ops *ops) {
    uint64_t *nums_array = (uint64_t*)malloc(INT_ARRAY_SIZE * sizeof(uint64_t));
    size_t nums_array_idx = 0;

    for (size_t i = 0; i < ops->count; i++) {
        for (size_t j = 0; j < ops->count; j++) {
            for (size_t k = 0; k < ops->count; k++) {
                Op op1 = ops->data[i];
                Op op2 = ops->data[j];
                Op op3 = ops->data[k];
                uint64_t num = 0;
                num = op_apply(&op1, num);
                num = op_apply(&op2, num);
                num = op_apply(&op3, num);
                bool found = false;
                for (size_t l = 0; l < nums_array_idx; l++) {
                    if (num == nums_array[l]) found = true;
                }
                if (!found) nums_array[nums_array_idx++] = num;
            }
        }
    }
    uint64_t sum = 0;
    for (size_t i = 0; i < nums_array_idx; i++) {
        sum += nums_array[i];
    }
    free(nums_array);

    return sum;
}

uint64_t get_sum_of_reachable_nums_bounded(Ops *ops, uint8_t max_digits) {
    uint64_t bound = 1;
    for (size_t i = 0; i < max_digits; i++) {
        bound *= 10;
    }

    // This algorithm starts from 0 and BFS while putting each number in
    // the queue. It keeps iterating on the head, and marks each visited
    // number as an index to nums_visited. Then, at the end we simply
    // read which indexes are true on nums_visited and sum the result

    uint64_t *nums_queue = (uint64_t*)malloc(bound * sizeof(uint64_t));
    size_t head = 0;
    size_t tail = 0;
    bool *nums_visited   = (bool*)malloc(bound * sizeof(bool));
    nums_visited[0] = true;
    nums_queue[tail++] = 0; // [(head)->0, tail->??, ...]
    while (head < tail) { // When head > tail we processed all numbers
        uint64_t value = nums_queue[head++];
        for (size_t i = 0; i < ops->count; i++) {
            uint64_t next_val = op_apply(&ops->data[i], value);
            if (next_val >= bound) {
                continue; // exceeded max
            }
            if (!nums_visited[next_val]) {
                nums_visited[next_val] = true;
                nums_queue[tail++] = next_val;
            }
        }
    }
    uint64_t sum = 0;
    for (size_t i = 0; i < bound; i++) {
        if (nums_visited[i]) sum += i;
    }


    free(nums_visited);
    free(nums_queue);
    return sum;
}

int main(void) {
    String_Builder sb = {0};
    read_entire_file(INPUT_FILE, &sb);
    String_View content = sb_to_sv(sb);
    sv_chop_suffix(&content, SVLIT("\n"));

    Ops ops = ops_from_sv(&content);
    uint64_t three_sum = get_sum_of_reachable_nums_with_three_presses(&ops);
    printf("Three sum = %lu\n", three_sum);

    uint64_t total_sum = get_sum_of_reachable_nums_bounded(&ops, 4);
    printf("Total sum = %lu\n", total_sum);

    ops_free(&ops);
    sb_free(sb);
    return 0;
}
