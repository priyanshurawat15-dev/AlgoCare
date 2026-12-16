#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dsa_types.h"
#include "priority_queue.h"
#include "queue.h"
#include "linked_list.h"
#include "stack.h"
#include "hash_table.h"
#include "search.h"
#include "sort.h"
#include "graph.h"

/* Split a mutable line in-place by '|' into at most max_fields pointers */
static int split_pipe_fields(char *line, char **fields, int max_fields) {
    int count = 0;
    char *p = line;
    fields[count++] = p;
    while (*p != '\0' && count < max_fields) {
        if (*p == '|') {
            *p = '\0';
            fields[count++] = p + 1;
        }
        p++;
    }
    return count;
}

static void print_pq_item_json(const EmergencyHeapItem *item) {
    fputs("{", stdout);
    printf("\"id\":%d,", item->id);
    fputs("\"case_code\":", stdout); dsa_print_json_string(item->case_code); fputs(",", stdout);
    fputs("\"patient_name\":", stdout); dsa_print_json_string(item->patient_name); fputs(",", stdout);
    fputs("\"triage_priority\":", stdout); dsa_print_json_string(item->triage_priority); fputs(",", stdout);
    printf("\"status_rank\":%d,", item->status_rank);
    printf("\"priority_weight\":%d,", item->priority_weight);
    printf("\"arrived_epoch\":%lld", item->arrived_epoch);
    fputs("}", stdout);
}

static void print_queue_item_json(const QueueAppointmentItem *item) {
    fputs("{", stdout);
    printf("\"id\":%d,", item->id);
    fputs("\"appointment_number\":", stdout); dsa_print_json_string(item->appointment_number); fputs(",", stdout);
    fputs("\"patient_name\":", stdout); dsa_print_json_string(item->patient_name); fputs(",", stdout);
    fputs("\"doctor_name\":", stdout); dsa_print_json_string(item->doctor_name); fputs(",", stdout);
    fputs("\"department\":", stdout); dsa_print_json_string(item->department); fputs(",", stdout);
    fputs("\"appointment_date\":", stdout); dsa_print_json_string(item->appointment_date); fputs(",", stdout);
    fputs("\"time_slot\":", stdout); dsa_print_json_string(item->time_slot); fputs(",", stdout);
    fputs("\"status\":", stdout); dsa_print_json_string(item->status); fputs(",", stdout);
    fputs("\"created_at\":", stdout); dsa_print_json_string(item->created_at);
    fputs("}", stdout);
}

static int handle_priority_queue(void) {
    char line[1024];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing action line for priority_queue");
        return 1;
    }
    dsa_chomp(line);
    char action[32];
    dsa_str_copy(action, line, sizeof(action));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing item count for priority_queue");
        return 1;
    }
    int n = atoi(line);
    if (n < 0 || n > 10000) {
        dsa_print_json_error("Invalid item count for priority_queue");
        return 1;
    }

    MinHeapPQ pq;
    if (pq_init(&pq, n > 0 ? n : 8) != DSA_OK) {
        dsa_print_json_error("Memory allocation failed initializing Min-Heap");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        if (!fgets(line, sizeof(line), stdin)) {
            pq_free(&pq);
            dsa_print_json_error("Unexpected EOF reading priority_queue items");
            return 1;
        }
        dsa_chomp(line);
        char *fields[8];
        int fc = split_pipe_fields(line, fields, 7);
        if (fc < 7) {
            pq_free(&pq);
            dsa_print_json_error("Malformed pipe-delimited emergency item");
            return 1;
        }

        EmergencyHeapItem item;
        memset(&item, 0, sizeof(item));
        item.id = atoi(fields[0]);
        dsa_str_copy(item.case_code, fields[1], sizeof(item.case_code));
        dsa_str_copy(item.patient_name, fields[2], sizeof(item.patient_name));
        dsa_str_copy(item.triage_priority, fields[3], sizeof(item.triage_priority));
        item.status_rank = atoi(fields[4]);
        item.priority_weight = atoi(fields[5]);
        item.arrived_epoch = atoll(fields[6]);

        if (pq_insert(&pq, &item) != DSA_OK) {
            pq_free(&pq);
            dsa_print_json_error("Failed to insert item into Min-Heap");
            return 1;
        }
    }

    /* Snapshot internal heap array before extraction */
    EmergencyHeapItem *heap_snapshot = NULL;
    int heap_len = pq.size;
    if (heap_len > 0) {
        heap_snapshot = (EmergencyHeapItem *)malloc((size_t)heap_len * sizeof(EmergencyHeapItem));
        if (!heap_snapshot) {
            pq_free(&pq);
            dsa_print_json_error("Memory allocation failed for heap snapshot");
            return 1;
        }
        memcpy(heap_snapshot, pq.data, (size_t)heap_len * sizeof(EmergencyHeapItem));
    }

    EmergencyHeapItem *ordered = NULL;
    int ordered_len = 0;
    EmergencyHeapItem extracted_first;
    int has_extracted_first = 0;

    if (strcmp(action, "EXTRACT_ONE") == 0) {
        if (pq_extract_min(&pq, &extracted_first) == DSA_OK) {
            has_extracted_first = 1;
        }
        ordered_len = pq.size;
        if (ordered_len > 0) {
            ordered = (EmergencyHeapItem *)malloc((size_t)ordered_len * sizeof(EmergencyHeapItem));
            if (!ordered) {
                free(heap_snapshot);
                pq_free(&pq);
                dsa_print_json_error("Memory allocation failed for remaining items");
                return 1;
            }
            for (int i = 0; i < ordered_len; i++) {
                pq_extract_min(&pq, &ordered[i]);
            }
        }
    } else {
        ordered_len = pq.size;
        if (ordered_len > 0) {
            ordered = (EmergencyHeapItem *)malloc((size_t)ordered_len * sizeof(EmergencyHeapItem));
            if (!ordered) {
                free(heap_snapshot);
                pq_free(&pq);
                dsa_print_json_error("Memory allocation failed for ordered output");
                return 1;
            }
            for (int i = 0; i < ordered_len; i++) {
                pq_extract_min(&pq, &ordered[i]);
            }
            extracted_first = ordered[0];
            has_extracted_first = 1;
        }
    }

    fputs("{\"ok\":true,\"algorithm\":\"Min-Heap Priority Queue\",", stdout);
    fputs("\"heap_array\":[", stdout);
    for (int i = 0; i < heap_len; i++) {
        if (i > 0) fputs(",", stdout);
        print_pq_item_json(&heap_snapshot[i]);
    }
    fputs("],\"ordered\":[", stdout);
    for (int i = 0; i < ordered_len; i++) {
        if (i > 0) fputs(",", stdout);
        print_pq_item_json(&ordered[i]);
    }
    fputs("],\"extracted_first\":", stdout);
    if (has_extracted_first) {
        print_pq_item_json(&extracted_first);
    } else {
        fputs("null", stdout);
    }
    printf(",\"metrics\":{\"input_size\":%d,\"comparisons\":%d,\"swaps\":%d},",
           n, pq.comparisons, pq.swaps);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < pq.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(pq.trace[i].message);
    }
    fputs("]}\n", stdout);

    free(heap_snapshot);
    free(ordered);
    pq_free(&pq);
    return 0;
}

static int handle_fifo_queue(void) {
    char line[1024];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing action line for fifo_queue");
        return 1;
    }
    dsa_chomp(line);
    char action[32];
    dsa_str_copy(action, line, sizeof(action));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing item count for fifo_queue");
        return 1;
    }
    int n = atoi(line);
    if (n < 0 || n > 10000) {
        dsa_print_json_error("Invalid item count for fifo_queue");
        return 1;
    }

    FifoQueue q;
    if (queue_init(&q) != DSA_OK) {
        dsa_print_json_error("Memory allocation failed initializing FIFO Queue");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        if (!fgets(line, sizeof(line), stdin)) {
            queue_free(&q);
            dsa_print_json_error("Unexpected EOF reading fifo_queue items");
            return 1;
        }
        dsa_chomp(line);
        char *fields[10];
        int fc = split_pipe_fields(line, fields, 9);
        if (fc < 9) {
            queue_free(&q);
            dsa_print_json_error("Malformed pipe-delimited appointment item");
            return 1;
        }

        QueueAppointmentItem item;
        memset(&item, 0, sizeof(item));
        item.id = atoi(fields[0]);
        dsa_str_copy(item.appointment_number, fields[1], sizeof(item.appointment_number));
        dsa_str_copy(item.patient_name, fields[2], sizeof(item.patient_name));
        dsa_str_copy(item.doctor_name, fields[3], sizeof(item.doctor_name));
        dsa_str_copy(item.department, fields[4], sizeof(item.department));
        dsa_str_copy(item.appointment_date, fields[5], sizeof(item.appointment_date));
        dsa_str_copy(item.time_slot, fields[6], sizeof(item.time_slot));
        dsa_str_copy(item.status, fields[7], sizeof(item.status));
        dsa_str_copy(item.created_at, fields[8], sizeof(item.created_at));

        if (queue_enqueue(&q, &item) != DSA_OK) {
            queue_free(&q);
            dsa_print_json_error("Failed to enqueue appointment item");
            return 1;
        }
    }

    QueueAppointmentItem dequeued_item;
    int has_dequeued = 0;
    if (strcmp(action, "DEQUEUE_ONE") == 0) {
        if (queue_dequeue(&q, &dequeued_item) == DSA_OK) {
            has_dequeued = 1;
        }
    }

    fputs("{\"ok\":true,\"algorithm\":\"FIFO Queue (Linked List)\",", stdout);
    fputs("\"queue\":[", stdout);
    QueueNode *curr = q.front;
    int idx = 0;
    while (curr != NULL) {
        if (idx > 0) fputs(",", stdout);
        print_queue_item_json(&curr->item);
        curr = curr->next;
        idx++;
    }
    fputs("],\"front\":", stdout);
    if (q.front) print_queue_item_json(&q.front->item); else fputs("null", stdout);
    fputs(",\"rear\":", stdout);
    if (q.rear) print_queue_item_json(&q.rear->item); else fputs("null", stdout);
    fputs(",\"dequeued\":", stdout);
    if (has_dequeued) print_queue_item_json(&dequeued_item); else fputs("null", stdout);
    printf(",\"metrics\":{\"input_size\":%d,\"remaining_size\":%d},", n, q.size);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < q.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(q.trace[i].message);
    }
    fputs("]}\n", stdout);

    queue_free(&q);
    return 0;
}

static void print_med_item_json(const MedicalHistoryItem *item) {
    fputs("{", stdout);
    printf("\"id\":%d,", item->id);
    fputs("\"record_type\":", stdout); dsa_print_json_string(item->record_type); fputs(",", stdout);
    fputs("\"diagnosis\":", stdout); dsa_print_json_string(item->diagnosis); fputs(",", stdout);
    fputs("\"doctor_name\":", stdout); dsa_print_json_string(item->doctor_name); fputs(",", stdout);
    fputs("\"created_at\":", stdout); dsa_print_json_string(item->created_at); fputs(",", stdout);
    printf("\"created_epoch\":%lld", item->created_epoch);
    fputs("}", stdout);
}

static int handle_linked_list(void) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing action line for linked_list");
        return 1;
    }
    dsa_chomp(line);
    char action[32];
    dsa_str_copy(action, line, sizeof(action));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing target_id line for linked_list");
        return 1;
    }
    int target_id = atoi(line);

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing item count for linked_list");
        return 1;
    }
    int n = atoi(line);
    if (n < 0 || n > 10000) {
        dsa_print_json_error("Invalid item count for linked_list");
        return 1;
    }

    MedicalLinkedList list;
    if (list_init(&list) != DSA_OK) {
        dsa_print_json_error("Memory allocation failed initializing Linked List");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        if (!fgets(line, sizeof(line), stdin)) {
            list_free(&list);
            dsa_print_json_error("Unexpected EOF reading linked_list items");
            return 1;
        }
        dsa_chomp(line);
        char *fields[8];
        int fc = split_pipe_fields(line, fields, 6);
        if (fc < 6) {
            list_free(&list);
            dsa_print_json_error("Malformed pipe-delimited medical history item");
            return 1;
        }

        MedicalHistoryItem item;
        memset(&item, 0, sizeof(item));
        item.id = atoi(fields[0]);
        dsa_str_copy(item.record_type, fields[1], sizeof(item.record_type));
        dsa_str_copy(item.diagnosis, fields[2], sizeof(item.diagnosis));
        dsa_str_copy(item.doctor_name, fields[3], sizeof(item.doctor_name));
        dsa_str_copy(item.created_at, fields[4], sizeof(item.created_at));
        item.created_epoch = atoll(fields[5]);

        if (list_insert_chronological(&list, &item) != DSA_OK) {
            list_free(&list);
            dsa_print_json_error("Failed to insert node into Linked List");
            return 1;
        }
    }

    if (strcmp(action, "DELETE_ID") == 0) {
        list_delete_by_id(&list, target_id);
    }

    fputs("{\"ok\":true,\"algorithm\":\"Singly Linked List\",", stdout);
    fputs("\"nodes\":[", stdout);
    MedicalListNode *curr = list.head;
    int idx = 0;
    while (curr != NULL) {
        if (idx > 0) fputs(",", stdout);
        print_med_item_json(&curr->item);
        curr = curr->next;
        idx++;
    }
    fputs("],\"head\":", stdout);
    if (list.head) print_med_item_json(&list.head->item); else fputs("null", stdout);
    printf(",\"metrics\":{\"input_size\":%d,\"list_size\":%d},", n, list.size);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < list.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(list.trace[i].message);
    }
    fputs("]}\n", stdout);

    list_free(&list);
    return 0;
}

static void print_stack_item_json(const StackOperationItem *item) {
    fputs("{", stdout);
    printf("\"id\":%d,", item->id);
    fputs("\"action_type\":", stdout); dsa_print_json_string(item->action_type); fputs(",", stdout);
    fputs("\"actor_name\":", stdout); dsa_print_json_string(item->actor_name); fputs(",", stdout);
    fputs("\"details\":", stdout); dsa_print_json_string(item->details); fputs(",", stdout);
    fputs("\"created_at\":", stdout); dsa_print_json_string(item->created_at);
    fputs("}", stdout);
}

static int handle_stack(void) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing action line for stack");
        return 1;
    }
    dsa_chomp(line);
    char action[32];
    dsa_str_copy(action, line, sizeof(action));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing item count for stack");
        return 1;
    }
    int n = atoi(line);
    if (n < 0 || n > 10000) {
        dsa_print_json_error("Invalid item count for stack");
        return 1;
    }

    OperationStack st;
    if (stack_init(&st) != DSA_OK) {
        dsa_print_json_error("Memory allocation failed initializing Stack");
        return 1;
    }

    for (int i = 0; i < n; i++) {
        if (!fgets(line, sizeof(line), stdin)) {
            stack_free(&st);
            dsa_print_json_error("Unexpected EOF reading stack items");
            return 1;
        }
        dsa_chomp(line);
        char *fields[6];
        int fc = split_pipe_fields(line, fields, 5);
        if (fc < 5) {
            stack_free(&st);
            dsa_print_json_error("Malformed pipe-delimited stack item");
            return 1;
        }

        StackOperationItem item;
        memset(&item, 0, sizeof(item));
        item.id = atoi(fields[0]);
        dsa_str_copy(item.action_type, fields[1], sizeof(item.action_type));
        dsa_str_copy(item.actor_name, fields[2], sizeof(item.actor_name));
        dsa_str_copy(item.details, fields[3], sizeof(item.details));
        dsa_str_copy(item.created_at, fields[4], sizeof(item.created_at));

        if (stack_push(&st, &item) != DSA_OK) {
            stack_free(&st);
            dsa_print_json_error("Failed to push item onto Stack");
            return 1;
        }
    }

    StackOperationItem popped;
    int has_popped = 0;
    if (strcmp(action, "POP_ONE") == 0) {
        if (stack_pop(&st, &popped) == DSA_OK) {
            has_popped = 1;
        }
    }

    fputs("{\"ok\":true,\"algorithm\":\"LIFO Stack (Linked)\",", stdout);
    fputs("\"stack\":[", stdout);
    StackNode *curr = st.top;
    int idx = 0;
    while (curr != NULL) {
        if (idx > 0) fputs(",", stdout);
        print_stack_item_json(&curr->item);
        curr = curr->next;
        idx++;
    }
    fputs("],\"top\":", stdout);
    if (st.top) print_stack_item_json(&st.top->item); else fputs("null", stdout);
    fputs(",\"popped\":", stdout);
    if (has_popped) print_stack_item_json(&popped); else fputs("null", stdout);
    printf(",\"metrics\":{\"input_size\":%d,\"stack_size\":%d},", n, st.size);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < st.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(st.trace[i].message);
    }
    fputs("]}\n", stdout);

    stack_free(&st);
    return 0;
}

static void print_patient_json(const PatientRecord *p) {
    fputs("{", stdout);
    printf("\"id\":%d,", p->id);
    fputs("\"patient_id\":", stdout); dsa_print_json_string(p->patient_id); fputs(",", stdout);
    fputs("\"full_name\":", stdout); dsa_print_json_string(p->full_name); fputs(",", stdout);
    printf("\"age\":%d,", p->age);
    fputs("\"phone\":", stdout); dsa_print_json_string(p->phone); fputs(",", stdout);
    fputs("\"current_status\":", stdout); dsa_print_json_string(p->current_status);
    fputs("}", stdout);
}

static int read_patient_records(PatientRecord **out_arr, int *out_n) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing patient count");
        return 0;
    }
    int n = atoi(line);
    if (n < 0 || n > 10000) {
        dsa_print_json_error("Invalid patient count");
        return 0;
    }
    PatientRecord *arr = NULL;
    if (n > 0) {
        arr = (PatientRecord *)malloc((size_t)n * sizeof(PatientRecord));
        if (!arr) {
            dsa_print_json_error("Memory allocation failed for patient array");
            return 0;
        }
        for (int i = 0; i < n; i++) {
            if (!fgets(line, sizeof(line), stdin)) {
                free(arr);
                dsa_print_json_error("Unexpected EOF reading patient records");
                return 0;
            }
            dsa_chomp(line);
            char *fields[8];
            int fc = split_pipe_fields(line, fields, 6);
            if (fc < 6) {
                free(arr);
                dsa_print_json_error("Malformed pipe-delimited patient record");
                return 0;
            }
            memset(&arr[i], 0, sizeof(PatientRecord));
            arr[i].id = atoi(fields[0]);
            dsa_str_copy(arr[i].patient_id, fields[1], sizeof(arr[i].patient_id));
            dsa_str_copy(arr[i].full_name, fields[2], sizeof(arr[i].full_name));
            arr[i].age = atoi(fields[3]);
            dsa_str_copy(arr[i].phone, fields[4], sizeof(arr[i].phone));
            dsa_str_copy(arr[i].current_status, fields[5], sizeof(arr[i].current_status));
        }
    }
    *out_arr = arr;
    *out_n = n;
    return 1;
}

static int handle_hash_table(void) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing lookup_id for hash_table");
        return 1;
    }
    dsa_chomp(line);
    char lookup_id[DSA_MAX_CODE];
    dsa_str_copy(lookup_id, line, sizeof(lookup_id));

    PatientRecord *arr = NULL;
    int n = 0;
    if (!read_patient_records(&arr, &n)) return 1;

    PatientHashTable ht;
    if (ht_init(&ht) != DSA_OK) {
        free(arr);
        dsa_print_json_error("Memory allocation failed initializing Hash Table");
        return 1;
    }
    for (int i = 0; i < n; i++) {
        if (ht_insert(&ht, &arr[i]) != DSA_OK) {
            ht_free(&ht);
            free(arr);
            dsa_print_json_error("Failed to insert record into Hash Table");
            return 1;
        }
    }

    PatientRecord found_item;
    int found_bucket = -1;
    int probes = 0;
    int found = 0;
    if (lookup_id[0] != '\0') {
        found = (ht_search(&ht, lookup_id, &found_item, &found_bucket, &probes) == DSA_OK);
    }

    fputs("{\"ok\":true,\"algorithm\":\"Hash Table (Separate Chaining, djb2)\",", stdout);
    printf("\"table_size\":%d,", HASH_TABLE_SIZE);
    fputs("\"buckets\":[", stdout);
    for (int b = 0; b < HASH_TABLE_SIZE; b++) {
        if (b > 0) fputs(",", stdout);
        printf("{\"index\":%d,\"chain\":[", b);
        HashNode *curr = ht.buckets[b];
        int first = 1;
        while (curr != NULL) {
            if (!first) fputs(",", stdout);
            first = 0;
            fputs("{\"raw_hash\":", stdout);
            printf("%lu,", curr->raw_hash);
            fputs("\"patient\":", stdout);
            print_patient_json(&curr->item);
            fputs("}", stdout);
            curr = curr->next;
        }
        fputs("]}", stdout);
    }
    fputs("],\"lookup\":{\"query\":", stdout);
    dsa_print_json_string(lookup_id);
    printf(",\"found\":%s,\"bucket\":%d,\"probes\":%d,\"patient\":",
           found ? "true" : "false", found_bucket, probes);
    if (found) print_patient_json(&found_item); else fputs("null", stdout);
    printf("},\"metrics\":{\"count\":%d,\"collisions\":%d,\"load_factor\":%.2f},",
           ht.count, ht.collisions, (double)ht.count / (double)HASH_TABLE_SIZE);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < ht.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(ht.trace[i].message);
    }
    fputs("]}\n", stdout);

    ht_free(&ht);
    free(arr);
    return 0;
}

static int handle_search(void) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing mode for search");
        return 1;
    }
    dsa_chomp(line);
    char mode[32];
    dsa_str_copy(mode, line, sizeof(mode));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing query for search");
        return 1;
    }
    dsa_chomp(line);
    char query[DSA_MAX_STR];
    dsa_str_copy(query, line, sizeof(query));

    PatientRecord *arr = NULL;
    int n = 0;
    if (!read_patient_records(&arr, &n)) return 1;

    SearchResult res;
    if (search_result_init(&res, n > 0 ? n : 1) != DSA_OK) {
        free(arr);
        dsa_print_json_error("Memory allocation failed initializing SearchResult");
        return 1;
    }

    int is_binary = (strcmp(mode, "BINARY") == 0);
    DsaStatus st = is_binary
        ? binary_search_patient_id(arr, n, query, &res)
        : linear_search_patients(arr, n, query, &res);

    if (st == DSA_ERR_INVALID_INPUT) {
        search_result_free(&res);
        free(arr);
        dsa_print_json_error("Search query cannot be empty");
        return 1;
    }

    fputs("{\"ok\":true,\"algorithm\":", stdout);
    dsa_print_json_string(is_binary ? "Binary Search (Exact ID on Sorted Array)" : "Linear Search (Substring Match)");
    fputs(",\"matches\":[", stdout);
    for (int i = 0; i < res.match_count; i++) {
        if (i > 0) fputs(",", stdout);
        print_patient_json(&arr[res.match_indices[i]]);
    }
    printf("],\"metrics\":{\"input_size\":%d,\"comparisons\":%d,\"matches\":%d},",
           n, res.comparisons, res.match_count);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < res.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(res.trace[i].message);
    }
    fputs("]}\n", stdout);

    search_result_free(&res);
    free(arr);
    return 0;
}

static int handle_sort(void) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing algorithm for sort");
        return 1;
    }
    dsa_chomp(line);
    char algo_str[32];
    dsa_str_copy(algo_str, line, sizeof(algo_str));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing field for sort");
        return 1;
    }
    dsa_chomp(line);
    char field_str[32];
    dsa_str_copy(field_str, line, sizeof(field_str));

    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing order for sort");
        return 1;
    }
    dsa_chomp(line);
    int ascending = (strcmp(line, "DESC") != 0);

    SortAlgorithm algo = SORT_ALGO_BUBBLE;
    const char *algo_name = "Bubble Sort";
    if (strcmp(algo_str, "SELECTION") == 0) {
        algo = SORT_ALGO_SELECTION;
        algo_name = "Selection Sort";
    } else if (strcmp(algo_str, "INSERTION") == 0) {
        algo = SORT_ALGO_INSERTION;
        algo_name = "Insertion Sort";
    }

    SortField field = SORT_FIELD_AGE;
    if (strcmp(field_str, "patient_id") == 0) field = SORT_FIELD_PATIENT_ID;
    else if (strcmp(field_str, "full_name") == 0) field = SORT_FIELD_FULL_NAME;

    PatientRecord *arr = NULL;
    int n = 0;
    if (!read_patient_records(&arr, &n)) return 1;

    SortMetrics m;
    if (sort_metrics_init(&m) != DSA_OK) {
        free(arr);
        dsa_print_json_error("Memory allocation failed initializing SortMetrics");
        return 1;
    }

    sort_patients(arr, n, algo, field, ascending, &m);

    fputs("{\"ok\":true,\"algorithm\":", stdout);
    dsa_print_json_string(algo_name);
    fputs(",\"sorted\":[", stdout);
    for (int i = 0; i < n; i++) {
        if (i > 0) fputs(",", stdout);
        print_patient_json(&arr[i]);
    }
    printf("],\"metrics\":{\"input_size\":%d,\"comparisons\":%d,\"swaps\":%d},",
           n, m.comparisons, m.swaps);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < m.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(m.trace[i].message);
    }
    fputs("]}\n", stdout);

    sort_metrics_free(&m);
    free(arr);
    return 0;
}

static int handle_dijkstra(void) {
    char line[2048];
    if (!fgets(line, sizeof(line), stdin)) {
        dsa_print_json_error("Missing src|dst|V|E line for dijkstra");
        return 1;
    }
    dsa_chomp(line);
    char *hdr[6];
    if (split_pipe_fields(line, hdr, 4) < 4) {
        dsa_print_json_error("Malformed dijkstra header (expected src|dst|V|E)");
        return 1;
    }
    int src = atoi(hdr[0]);
    int dst = atoi(hdr[1]);
    int v_count = atoi(hdr[2]);
    int e_count = atoi(hdr[3]);

    WeightedGraph g;
    if (graph_init(&g, v_count) != DSA_OK) {
        dsa_print_json_error("Invalid vertex count for dijkstra");
        return 1;
    }

    for (int i = 0; i < v_count; i++) {
        if (!fgets(line, sizeof(line), stdin)) {
            dsa_print_json_error("Unexpected EOF reading vertex names");
            return 1;
        }
        dsa_chomp(line);
        dsa_str_copy(g.names[i], line, sizeof(g.names[i]));
    }

    for (int i = 0; i < e_count; i++) {
        if (!fgets(line, sizeof(line), stdin)) {
            dsa_print_json_error("Unexpected EOF reading graph edges");
            return 1;
        }
        dsa_chomp(line);
        char *ef[4];
        if (split_pipe_fields(line, ef, 3) < 3) {
            dsa_print_json_error("Malformed edge line");
            return 1;
        }
        int u = atoi(ef[0]);
        int v = atoi(ef[1]);
        double w = atof(ef[2]);
        if (graph_add_edge(&g, u, v, w) != DSA_OK) {
            dsa_print_json_error("Invalid edge index or negative weight");
            return 1;
        }
    }

    DijkstraResult res;
    if (dijkstra_result_init(&res) != DSA_OK) {
        dsa_print_json_error("Memory allocation failed initializing DijkstraResult");
        return 1;
    }

    DsaStatus st = graph_dijkstra(&g, src, dst, &res);
    if (st == DSA_ERR_INVALID_INPUT) {
        dijkstra_result_free(&res);
        dsa_print_json_error("Invalid source or destination vertex index");
        return 1;
    }

    fputs("{\"ok\":true,\"algorithm\":\"Dijkstra Shortest Path (Weighted Graph)\",", stdout);
    printf("\"found\":%s,\"total_distance_km\":%.2f,",
           res.found ? "true" : "false", res.total_distance);
    fputs("\"path\":[", stdout);
    for (int i = 0; i < res.path_length; i++) {
        int node_idx = res.path[i];
        if (i > 0) fputs(",", stdout);
        printf("{\"index\":%d,\"name\":", node_idx);
        dsa_print_json_string(g.names[node_idx]);
        fputs("}", stdout);
    }
    printf("],\"metrics\":{\"vertices\":%d,\"edges\":%d,\"relaxed_edges\":%d,\"hops\":%d},",
           v_count, e_count, res.relaxed_edges, res.path_length > 0 ? res.path_length - 1 : 0);
    fputs("\"trace\":[", stdout);
    for (int i = 0; i < res.trace_count; i++) {
        if (i > 0) fputs(",", stdout);
        dsa_print_json_string(res.trace[i].message);
    }
    fputs("]}\n", stdout);

    dijkstra_result_free(&res);
    return 0;
}

int main(int argc, char **argv) {
    const char *cmd = NULL;
    for (int i = 1; i < argc - 1; i++) {
        if (strcmp(argv[i], "--cmd") == 0) {
            cmd = argv[i + 1];
            break;
        }
    }

    if (!cmd) {
        dsa_print_json_error("Usage: algocare_dsa --cmd <priority_queue|fifo_queue>");
        return 1;
    }

    if (strcmp(cmd, "priority_queue") == 0) {
        return handle_priority_queue();
    } else if (strcmp(cmd, "fifo_queue") == 0) {
        return handle_fifo_queue();
    } else if (strcmp(cmd, "linked_list") == 0) {
        return handle_linked_list();
    } else if (strcmp(cmd, "stack") == 0) {
        return handle_stack();
    } else if (strcmp(cmd, "hash_table") == 0) {
        return handle_hash_table();
    } else if (strcmp(cmd, "search") == 0) {
        return handle_search();
    } else if (strcmp(cmd, "sort") == 0) {
        return handle_sort();
    } else if (strcmp(cmd, "dijkstra") == 0) {
        return handle_dijkstra();
    }

    dsa_print_json_error("Unknown command");
    return 1;
}
