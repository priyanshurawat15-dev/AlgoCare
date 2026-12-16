#include "sort.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

static void sort_add_trace(SortMetrics *m, const char *fmt, ...) {
    if (!m) return;
    if (m->trace_count >= m->trace_capacity) {
        int new_cap = m->trace_capacity == 0 ? 64 : m->trace_capacity * 2;
        SortTraceStep *next = (SortTraceStep *)realloc(m->trace, (size_t)new_cap * sizeof(SortTraceStep));
        if (!next) return;
        m->trace = next;
        m->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(m->trace[m->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    m->trace_count++;
}

DsaStatus sort_metrics_init(SortMetrics *m) {
    if (!m) return DSA_ERR_INVALID_INPUT;
    m->trace = (SortTraceStep *)malloc(64 * sizeof(SortTraceStep));
    if (!m->trace) return DSA_ERR_ALLOC;
    m->comparisons = 0;
    m->swaps = 0;
    m->trace_count = 0;
    m->trace_capacity = 64;
    return DSA_OK;
}

void sort_metrics_free(SortMetrics *m) {
    if (!m) return;
    free(m->trace);
    m->trace = NULL;
    m->comparisons = 0;
    m->swaps = 0;
    m->trace_count = 0;
    m->trace_capacity = 0;
}

static int compare_records(const PatientRecord *a, const PatientRecord *b,
                           SortField field, int ascending) {
    int cmp = 0;
    if (field == SORT_FIELD_AGE) {
        cmp = (a->age < b->age) ? -1 : (a->age > b->age ? 1 : 0);
    } else if (field == SORT_FIELD_PATIENT_ID) {
        cmp = strcmp(a->patient_id, b->patient_id);
    } else {
        cmp = strcmp(a->full_name, b->full_name);
    }
    return ascending ? cmp : -cmp;
}

static void swap_records(PatientRecord *a, PatientRecord *b) {
    PatientRecord tmp = *a;
    *a = *b;
    *b = tmp;
}

DsaStatus sort_patients(PatientRecord *arr, int n, SortAlgorithm algo,
                        SortField field, int ascending, SortMetrics *m) {
    if (!m || n < 0 || (n > 0 && !arr)) return DSA_ERR_INVALID_INPUT;
    if (n <= 1) {
        sort_add_trace(m, "TRIVIAL n=%d already sorted", n);
        return DSA_OK;
    }

    if (algo == SORT_ALGO_BUBBLE) {
        for (int i = 0; i < n - 1; i++) {
            int swapped = 0;
            for (int j = 0; j < n - i - 1; j++) {
                m->comparisons++;
                if (compare_records(&arr[j], &arr[j + 1], field, ascending) > 0) {
                    swap_records(&arr[j], &arr[j + 1]);
                    m->swaps++;
                    swapped = 1;
                    sort_add_trace(m, "BUBBLE pass %d: swap [%d](%s) <-> [%d](%s)",
                                   i + 1, j, arr[j].patient_id, j + 1, arr[j + 1].patient_id);
                }
            }
            if (!swapped) {
                sort_add_trace(m, "BUBBLE pass %d: no swaps -> early exit", i + 1);
                break;
            }
        }
    } else if (algo == SORT_ALGO_SELECTION) {
        for (int i = 0; i < n - 1; i++) {
            int best_idx = i;
            for (int j = i + 1; j < n; j++) {
                m->comparisons++;
                if (compare_records(&arr[j], &arr[best_idx], field, ascending) < 0) {
                    best_idx = j;
                }
            }
            if (best_idx != i) {
                swap_records(&arr[i], &arr[best_idx]);
                m->swaps++;
                sort_add_trace(m, "SELECTION step %d: swap [%d] <-> [%d] (%s)",
                               i + 1, i, best_idx, arr[i].patient_id);
            } else {
                sort_add_trace(m, "SELECTION step %d: [%d] (%s) already in position",
                               i + 1, i, arr[i].patient_id);
            }
        }
    } else if (algo == SORT_ALGO_INSERTION) {
        for (int i = 1; i < n; i++) {
            PatientRecord key = arr[i];
            int j = i - 1;
            while (j >= 0) {
                m->comparisons++;
                if (compare_records(&arr[j], &key, field, ascending) > 0) {
                    arr[j + 1] = arr[j];
                    m->swaps++; /* shift counted as movement */
                    j--;
                } else {
                    break;
                }
            }
            arr[j + 1] = key;
            sort_add_trace(m, "INSERTION i=%d: placed %s at index %d",
                           i, key.patient_id, j + 1);
        }
    } else {
        return DSA_ERR_INVALID_INPUT;
    }

    return DSA_OK;
}
