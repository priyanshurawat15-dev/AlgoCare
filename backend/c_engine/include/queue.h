#ifndef FIFO_QUEUE_H
#define FIFO_QUEUE_H

#include "dsa_types.h"

typedef struct QueueNode {
    QueueAppointmentItem item;
    struct QueueNode *next;
} QueueNode;

typedef struct {
    char message[DSA_MAX_TRACE];
} QueueTraceStep;

typedef struct {
    QueueNode *front;
    QueueNode *rear;
    int size;
    QueueTraceStep *trace;
    int trace_count;
    int trace_capacity;
} FifoQueue;

/* Initialize an empty FIFO Queue */
DsaStatus queue_init(FifoQueue *q);

/* Free all nodes and trace memory */
void queue_free(FifoQueue *q);

/* Add appointment to the rear of the queue (O(1)) */
DsaStatus queue_enqueue(FifoQueue *q, const QueueAppointmentItem *item);

/* Remove appointment from the front of the queue (O(1)) */
DsaStatus queue_dequeue(FifoQueue *q, QueueAppointmentItem *out_item);

/* Inspect front appointment without removing (O(1)) */
DsaStatus queue_peek(const FifoQueue *q, QueueAppointmentItem *out_item);

#endif /* FIFO_QUEUE_H */
