from flask import Blueprint, request, jsonify
from ..database.db import query_all
from ..middleware.auth import authenticate
from ..services.c_dsa_service import (
    CDsaExecutionError,
    get_module_source,
    get_simulated_graph_metadata,
    run_dijkstra_c,
    run_fifo_queue_c,
    run_hash_table_c,
    run_linked_list_c,
    run_priority_queue_c,
    run_search_c,
    run_sort_c,
    run_stack_c,
)

dsa_bp = Blueprint('dsa', __name__, url_prefix='/api/dsa')


@dsa_bp.route('/source/<module_name>', methods=['GET'])
@authenticate
def get_dsa_source(module_name):
    try:
        data = get_module_source(module_name)
        return jsonify(data)
    except KeyError:
        return jsonify({'error': f'Unknown DSA module: {module_name}'}), 404
    except OSError as exc:
        return jsonify({'error': f'Failed to read C source files: {exc}'}), 500


@dsa_bp.route('/priority-queue/live', methods=['GET'])
@authenticate
def get_live_priority_queue():
    sql = '''
      SELECT e.id, e.case_code, e.triage_priority, e.priority_weight, e.status, e.arrived_at,
             p.full_name as patient_name
      FROM emergency_cases e
      JOIN patients p ON e.patient_id = p.id
    '''
    rows = query_all(sql)
    try:
        c_result = run_priority_queue_c(rows, action='SORT_ALL')
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/priority-queue/simulate', methods=['POST'])
@authenticate
def simulate_priority_queue():
    data = request.get_json() or {}
    items = data.get('items')
    action = data.get('action', 'SORT_ALL')
    if not isinstance(items, list):
        return jsonify({'error': 'items must be a list of emergency cases.'}), 400
    try:
        c_result = run_priority_queue_c(items, action=action)
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/fifo-queue/live', methods=['GET'])
@authenticate
def get_live_fifo_queue():
    sql = '''
      SELECT apt.id, apt.appointment_number, apt.department, apt.appointment_date,
             apt.time_slot, apt.status, apt.created_at,
             p.full_name as patient_name,
             d.full_name as doctor_name
      FROM appointments apt
      JOIN patients p ON apt.patient_id = p.id
      JOIN doctors d ON apt.doctor_id = d.id
      WHERE apt.status IN ('Scheduled', 'Confirmed')
      ORDER BY apt.created_at ASC, apt.id ASC
    '''
    rows = query_all(sql)
    try:
        c_result = run_fifo_queue_c(rows, action='LIST_ALL')
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/fifo-queue/simulate', methods=['POST'])
@authenticate
def simulate_fifo_queue():
    data = request.get_json() or {}
    items = data.get('items')
    action = data.get('action', 'LIST_ALL')
    if not isinstance(items, list):
        return jsonify({'error': 'items must be a list of appointments.'}), 400
    try:
        c_result = run_fifo_queue_c(items, action=action)
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/linked-list/live', methods=['GET'])
@authenticate
def get_live_linked_list():
    patient_id = request.args.get('patient_id', type=int)
    sql = '''
      SELECT m.id, m.record_type, m.diagnosis, m.created_at,
             COALESCE(d.full_name, 'Attending Physician') as doctor_name,
             p.full_name as patient_name, p.patient_id as patient_code
      FROM medical_records m
      JOIN patients p ON m.patient_id = p.id
      LEFT JOIN doctors d ON m.doctor_id = d.id
    '''
    params = []
    if patient_id:
        sql += ' WHERE m.patient_id = ?'
        params.append(patient_id)
    sql += ' ORDER BY m.id ASC'
    rows = query_all(sql, tuple(params))
    try:
        c_result = run_linked_list_c(rows, action='LIST_ALL')
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/linked-list/simulate', methods=['POST'])
@authenticate
def simulate_linked_list():
    data = request.get_json() or {}
    items = data.get('items')
    action = data.get('action', 'LIST_ALL')
    target_id = int(data.get('target_id') or 0)
    if not isinstance(items, list):
        return jsonify({'error': 'items must be a list of medical history nodes.'}), 400
    try:
        c_result = run_linked_list_c(items, action=action, target_id=target_id)
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/stack/live', methods=['GET'])
@authenticate
def get_live_stack():
    sql = '''
      SELECT id, action_type, performed_by_name as actor_name, details, created_at
      FROM emergency_activity_logs
      ORDER BY id ASC
      LIMIT 15
    '''
    rows = query_all(sql)
    try:
        c_result = run_stack_c(rows, action='LIST_ALL')
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/stack/simulate', methods=['POST'])
@authenticate
def simulate_stack():
    data = request.get_json() or {}
    items = data.get('items')
    action = data.get('action', 'LIST_ALL')
    if not isinstance(items, list):
        return jsonify({'error': 'items must be a list of stack operations.'}), 400
    try:
        c_result = run_stack_c(items, action=action)
        return jsonify(c_result)
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/hash-table', methods=['GET', 'POST'])
@authenticate
def hash_table_lookup():
    if request.method == 'POST':
        data = request.get_json() or {}
        lookup_id = (data.get('lookup_id') or '').strip()
        items = data.get('items')
    else:
        lookup_id = (request.args.get('lookup_id') or '').strip()
        items = None

    if items is None:
        items = query_all('SELECT id, patient_id, full_name, age, phone, current_status FROM patients ORDER BY id ASC')

    try:
        return jsonify(run_hash_table_c(items, lookup_id=lookup_id))
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/search', methods=['POST'])
@authenticate
def search_patients_dsa():
    data = request.get_json() or {}
    mode = (data.get('mode') or 'LINEAR').strip()
    query = (data.get('query') or '').strip()
    if not query:
        return jsonify({'error': 'Search query is required.'}), 400
    items = data.get('items')
    if items is None:
        items = query_all('SELECT id, patient_id, full_name, age, phone, current_status FROM patients ORDER BY id ASC')
    try:
        return jsonify(run_search_c(items, mode=mode, query=query))
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/sort', methods=['POST'])
@authenticate
def sort_patients_dsa():
    data = request.get_json() or {}
    algorithm = (data.get('algorithm') or 'BUBBLE').strip()
    field = (data.get('field') or 'age').strip()
    ascending = bool(data.get('ascending', True))
    items = data.get('items')
    if items is None:
        items = query_all('SELECT id, patient_id, full_name, age, phone, current_status FROM patients ORDER BY id ASC')
    try:
        return jsonify(run_sort_c(items, algorithm=algorithm, field=field, ascending=ascending))
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/dijkstra', methods=['GET', 'POST'])
@authenticate
def dijkstra_route():
    if request.method == 'POST':
        data = request.get_json() or {}
        src = int(data.get('src', 0))
        dst = int(data.get('dst', 2))
    else:
        src = request.args.get('src', default=0, type=int)
        dst = request.args.get('dst', default=2, type=int)

    try:
        return jsonify(run_dijkstra_c(src, dst))
    except CDsaExecutionError as exc:
        return jsonify({'error': str(exc)}), 500


@dsa_bp.route('/graph/locations', methods=['GET'])
@authenticate
def graph_locations():
    return jsonify(get_simulated_graph_metadata())
