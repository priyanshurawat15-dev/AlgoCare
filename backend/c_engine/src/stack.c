#include "stack.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

static void stack_add_trace(OperationStack *st, const char *fmt, ...) {
    if (!st) return;
    if (st->trace_count >= st->trace_capacity) {
        int new_cap = st->trace_capacity == 0 ? 32 : st->trace_capacity * 2;
        StackTraceStep *next = (StackTraceStep *)realloc(st->trace, (size_t)new_cap * sizeof(StackTraceStep));
        if (!next) return;
        st->trace = next;
        st->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(st->trace[st->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    st->trace_count++;
}

DsaStatus stack_init(OperationStack *st) {
    if (!st) return DSA_ERR_INVALID_INPUT;
    st->trace = (StackTraceStep *)malloc(32 * sizeof(StackTraceStep));
    if (!st->trace) return DSA_ERR_ALLOC;
    st->top = NULL;
    st->size = 0;
    st->trace_count = 0;
    st->trace_capacity = 32;
    return DSA_OK;
}

void stack_free(OperationStack *st) {
    if (!st) return;
    StackNode *curr = st->top;
    while (curr != NULL) {
        StackNode *next = curr->next;
        free(curr);
        curr = next;
    }
    free(st->trace);
    st->top = NULL;
    st->size = 0;
    st->trace = NULL;
    st->trace_count = 0;
    st->trace_capacity = 0;
}

DsaStatus stack_push(OperationStack *st, const StackOperationItem *item) {
    if (!st || !item) return DSA_ERR_INVALID_INPUT;
    StackNode *node = (StackNode *)malloc(sizeof(StackNode));
    if (!node) return DSA_ERR_ALLOC;

    node->item = *item;
    node->next = st->top;
    st->top = node;
    st->size++;

    stack_add_trace(st, "PUSH #%d [%s] by %s -> top=%s (size=%d)",
                    item->id, item->action_type, item->actor_name, item->action_type, st->size);
    return DSA_OK;
}

DsaStatus stack_pop(OperationStack *st, StackOperationItem *out_item) {
    if (!st || !out_item) return DSA_ERR_INVALID_INPUT;
    if (st->top == NULL) return DSA_ERR_EMPTY;

    StackNode *victim = st->top;
    *out_item = victim->item;
    st->top = victim->next;
    free(victim);
    st->size--;

    stack_add_trace(st, "POP #%d [%s] -> size=%d",
                    out_item->id, out_item->action_type, st->size);
    return DSA_OK;
}

DsaStatus stack_peek(const OperationStack *st, StackOperationItem *out_item) {
    if (!st || !out_item) return DSA_ERR_INVALID_INPUT;
    if (st->top == NULL) return DSA_ERR_EMPTY;
    *out_item = st->top->item;
    return DSA_OK;
}
