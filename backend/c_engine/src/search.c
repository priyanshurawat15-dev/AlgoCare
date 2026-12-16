#include "search.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

static void search_add_trace(SearchResult *res, const char *fmt, ...) {
    if (!res) return;
    if (res->trace_count >= res->trace_capacity) {
        int new_cap = res->trace_capacity == 0 ? 32 : res->trace_capacity * 2;
        SearchTraceStep *next = (SearchTraceStep *)realloc(res->trace, (size_t)new_cap * sizeof(SearchTraceStep));
        if (!next) return;
        res->trace = next;
        res->trace_capacity = new_cap;
    }
    va_list args;
    va_start(args, fmt);
    vsnprintf(res->trace[res->trace_count].message, DSA_MAX_TRACE, fmt, args);
    va_end(args);
    res->trace_count++;
}

static int str_contains_ci(const char *haystack, const char *needle) {
    if (!haystack || !needle || needle[0] == '\0') return 0;
    size_t nlen = strlen(needle);
    size_t hlen = strlen(haystack);
    if (nlen > hlen) return 0;
    for (size_t i = 0; i <= hlen - nlen; i++) {
        size_t j = 0;
        while (j < nlen && tolower((unsigned char)haystack[i + j]) == tolower((unsigned char)needle[j])) {
            j++;
        }
        if (j == nlen) return 1;
    }
    return 0;
}

DsaStatus search_result_init(SearchResult *res, int max_matches) {
    if (!res) return DSA_ERR_INVALID_INPUT;
    int cap = max_matches > 0 ? max_matches : 1;
    res->match_indices = (int *)malloc((size_t)cap * sizeof(int));
    if (!res->match_indices) return DSA_ERR_ALLOC;
    res->trace = (SearchTraceStep *)malloc(32 * sizeof(SearchTraceStep));
    if (!res->trace) {
        free(res->match_indices);
        res->match_indices = NULL;
        return DSA_ERR_ALLOC;
    }
    res->comparisons = 0;
    res->match_count = 0;
    res->trace_count = 0;
    res->trace_capacity = 32;
    return DSA_OK;
}

void search_result_free(SearchResult *res) {
    if (!res) return;
    free(res->match_indices);
    free(res->trace);
    res->match_indices = NULL;
    res->trace = NULL;
    res->comparisons = 0;
    res->match_count = 0;
    res->trace_count = 0;
    res->trace_capacity = 0;
}

DsaStatus linear_search_patients(const PatientRecord *arr, int n, const char *query, SearchResult *res) {
    if (!res || !query || query[0] == '\0') return DSA_ERR_INVALID_INPUT;
    if (n < 0 || (n > 0 && !arr)) return DSA_ERR_INVALID_INPUT;

    for (int i = 0; i < n; i++) {
        res->comparisons++;
        int matched = str_contains_ci(arr[i].patient_id, query) ||
                      str_contains_ci(arr[i].full_name, query) ||
                      str_contains_ci(arr[i].phone, query);
        if (matched) {
            res->match_indices[res->match_count++] = i;
            search_add_trace(res, "LINEAR idx[%d] (%s | %s) -> MATCH",
                             i, arr[i].patient_id, arr[i].full_name);
        } else {
            search_add_trace(res, "LINEAR idx[%d] (%s | %s) -> no match",
                             i, arr[i].patient_id, arr[i].full_name);
        }
    }
    return res->match_count > 0 ? DSA_OK : DSA_ERR_NOT_FOUND;
}

static void sort_patients_by_id_for_binary(PatientRecord *arr, int n) {
    for (int i = 1; i < n; i++) {
        PatientRecord key = arr[i];
        int j = i - 1;
        while (j >= 0 && strcmp(arr[j].patient_id, key.patient_id) > 0) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

DsaStatus binary_search_patient_id(PatientRecord *arr, int n, const char *target_id, SearchResult *res) {
    if (!res || !target_id || target_id[0] == '\0') return DSA_ERR_INVALID_INPUT;
    if (n < 0 || (n > 0 && !arr)) return DSA_ERR_INVALID_INPUT;
    if (n == 0) {
        search_add_trace(res, "BINARY array empty -> NOT FOUND");
        return DSA_ERR_NOT_FOUND;
    }

    /* Binary search requires sorted data */
    sort_patients_by_id_for_binary(arr, n);
    search_add_trace(res, "PRECONDITION sorted %d records by patient_id ascending", n);

    int low = 0;
    int high = n - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        res->comparisons++;
        int cmp = strcmp(arr[mid].patient_id, target_id);
        search_add_trace(res, "BINARY low=%d mid=%d high=%d -> arr[mid]=%s (cmp=%d)",
                         low, mid, high, arr[mid].patient_id, cmp);
        if (cmp == 0) {
            res->match_indices[res->match_count++] = mid;
            search_add_trace(res, "BINARY FOUND %s (%s) at sorted index %d",
                             arr[mid].patient_id, arr[mid].full_name, mid);
            return DSA_OK;
        } else if (cmp < 0) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }

    search_add_trace(res, "BINARY target %s NOT FOUND after %d comparisons",
                     target_id, res->comparisons);
    return DSA_ERR_NOT_FOUND;
}
