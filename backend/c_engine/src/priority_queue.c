#include "priority_queue.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

static void pq_add_trace(MinHeapPQ *pq, const char *fmt, ...) {
    if (!pq) return;
    if (pq->trace_count >= pq->trace_capacity) {
        int new_cap = pq->trace_capacity == 0 ? 32 : pq->trace_capacity * 2;
        PqTraceStep *next = (PqTraceStep *)realloc(pq->trace, (size_t)new_cap * sizeof(PqTraceStep));
        if (!next) return; /* Trace is non-fatal if OOM */
        pq->trace = next;
        pq->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(pq->trace[pq->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    pq->trace_count++;
}

DsaStatus pq_init(MinHeapPQ *pq, int initial_capacity) {
    if (!pq) return DSA_ERR_INVALID_INPUT;
    int cap = initial_capacity > 0 ? initial_capacity : 16;
    pq->data = (EmergencyHeapItem *)malloc((size_t)cap * sizeof(EmergencyHeapItem));
    if (!pq->data) return DSA_ERR_ALLOC;

    pq->trace = (PqTraceStep *)malloc(32 * sizeof(PqTraceStep));
    if (!pq->trace) {
        free(pq->data);
        pq->data = NULL;
        return DSA_ERR_ALLOC;
    }

    pq->size = 0;
    pq->capacity = cap;
    pq->comparisons = 0;
    pq->swaps = 0;
    pq->trace_count = 0;
    pq->trace_capacity = 32;
    return DSA_OK;
}

void pq_free(MinHeapPQ *pq) {
    if (!pq) return;
    free(pq->data);
    free(pq->trace);
    pq->data = NULL;
    pq->trace = NULL;
    pq->size = 0;
    pq->capacity = 0;
    pq->trace_count = 0;
    pq->trace_capacity = 0;
}

int pq_compare(const EmergencyHeapItem *a, const EmergencyHeapItem *b) {
    if (a->status_rank != b->status_rank) {
        return (a->status_rank < b->status_rank) ? -1 : 1;
    }
    if (a->priority_weight != b->priority_weight) {
        return (a->priority_weight < b->priority_weight) ? -1 : 1;
    }
    if (a->arrived_epoch != b->arrived_epoch) {
        return (a->arrived_epoch < b->arrived_epoch) ? -1 : 1;
    }
    if (a->id != b->id) {
        return (a->id < b->id) ? -1 : 1;
    }
    return 0;
}

static void pq_swap(EmergencyHeapItem *a, EmergencyHeapItem *b) {
    EmergencyHeapItem tmp = *a;
    *a = *b;
    *b = tmp;
}

DsaStatus pq_insert(MinHeapPQ *pq, const EmergencyHeapItem *item) {
    if (!pq || !item) return DSA_ERR_INVALID_INPUT;

    if (pq->size >= pq->capacity) {
        int new_cap = pq->capacity * 2;
        EmergencyHeapItem *next = (EmergencyHeapItem *)realloc(
            pq->data, (size_t)new_cap * sizeof(EmergencyHeapItem)
        );
        if (!next) return DSA_ERR_ALLOC;
        pq->data = next;
        pq->capacity = new_cap;
    }

    int idx = pq->size;
    pq->data[idx] = *item;
    pq->size++;

    pq_add_trace(pq, "INSERT %s (%s, weight=%d, status_rank=%d) at heap[%d]",
                 item->case_code, item->triage_priority, item->priority_weight,
                 item->status_rank, idx);

    /* Sift-up to restore min-heap property */
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        pq->comparisons++;
        if (pq_compare(&pq->data[idx], &pq->data[parent]) < 0) {
            pq_add_trace(pq, "SIFT-UP swap heap[%d] (%s) <-> parent heap[%d] (%s)",
                         idx, pq->data[idx].case_code, parent, pq->data[parent].case_code);
            pq_swap(&pq->data[idx], &pq->data[parent]);
            pq->swaps++;
            idx = parent;
        } else {
            break;
        }
    }

    return DSA_OK;
}

DsaStatus pq_extract_min(MinHeapPQ *pq, EmergencyHeapItem *out_item) {
    if (!pq || !out_item) return DSA_ERR_INVALID_INPUT;
    if (pq->size == 0) return DSA_ERR_EMPTY;

    *out_item = pq->data[0];
    pq->size--;

    pq_add_trace(pq, "EXTRACT-MIN root heap[0]: %s (%s, weight=%d)",
                 out_item->case_code, out_item->triage_priority, out_item->priority_weight);

    if (pq->size > 0) {
        pq->data[0] = pq->data[pq->size];
        int idx = 0;

        /* Sift-down to restore min-heap property */
        while (1) {
            int left = 2 * idx + 1;
            int right = 2 * idx + 2;
            int smallest = idx;

            if (left < pq->size) {
                pq->comparisons++;
                if (pq_compare(&pq->data[left], &pq->data[smallest]) < 0) {
                    smallest = left;
                }
            }
            if (right < pq->size) {
                pq->comparisons++;
                if (pq_compare(&pq->data[right], &pq->data[smallest]) < 0) {
                    smallest = right;
                }
            }

            if (smallest != idx) {
                pq_add_trace(pq, "SIFT-DOWN swap heap[%d] (%s) <-> child heap[%d] (%s)",
                             idx, pq->data[idx].case_code, smallest, pq->data[smallest].case_code);
                pq_swap(&pq->data[idx], &pq->data[smallest]);
                pq->swaps++;
                idx = smallest;
            } else {
                break;
            }
        }
    }

    return DSA_OK;
}

DsaStatus pq_peek(const MinHeapPQ *pq, EmergencyHeapItem *out_item) {
    if (!pq || !out_item) return DSA_ERR_INVALID_INPUT;
    if (pq->size == 0) return DSA_ERR_EMPTY;
    *out_item = pq->data[0];
    return DSA_OK;
}
