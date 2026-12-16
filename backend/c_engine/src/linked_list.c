#include "linked_list.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>

static void list_add_trace(MedicalLinkedList *list, const char *fmt, ...) {
    if (!list) return;
    if (list->trace_count >= list->trace_capacity) {
        int new_cap = list->trace_capacity == 0 ? 32 : list->trace_capacity * 2;
        ListTraceStep *next = (ListTraceStep *)realloc(list->trace, (size_t)new_cap * sizeof(ListTraceStep));
        if (!next) return;
        list->trace = next;
        list->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(list->trace[list->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    list->trace_count++;
}

DsaStatus list_init(MedicalLinkedList *list) {
    if (!list) return DSA_ERR_INVALID_INPUT;
    list->trace = (ListTraceStep *)malloc(32 * sizeof(ListTraceStep));
    if (!list->trace) return DSA_ERR_ALLOC;
    list->head = NULL;
    list->size = 0;
    list->trace_count = 0;
    list->trace_capacity = 32;
    return DSA_OK;
}

void list_free(MedicalLinkedList *list) {
    if (!list) return;
    MedicalListNode *curr = list->head;
    while (curr != NULL) {
        MedicalListNode *next = curr->next;
        free(curr);
        curr = next;
    }
    free(list->trace);
    list->head = NULL;
    list->size = 0;
    list->trace = NULL;
    list->trace_count = 0;
    list->trace_capacity = 0;
}

static int comes_before(const MedicalHistoryItem *a, const MedicalHistoryItem *b) {
    if (a->created_epoch != b->created_epoch) {
        return a->created_epoch < b->created_epoch;
    }
    return a->id < b->id;
}

DsaStatus list_insert_chronological(MedicalLinkedList *list, const MedicalHistoryItem *item) {
    if (!list || !item) return DSA_ERR_INVALID_INPUT;

    MedicalListNode *node = (MedicalListNode *)malloc(sizeof(MedicalListNode));
    if (!node) return DSA_ERR_ALLOC;
    node->item = *item;
    node->next = NULL;

    if (list->head == NULL || comes_before(item, &list->head->item)) {
        node->next = list->head;
        list->head = node;
        list->size++;
        list_add_trace(list, "INSERT_HEAD #%d (%s: %s) -> size=%d",
                       item->id, item->record_type, item->diagnosis, list->size);
        return DSA_OK;
    }

    MedicalListNode *curr = list->head;
    int pos = 1;
    while (curr->next != NULL && !comes_before(item, &curr->next->item)) {
        curr = curr->next;
        pos++;
    }
    node->next = curr->next;
    curr->next = node;
    list->size++;
    list_add_trace(list, "INSERT_AFTER pos=%d #%d (%s: %s) -> size=%d",
                   pos, item->id, item->record_type, item->diagnosis, list->size);
    return DSA_OK;
}

DsaStatus list_delete_by_id(MedicalLinkedList *list, int id) {
    if (!list) return DSA_ERR_INVALID_INPUT;
    if (list->head == NULL) return DSA_ERR_EMPTY;

    if (list->head->item.id == id) {
        MedicalListNode *victim = list->head;
        list->head = victim->next;
        free(victim);
        list->size--;
        list_add_trace(list, "DELETE_HEAD #%d -> size=%d", id, list->size);
        return DSA_OK;
    }

    MedicalListNode *curr = list->head;
    while (curr->next != NULL && curr->next->item.id != id) {
        curr = curr->next;
    }
    if (curr->next == NULL) {
        list_add_trace(list, "DELETE_MISS #%d not found", id);
        return DSA_ERR_NOT_FOUND;
    }

    MedicalListNode *victim = curr->next;
    curr->next = victim->next;
    free(victim);
    list->size--;
    list_add_trace(list, "DELETE_NODE #%d -> size=%d", id, list->size);
    return DSA_OK;
}
