#ifndef SEARCH_H
#define SEARCH_H

#include "dsa_types.h"

typedef struct {
    char message[DSA_MAX_TRACE];
} SearchTraceStep;

typedef struct {
    int comparisons;
    int match_count;
    int *match_indices;
    SearchTraceStep *trace;
    int trace_count;
    int trace_capacity;
} SearchResult;

/* Initialize SearchResult */
DsaStatus search_result_init(SearchResult *res, int max_matches);

/* Free SearchResult memory */
void search_result_free(SearchResult *res);

/* O(n) Linear Search: case-insensitive substring match across patient_id, full_name, phone */
DsaStatus linear_search_patients(const PatientRecord *arr, int n, const char *query, SearchResult *res);

/* O(log n) Binary Search: exact match on patient_id (sorts copy or array in-place first) */
DsaStatus binary_search_patient_id(PatientRecord *arr, int n, const char *target_id, SearchResult *res);

#endif /* SEARCH_H */
