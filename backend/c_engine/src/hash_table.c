#include "hash_table.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static void ht_add_trace(PatientHashTable *ht, const char *fmt, ...) {
    if (!ht) return;
    if (ht->trace_count >= ht->trace_capacity) {
        int new_cap = ht->trace_capacity == 0 ? 32 : ht->trace_capacity * 2;
        HashTraceStep *next = (HashTraceStep *)realloc(ht->trace, (size_t)new_cap * sizeof(HashTraceStep));
        if (!next) return;
        ht->trace = next;
        ht->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(ht->trace[ht->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    ht->trace_count++;
}

unsigned long ht_djb2_hash(const char *str) {
    unsigned long hash = 5381;
    if (!str) return hash;
    int c;
    while ((c = (unsigned char)*str++) != 0) {
        hash = ((hash << 5) + hash) + (unsigned long)c; /* hash * 33 + c */
    }
    return hash;
}

DsaStatus ht_init(PatientHashTable *ht) {
    if (!ht) return DSA_ERR_INVALID_INPUT;
    ht->trace = (HashTraceStep *)malloc(32 * sizeof(HashTraceStep));
    if (!ht->trace) return DSA_ERR_ALLOC;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
    ht->collisions = 0;
    ht->trace_count = 0;
    ht->trace_capacity = 32;
    return DSA_OK;
}

void ht_free(PatientHashTable *ht) {
    if (!ht) return;
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *curr = ht->buckets[i];
        while (curr != NULL) {
            HashNode *next = curr->next;
            free(curr);
            curr = next;
        }
        ht->buckets[i] = NULL;
    }
    free(ht->trace);
    ht->count = 0;
    ht->collisions = 0;
    ht->trace = NULL;
    ht->trace_count = 0;
    ht->trace_capacity = 0;
}

DsaStatus ht_insert(PatientHashTable *ht, const PatientRecord *item) {
    if (!ht || !item || item->patient_id[0] == '\0') return DSA_ERR_INVALID_INPUT;

    unsigned long h = ht_djb2_hash(item->patient_id);
    int bucket = (int)(h % HASH_TABLE_SIZE);

    /* Update if key already exists */
    HashNode *curr = ht->buckets[bucket];
    while (curr != NULL) {
        if (strcmp(curr->item.patient_id, item->patient_id) == 0) {
            curr->item = *item;
            ht_add_trace(ht, "UPDATE key=%s at bucket[%d] (duplicate key)", item->patient_id, bucket);
            return DSA_OK;
        }
        curr = curr->next;
    }

    HashNode *node = (HashNode *)malloc(sizeof(HashNode));
    if (!node) return DSA_ERR_ALLOC;
    node->item = *item;
    node->raw_hash = h;

    if (ht->buckets[bucket] != NULL) {
        ht->collisions++;
        ht_add_trace(ht, "INSERT key=%s -> hash=%lu -> bucket[%d] (COLLISION chained)",
                     item->patient_id, h, bucket);
    } else {
        ht_add_trace(ht, "INSERT key=%s -> hash=%lu -> bucket[%d]",
                     item->patient_id, h, bucket);
    }

    node->next = ht->buckets[bucket];
    ht->buckets[bucket] = node;
    ht->count++;
    return DSA_OK;
}

DsaStatus ht_search(PatientHashTable *ht, const char *patient_id,
                    PatientRecord *out_item, int *out_bucket, int *out_probes) {
    if (!ht || !patient_id || patient_id[0] == '\0') return DSA_ERR_INVALID_INPUT;

    unsigned long h = ht_djb2_hash(patient_id);
    int bucket = (int)(h % HASH_TABLE_SIZE);
    if (out_bucket) *out_bucket = bucket;

    HashNode *curr = ht->buckets[bucket];
    int probes = 0;
    while (curr != NULL) {
        probes++;
        if (strcmp(curr->item.patient_id, patient_id) == 0) {
            if (out_item) *out_item = curr->item;
            if (out_probes) *out_probes = probes;
            ht_add_trace(ht, "SEARCH key=%s -> bucket[%d] -> FOUND in %d probe(s)",
                         patient_id, bucket, probes);
            return DSA_OK;
        }
        curr = curr->next;
    }

    if (out_probes) *out_probes = probes;
    ht_add_trace(ht, "SEARCH key=%s -> bucket[%d] -> NOT FOUND (%d probe(s))",
                 patient_id, bucket, probes);
    return DSA_ERR_NOT_FOUND;
}
