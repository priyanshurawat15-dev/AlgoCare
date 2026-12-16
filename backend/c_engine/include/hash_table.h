#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "dsa_types.h"

#define HASH_TABLE_SIZE 11

typedef struct HashNode {
    PatientRecord item;
    unsigned long raw_hash;
    struct HashNode *next;
} HashNode;

typedef struct {
    char message[DSA_MAX_TRACE];
} HashTraceStep;

typedef struct {
    HashNode *buckets[HASH_TABLE_SIZE];
    int count;
    int collisions;
    HashTraceStep *trace;
    int trace_count;
    int trace_capacity;
} PatientHashTable;

/* djb2 string hash function */
unsigned long ht_djb2_hash(const char *str);

/* Initialize Hash Table */
DsaStatus ht_init(PatientHashTable *ht);

/* Free all chained nodes and trace memory */
void ht_free(PatientHashTable *ht);

/* Insert patient keyed by patient_id using separate chaining */
DsaStatus ht_insert(PatientHashTable *ht, const PatientRecord *item);

/* Search by exact patient_id; returns DSA_OK if found, DSA_ERR_NOT_FOUND otherwise */
DsaStatus ht_search(PatientHashTable *ht, const char *patient_id,
                    PatientRecord *out_item, int *out_bucket, int *out_probes);

#endif /* HASH_TABLE_H */
