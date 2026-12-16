#ifndef SORT_H
#define SORT_H

#include "dsa_types.h"

typedef enum {
    SORT_ALGO_BUBBLE = 0,
    SORT_ALGO_SELECTION = 1,
    SORT_ALGO_INSERTION = 2
} SortAlgorithm;

typedef enum {
    SORT_FIELD_AGE = 0,
    SORT_FIELD_PATIENT_ID = 1,
    SORT_FIELD_FULL_NAME = 2
} SortField;

typedef struct {
    char message[DSA_MAX_TRACE];
} SortTraceStep;

typedef struct {
    int comparisons;
    int swaps;
    SortTraceStep *trace;
    int trace_count;
    int trace_capacity;
} SortMetrics;

/* Initialize SortMetrics */
DsaStatus sort_metrics_init(SortMetrics *m);

/* Free SortMetrics trace */
void sort_metrics_free(SortMetrics *m);

/* Sort PatientRecord array in-place using Bubble, Selection, or Insertion Sort */
DsaStatus sort_patients(PatientRecord *arr, int n, SortAlgorithm algo,
                        SortField field, int ascending, SortMetrics *m);

#endif /* SORT_H */
