#include <assert.h>
#include <stdio.h>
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

static EmergencyHeapItem make_emg(int id, const char *code, const char *name,
                                  const char *prio, int status_rank,
                                  int weight, long long epoch) {
    EmergencyHeapItem item;
    memset(&item, 0, sizeof(item));
    item.id = id;
    dsa_str_copy(item.case_code, code, sizeof(item.case_code));
    dsa_str_copy(item.patient_name, name, sizeof(item.patient_name));
    dsa_str_copy(item.triage_priority, prio, sizeof(item.triage_priority));
    item.status_rank = status_rank;
    item.priority_weight = weight;
    item.arrived_epoch = epoch;
    return item;
}

static QueueAppointmentItem make_apt(int id, const char *num, const char *patient, const char *slot) {
    QueueAppointmentItem item;
    memset(&item, 0, sizeof(item));
    item.id = id;
    dsa_str_copy(item.appointment_number, num, sizeof(item.appointment_number));
    dsa_str_copy(item.patient_name, patient, sizeof(item.patient_name));
    dsa_str_copy(item.doctor_name, "Dr. Test", sizeof(item.doctor_name));
    dsa_str_copy(item.department, "General Medicine", sizeof(item.department));
    dsa_str_copy(item.appointment_date, "2026-12-17", sizeof(item.appointment_date));
    dsa_str_copy(item.time_slot, slot, sizeof(item.time_slot));
    dsa_str_copy(item.status, "Scheduled", sizeof(item.status));
    dsa_str_copy(item.created_at, "2026-12-17 09:00:00", sizeof(item.created_at));
    return item;
}

static void test_priority_queue_ordering_and_edge_cases(void) {
    MinHeapPQ pq;
    assert(pq_init(&pq, 2) == DSA_OK);

    /* Edge case: empty extract & peek */
    EmergencyHeapItem out;
    assert(pq_peek(&pq, &out) == DSA_ERR_EMPTY);
    assert(pq_extract_min(&pq, &out) == DSA_ERR_EMPTY);

    /* Insert Low (arrived earliest), Medium, Critical (arrived latest), Critical (arrived earlier) */
    assert(pq_insert(&pq, &((EmergencyHeapItem){0})) == DSA_OK);
    pq_free(&pq);

    assert(pq_init(&pq, 2) == DSA_OK); /* Test dynamic resize from capacity 2 -> 4 -> 8 */
    EmergencyHeapItem low = make_emg(1, "EMG-01", "Low Early", "Low", 1, 4, 100);
    EmergencyHeapItem med = make_emg(2, "EMG-02", "Med Mid", "Medium", 1, 3, 200);
    EmergencyHeapItem crit_late = make_emg(3, "EMG-03", "Crit Late", "Critical", 1, 1, 500);
    EmergencyHeapItem crit_early = make_emg(4, "EMG-04", "Crit Early", "Critical", 1, 1, 300);
    EmergencyHeapItem assigned_crit = make_emg(5, "EMG-05", "Assigned Crit", "Critical", 2, 1, 50);

    assert(pq_insert(&pq, &low) == DSA_OK);
    assert(pq_insert(&pq, &med) == DSA_OK);
    assert(pq_insert(&pq, &crit_late) == DSA_OK);
    assert(pq_insert(&pq, &crit_early) == DSA_OK);
    assert(pq_insert(&pq, &assigned_crit) == DSA_OK);
    assert(pq.size == 5);

    /* Extract order: Crit Early (Waiting) -> Crit Late (Waiting) -> Med -> Low -> Assigned Crit */
    assert(pq_extract_min(&pq, &out) == DSA_OK);
    assert(strcmp(out.case_code, "EMG-04") == 0);

    assert(pq_extract_min(&pq, &out) == DSA_OK);
    assert(strcmp(out.case_code, "EMG-03") == 0);

    assert(pq_extract_min(&pq, &out) == DSA_OK);
    assert(strcmp(out.case_code, "EMG-02") == 0);

    assert(pq_extract_min(&pq, &out) == DSA_OK);
    assert(strcmp(out.case_code, "EMG-01") == 0);

    assert(pq_extract_min(&pq, &out) == DSA_OK);
    assert(strcmp(out.case_code, "EMG-05") == 0);

    assert(pq.size == 0);
    assert(pq_extract_min(&pq, &out) == DSA_ERR_EMPTY);

    pq_free(&pq);
    printf("[PASS] test_priority_queue_ordering_and_edge_cases\n");
}

static void test_fifo_queue_ordering_and_edge_cases(void) {
    FifoQueue q;
    assert(queue_init(&q) == DSA_OK);

    QueueAppointmentItem out;
    assert(queue_peek(&q, &out) == DSA_ERR_EMPTY);
    assert(queue_dequeue(&q, &out) == DSA_ERR_EMPTY);

    QueueAppointmentItem a1 = make_apt(1, "APT-001", "Patient One", "10:00 AM");
    QueueAppointmentItem a2 = make_apt(2, "APT-002", "Patient Two", "10:30 AM");
    QueueAppointmentItem a3 = make_apt(3, "APT-003", "Patient Three", "11:00 AM");

    assert(queue_enqueue(&q, &a1) == DSA_OK);
    assert(queue_enqueue(&q, &a2) == DSA_OK);
    assert(queue_enqueue(&q, &a3) == DSA_OK);
    assert(q.size == 3);

    assert(queue_peek(&q, &out) == DSA_OK);
    assert(strcmp(out.appointment_number, "APT-001") == 0);

    assert(queue_dequeue(&q, &out) == DSA_OK);
    assert(strcmp(out.appointment_number, "APT-001") == 0);
    assert(queue_dequeue(&q, &out) == DSA_OK);
    assert(strcmp(out.appointment_number, "APT-002") == 0);
    assert(queue_dequeue(&q, &out) == DSA_OK);
    assert(strcmp(out.appointment_number, "APT-003") == 0);

    assert(q.size == 0);
    assert(q.front == NULL && q.rear == NULL);
    assert(queue_dequeue(&q, &out) == DSA_ERR_EMPTY);

    queue_free(&q);
    printf("[PASS] test_fifo_queue_ordering_and_edge_cases\n");
}

static void test_linked_list_chronological_and_delete(void) {
    MedicalLinkedList list;
    assert(list_init(&list) == DSA_OK);
    assert(list_delete_by_id(&list, 99) == DSA_ERR_EMPTY);

    MedicalHistoryItem m1 = {1, "Checkup", "Fever", "Dr. A", "2026-11-10 10:00:00", 200};
    MedicalHistoryItem m2 = {2, "Emergency", "STEMI", "Dr. B", "2026-11-09 08:00:00", 100};
    MedicalHistoryItem m3 = {3, "Followup", "Recovery", "Dr. A", "2026-11-11 09:00:00", 300};

    assert(list_insert_chronological(&list, &m1) == DSA_OK);
    assert(list_insert_chronological(&list, &m2) == DSA_OK);
    assert(list_insert_chronological(&list, &m3) == DSA_OK);
    assert(list.size == 3);
    assert(list.head->item.id == 2);
    assert(list.head->next->item.id == 1);
    assert(list.head->next->next->item.id == 3);

    assert(list_delete_by_id(&list, 999) == DSA_ERR_NOT_FOUND);
    assert(list_delete_by_id(&list, 1) == DSA_OK);
    assert(list.size == 2);
    assert(list.head->item.id == 2 && list.head->next->item.id == 3);

    list_free(&list);
    printf("[PASS] test_linked_list_chronological_and_delete\n");
}

static void test_stack_lifo_and_edge_cases(void) {
    OperationStack st;
    assert(stack_init(&st) == DSA_OK);

    StackOperationItem out;
    assert(stack_peek(&st, &out) == DSA_ERR_EMPTY);
    assert(stack_pop(&st, &out) == DSA_ERR_EMPTY);

    StackOperationItem s1 = {1, "REGISTERED", "Sarah", "Case EMG-01", "10:00"};
    StackOperationItem s2 = {2, "TRIAGED", "Dr. Ananya", "Priority 1", "10:05"};
    assert(stack_push(&st, &s1) == DSA_OK);
    assert(stack_push(&st, &s2) == DSA_OK);
    assert(st.size == 2);

    assert(stack_peek(&st, &out) == DSA_OK);
    assert(out.id == 2);

    assert(stack_pop(&st, &out) == DSA_OK);
    assert(out.id == 2);
    assert(stack_pop(&st, &out) == DSA_OK);
    assert(out.id == 1);
    assert(st.size == 0);
    assert(stack_pop(&st, &out) == DSA_ERR_EMPTY);

    stack_free(&st);
    printf("[PASS] test_stack_lifo_and_edge_cases\n");
}

static PatientRecord make_pat(int id, const char *pid, const char *name, int age, const char *phone) {
    PatientRecord p;
    memset(&p, 0, sizeof(p));
    p.id = id;
    dsa_str_copy(p.patient_id, pid, sizeof(p.patient_id));
    dsa_str_copy(p.full_name, name, sizeof(p.full_name));
    p.age = age;
    dsa_str_copy(p.phone, phone, sizeof(p.phone));
    dsa_str_copy(p.current_status, "Registered", sizeof(p.current_status));
    return p;
}

static void test_hash_table_chaining_and_lookup(void) {
    PatientHashTable ht;
    assert(ht_init(&ht) == DSA_OK);

    PatientRecord out;
    int bucket = -1, probes = 0;
    assert(ht_search(&ht, "MF-P-1001", &out, &bucket, &probes) == DSA_ERR_NOT_FOUND);

    for (int i = 1001; i <= 1015; i++) {
        char pid[32];
        snprintf(pid, sizeof(pid), "MF-P-%d", i);
        PatientRecord p = make_pat(i, pid, "Patient", 30 + (i % 10), "99999");
        assert(ht_insert(&ht, &p) == DSA_OK);
    }
    assert(ht.count == 15);
    assert(ht.collisions > 0); /* 15 keys in 11 buckets guarantees >= 4 collisions */

    assert(ht_search(&ht, "MF-P-1007", &out, &bucket, &probes) == DSA_OK);
    assert(strcmp(out.patient_id, "MF-P-1007") == 0);
    assert(probes >= 1);

    /* Duplicate key update */
    PatientRecord updated = make_pat(1007, "MF-P-1007", "Updated Name", 45, "88888");
    assert(ht_insert(&ht, &updated) == DSA_OK);
    assert(ht.count == 15);
    assert(ht_search(&ht, "MF-P-1007", &out, &bucket, &probes) == DSA_OK);
    assert(strcmp(out.full_name, "Updated Name") == 0);

    ht_free(&ht);
    printf("[PASS] test_hash_table_chaining_and_lookup\n");
}

static void test_linear_and_binary_search(void) {
    PatientRecord arr[4] = {
        make_pat(3, "MF-P-1003", "Rohan Deshmukh", 29, "9876543210"),
        make_pat(1, "MF-P-1001", "Kavita Sundaram", 42, "9123456780"),
        make_pat(4, "MF-P-1004", "Amina Begum", 67, "9988776655"),
        make_pat(2, "MF-P-1002", "Devendra Patil", 58, "9876500001")
    };

    SearchResult lin;
    assert(search_result_init(&lin, 4) == DSA_OK);
    assert(linear_search_patients(arr, 4, "98765", &lin) == DSA_OK);
    assert(lin.match_count == 2);
    assert(lin.comparisons == 4);
    search_result_free(&lin);

    SearchResult bin;
    assert(search_result_init(&bin, 4) == DSA_OK);
    assert(binary_search_patient_id(arr, 4, "MF-P-1002", &bin) == DSA_OK);
    assert(bin.match_count == 1);
    assert(strcmp(arr[bin.match_indices[0]].patient_id, "MF-P-1002") == 0);
    search_result_free(&bin);

    SearchResult miss;
    assert(search_result_init(&miss, 4) == DSA_OK);
    assert(binary_search_patient_id(arr, 4, "MF-P-9999", &miss) == DSA_ERR_NOT_FOUND);
    assert(miss.match_count == 0);
    search_result_free(&miss);

    printf("[PASS] test_linear_and_binary_search\n");
}

static void test_sorting_algorithms(void) {
    SortAlgorithm algos[3] = {SORT_ALGO_BUBBLE, SORT_ALGO_SELECTION, SORT_ALGO_INSERTION};
    for (int a = 0; a < 3; a++) {
        PatientRecord arr[4] = {
            make_pat(1, "MF-P-1001", "Zoya", 67, "1"),
            make_pat(2, "MF-P-1002", "Amit", 24, "2"),
            make_pat(3, "MF-P-1003", "Neha", 58, "3"),
            make_pat(4, "MF-P-1004", "Ravi", 42, "4")
        };
        SortMetrics m;
        assert(sort_metrics_init(&m) == DSA_OK);
        assert(sort_patients(arr, 4, algos[a], SORT_FIELD_AGE, 1, &m) == DSA_OK);
        assert(arr[0].age == 24 && arr[1].age == 42 && arr[2].age == 58 && arr[3].age == 67);
        assert(m.comparisons > 0);
        sort_metrics_free(&m);
    }
    printf("[PASS] test_sorting_algorithms\n");
}

static void test_dijkstra_shortest_path(void) {
    WeightedGraph g;
    assert(graph_init(&g, 4) == DSA_OK);
    dsa_str_copy(g.names[0], "Hospital Base", sizeof(g.names[0]));
    dsa_str_copy(g.names[1], "MG Road", sizeof(g.names[1]));
    dsa_str_copy(g.names[2], "Indiranagar", sizeof(g.names[2]));
    dsa_str_copy(g.names[3], "Isolated Node", sizeof(g.names[3]));

    assert(graph_add_edge(&g, 0, 1, 2.0) == DSA_OK);
    assert(graph_add_edge(&g, 1, 2, 3.0) == DSA_OK);
    assert(graph_add_edge(&g, 0, 2, 10.0) == DSA_OK);
    assert(graph_add_edge(&g, 0, 1, -1.0) == DSA_ERR_INVALID_INPUT); /* Reject negative weight */

    DijkstraResult res;
    assert(dijkstra_result_init(&res) == DSA_OK);
    assert(graph_dijkstra(&g, 0, 2, &res) == DSA_OK);
    assert(res.found == 1);
    assert(res.path_length == 3);
    assert(res.path[0] == 0 && res.path[1] == 1 && res.path[2] == 2);
    assert(res.total_distance > 4.99 && res.total_distance < 5.01);
    dijkstra_result_free(&res);

    /* Unreachable vertex edge case */
    assert(dijkstra_result_init(&res) == DSA_OK);
    assert(graph_dijkstra(&g, 0, 3, &res) == DSA_ERR_NOT_FOUND);
    assert(res.found == 0);
    dijkstra_result_free(&res);

    printf("[PASS] test_dijkstra_shortest_path\n");
}

int main(void) {
    test_priority_queue_ordering_and_edge_cases();
    test_fifo_queue_ordering_and_edge_cases();
    test_linked_list_chronological_and_delete();
    test_stack_lifo_and_edge_cases();
    test_hash_table_chaining_and_lookup();
    test_linear_and_binary_search();
    test_sorting_algorithms();
    test_dijkstra_shortest_path();
    printf("All 8 C DSA module tests passed!\n");
    return 0;
}
