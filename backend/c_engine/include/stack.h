#ifndef STACK_H
#define STACK_H

#include "dsa_types.h"

typedef struct StackNode {
    StackOperationItem item;
    struct StackNode *next;
} StackNode;

typedef struct {
    char message[DSA_MAX_TRACE];
} StackTraceStep;

typedef struct {
    StackNode *top;
    int size;
    StackTraceStep *trace;
    int trace_count;
    int trace_capacity;
} OperationStack;

/* Initialize empty LIFO Stack */
DsaStatus stack_init(OperationStack *st);

/* Free all nodes and trace memory */
void stack_free(OperationStack *st);

/* Push operation onto top of stack (O(1)) */
DsaStatus stack_push(OperationStack *st, const StackOperationItem *item);

/* Pop top operation from stack (O(1)) */
DsaStatus stack_pop(OperationStack *st, StackOperationItem *out_item);

/* Peek top operation without removing (O(1)) */
DsaStatus stack_peek(const OperationStack *st, StackOperationItem *out_item);

#endif /* STACK_H */
