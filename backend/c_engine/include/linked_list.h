#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "dsa_types.h"

typedef struct MedicalListNode {
    MedicalHistoryItem item;
    struct MedicalListNode *next;
} MedicalListNode;

typedef struct {
    char message[DSA_MAX_TRACE];
} ListTraceStep;

typedef struct {
    MedicalListNode *head;
    int size;
    ListTraceStep *trace;
    int trace_count;
    int trace_capacity;
} MedicalLinkedList;

/* Initialize empty Singly Linked List */
DsaStatus list_init(MedicalLinkedList *list);

/* Free all nodes and trace memory */
void list_free(MedicalLinkedList *list);

/* Insert node in chronological order (ascending created_epoch, then id) */
DsaStatus list_insert_chronological(MedicalLinkedList *list, const MedicalHistoryItem *item);

/* Delete first node matching id */
DsaStatus list_delete_by_id(MedicalLinkedList *list, int id);

#endif /* LINKED_LIST_H */
