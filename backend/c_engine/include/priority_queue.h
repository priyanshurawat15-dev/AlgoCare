#ifndef PRIORITY_QUEUE_H
#define PRIORITY_QUEUE_H

#include "dsa_types.h"

typedef struct {
    char message[DSA_MAX_TRACE];
} PqTraceStep;

typedef struct {
    EmergencyHeapItem *data;
    int size;
    int capacity;
    int comparisons;
    int swaps;
    PqTraceStep *trace;
    int trace_count;
    int trace_capacity;
} MinHeapPQ;

/* Initialize Min-Heap with given initial capacity */
DsaStatus pq_init(MinHeapPQ *pq, int initial_capacity);

/* Free all dynamically allocated memory owned by the heap */
void pq_free(MinHeapPQ *pq);

/* Compare two emergency items: returns <0 if a has higher urgency than b */
int pq_compare(const EmergencyHeapItem *a, const EmergencyHeapItem *b);

/* Insert an emergency case and sift-up to maintain min-heap property */
DsaStatus pq_insert(MinHeapPQ *pq, const EmergencyHeapItem *item);

/* Extract the highest-urgency case (root) and sift-down */
DsaStatus pq_extract_min(MinHeapPQ *pq, EmergencyHeapItem *out_item);

/* Peek at the root item without removing it */
DsaStatus pq_peek(const MinHeapPQ *pq, EmergencyHeapItem *out_item);

#endif /* PRIORITY_QUEUE_H */
