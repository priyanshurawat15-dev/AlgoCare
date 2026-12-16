#include "queue.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

static void queue_add_trace(FifoQueue *q, const char *fmt, ...) {
    if (!q) return;
    if (q->trace_count >= q->trace_capacity) {
        int new_cap = q->trace_capacity == 0 ? 32 : q->trace_capacity * 2;
        QueueTraceStep *next = (QueueTraceStep *)realloc(q->trace, (size_t)new_cap * sizeof(QueueTraceStep));
        if (!next) return;
        q->trace = next;
        q->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(q->trace[q->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    q->trace_count++;
}

DsaStatus queue_init(FifoQueue *q) {
    if (!q) return DSA_ERR_INVALID_INPUT;
    q->trace = (QueueTraceStep *)malloc(32 * sizeof(QueueTraceStep));
    if (!q->trace) return DSA_ERR_ALLOC;

    q->front = NULL;
    q->rear = NULL;
    q->size = 0;
    q->trace_count = 0;
    q->trace_capacity = 32;
    return DSA_OK;
}

void queue_free(FifoQueue *q) {
    if (!q) return;
    QueueNode *curr = q->front;
    while (curr != NULL) {
        QueueNode *next = curr->next;
        free(curr);
        curr = next;
    }
    free(q->trace);
    q->front = NULL;
    q->rear = NULL;
    q->size = 0;
    q->trace = NULL;
    q->trace_count = 0;
    q->trace_capacity = 0;
}

DsaStatus queue_enqueue(FifoQueue *q, const QueueAppointmentItem *item) {
    if (!q || !item) return DSA_ERR_INVALID_INPUT;

    QueueNode *node = (QueueNode *)malloc(sizeof(QueueNode));
    if (!node) return DSA_ERR_ALLOC;

    node->item = *item;
    node->next = NULL;

    if (q->rear == NULL) {
        q->front = node;
        q->rear = node;
    } else {
        q->rear->next = node;
        q->rear = node;
    }
    q->size++;

    queue_add_trace(q, "ENQUEUE %s (%s, %s) at REAR -> size=%d",
                    item->appointment_number, item->patient_name, item->time_slot, q->size);
    return DSA_OK;
}

DsaStatus queue_dequeue(FifoQueue *q, QueueAppointmentItem *out_item) {
    if (!q || !out_item) return DSA_ERR_INVALID_INPUT;
    if (q->front == NULL) return DSA_ERR_EMPTY;

    QueueNode *temp = q->front;
    *out_item = temp->item;
    q->front = temp->next;
    if (q->front == NULL) {
        q->rear = NULL;
    }
    free(temp);
    q->size--;

    queue_add_trace(q, "DEQUEUE %s (%s) from FRONT -> size=%d",
                    out_item->appointment_number, out_item->patient_name, q->size);
    return DSA_OK;
}

DsaStatus queue_peek(const FifoQueue *q, QueueAppointmentItem *out_item) {
    if (!q || !out_item) return DSA_ERR_INVALID_INPUT;
    if (q->front == NULL) return DSA_ERR_EMPTY;
    *out_item = q->front->item;
    return DSA_OK;
}
