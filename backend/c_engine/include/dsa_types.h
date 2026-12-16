#ifndef DSA_TYPES_H
#define DSA_TYPES_H

#include <stddef.h>
#include <stdio.h>

#define DSA_MAX_STR 128
#define DSA_MAX_CODE 32
#define DSA_MAX_TRACE 256

/* Error codes returned by C DSA modules */
typedef enum {
    DSA_OK = 0,
    DSA_ERR_INVALID_INPUT = 1,
    DSA_ERR_ALLOC = 2,
    DSA_ERR_EMPTY = 3,
    DSA_ERR_FULL = 4,
    DSA_ERR_NOT_FOUND = 5
} DsaStatus;

/* Emergency case node used by Min-Heap Priority Queue */
typedef struct {
    int id;
    char case_code[DSA_MAX_CODE];
    char patient_name[DSA_MAX_STR];
    char triage_priority[DSA_MAX_CODE];
    int status_rank;      /* 1=Waiting, 2=Assigned, 3=Under Treatment, 4=Transferred, 5=Resolved */
    int priority_weight;  /* 1=Critical, 2=High, 3=Medium, 4=Low */
    long long arrived_epoch;
} EmergencyHeapItem;

/* OPD Appointment node used by FIFO Queue */
typedef struct {
    int id;
    char appointment_number[DSA_MAX_CODE];
    char patient_name[DSA_MAX_STR];
    char doctor_name[DSA_MAX_STR];
    char department[DSA_MAX_STR];
    char appointment_date[DSA_MAX_CODE];
    char time_slot[DSA_MAX_CODE];
    char status[DSA_MAX_CODE];
    char created_at[DSA_MAX_CODE];
} QueueAppointmentItem;

/* Medical History node used by Singly Linked List */
typedef struct {
    int id;
    char record_type[DSA_MAX_CODE];
    char diagnosis[DSA_MAX_STR];
    char doctor_name[DSA_MAX_STR];
    char created_at[DSA_MAX_CODE];
    long long created_epoch;
} MedicalHistoryItem;

/* Hospital Operation item used by LIFO Stack */
typedef struct {
    int id;
    char action_type[DSA_MAX_CODE];
    char actor_name[DSA_MAX_STR];
    char details[DSA_MAX_STR];
    char created_at[DSA_MAX_CODE];
} StackOperationItem;

/* Patient Record used by Hash Table, Searching, and Sorting */
typedef struct {
    int id;
    char patient_id[DSA_MAX_CODE];
    char full_name[DSA_MAX_STR];
    int age;
    char phone[DSA_MAX_CODE];
    char current_status[DSA_MAX_CODE];
} PatientRecord;

/* Safe string copy ensuring null-termination */
static inline void dsa_str_copy(char *dst, const char *src, size_t dst_size) {
    if (!dst || dst_size == 0) return;
    if (!src) {
        dst[0] = '\0';
        return;
    }
    size_t i = 0;
    while (i + 1 < dst_size && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Strip trailing CR/LF from a line read via fgets */
static inline void dsa_chomp(char *s) {
    if (!s) return;
    size_t len = 0;
    while (s[len] != '\0') len++;
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[--len] = '\0';
    }
}

/* Print a JSON-escaped string (with surrounding quotes) to stdout */
void dsa_print_json_string(const char *s);

/* Print standard JSON error object to stdout */
void dsa_print_json_error(const char *message);

#endif /* DSA_TYPES_H */
