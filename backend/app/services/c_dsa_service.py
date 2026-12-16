import datetime
import json
import math
import subprocess
from pathlib import Path

C_ENGINE_DIR = Path(__file__).resolve().parent.parent.parent / 'c_engine'
C_BINARY_PATH = C_ENGINE_DIR / 'algocare_dsa.exe'

STATUS_RANK_MAP = {
    'Waiting': 1,
    'Assigned': 2,
    'Under Treatment': 3,
    'Transferred': 4,
    'Resolved': 5,
}

PRIORITY_WEIGHT_MAP = {
    'Critical': 1,
    'High': 2,
    'Medium': 3,
    'Low': 4,
}

SOURCE_MODULES = {
    'priority_queue': ('include/priority_queue.h', 'src/priority_queue.c'),
    'queue': ('include/queue.h', 'src/queue.c'),
    'linked_list': ('include/linked_list.h', 'src/linked_list.c'),
    'stack': ('include/stack.h', 'src/stack.c'),
    'hash_table': ('include/hash_table.h', 'src/hash_table.c'),
    'search': ('include/search.h', 'src/search.c'),
    'sort': ('include/sort.h', 'src/sort.c'),
    'graph': ('include/graph.h', 'src/graph.c'),
}

# Simulated city road graph over the 9 locations from ambulances.py
# Edge weights are computed mathematically from simulated (lat, lng) coordinates using Haversine formula
SIMULATED_GRAPH_LOCATIONS = [
    ('Hospital Main Emergency Bay', 12.9716, 77.5946),
    ('MG Road Metro Station', 12.9756, 77.6066),
    ('Indiranagar 100ft Road', 12.9784, 77.6408),
    ('Koramangala 5th Block', 12.9352, 77.6245),
    ('Jayanagar 4th Block', 12.9299, 77.5824),
    ('Outer Ring Road (Silk Board Junction)', 12.9172, 77.6228),
    ('HSR Layout Sector 2', 12.9121, 77.6446),
    ('Whitefield ITPL Main Road', 12.9863, 77.7314),
    ('Hebbal Flyover Expressway', 13.0358, 77.5970),
]

SIMULATED_GRAPH_EDGES = [
    (0, 1), (0, 4), (0, 8),
    (1, 2), (1, 3),
    (2, 3), (2, 7), (2, 8),
    (3, 4), (3, 5), (3, 6),
    (4, 5),
    (5, 6),
    (6, 7),
]


def _haversine_km(lat1: float, lng1: float, lat2: float, lng2: float) -> float:
    r = 6371.0
    p1, p2 = math.radians(lat1), math.radians(lat2)
    dp = math.radians(lat2 - lat1)
    dl = math.radians(lng2 - lng1)
    a = math.sin(dp / 2) ** 2 + math.cos(p1) * math.cos(p2) * math.sin(dl / 2) ** 2
    return round(2 * r * math.atan2(math.sqrt(a), math.sqrt(1 - a)), 2)


class CDsaExecutionError(RuntimeError):
    """Raised when the compiled C DSA executable fails or is unavailable."""


def sanitize_field(value) -> str:
    """Sanitize a field for pipe-delimited stdin transport to the C CLI."""
    if value is None:
        return ''
    text = str(value).replace('|', '/').replace('\r', ' ').replace('\n', ' ').strip()
    return text


def parse_epoch_seconds(dt_str) -> int:
    """Normalize SQLite datetime or ISO-8601 strings into UTC epoch seconds."""
    if not dt_str:
        return 0
    try:
        s = str(dt_str).strip().replace('Z', '+00:00')
        if 'T' in s:
            dt = datetime.datetime.fromisoformat(s)
        else:
            dt = datetime.datetime.strptime(s, '%Y-%m-%d %H:%M:%S').replace(tzinfo=datetime.timezone.utc)
        if dt.tzinfo is None:
            dt = dt.replace(tzinfo=datetime.timezone.utc)
        return int(dt.timestamp())
    except Exception:
        return 0


def run_c_command(cmd: str, stdin_payload: str) -> dict:
    """Execute algocare_dsa.exe with stdin_payload and parse strict JSON stdout."""
    if not C_BINARY_PATH.exists():
        raise CDsaExecutionError(
            f"Compiled C engine not found at {C_BINARY_PATH}. Run backend/c_engine/build.ps1 first."
        )

    try:
        proc = subprocess.run(
            [str(C_BINARY_PATH), '--cmd', cmd],
            input=stdin_payload,
            text=True,
            capture_output=True,
            timeout=5,
            check=False,
        )
    except subprocess.TimeoutExpired as exc:
        raise CDsaExecutionError(f"C engine command '{cmd}' timed out.") from exc
    except OSError as exc:
        raise CDsaExecutionError(f"Failed to execute C engine binary: {exc}") from exc

    stdout = (proc.stdout or '').strip()
    stderr = (proc.stderr or '').strip()

    if not stdout:
        raise CDsaExecutionError(
            f"C engine returned empty output (exit={proc.returncode}, stderr={stderr})."
        )

    try:
        parsed = json.loads(stdout)
    except json.JSONDecodeError as exc:
        raise CDsaExecutionError(
            f"Invalid JSON from C engine: {exc}. Raw output: {stdout[:200]}"
        ) from exc

    if not parsed.get('ok'):
        raise CDsaExecutionError(parsed.get('error') or 'C engine reported an error.')

    return parsed


def run_priority_queue_c(cases: list, action: str = 'SORT_ALL') -> dict:
    """Send emergency cases to C Min-Heap Priority Queue."""
    act = 'EXTRACT_ONE' if action == 'EXTRACT_ONE' else 'SORT_ALL'
    lines = [act, str(len(cases))]
    for c in cases:
        status_rank = STATUS_RANK_MAP.get(c.get('status'), 5)
        weight = int(c.get('priority_weight') or PRIORITY_WEIGHT_MAP.get(c.get('triage_priority'), 4))
        epoch = parse_epoch_seconds(c.get('arrived_at')) if 'arrived_epoch' not in c else int(c['arrived_epoch'])
        lines.append('|'.join([
            str(int(c.get('id') or 0)),
            sanitize_field(c.get('case_code') or 'EMG-NEW'),
            sanitize_field(c.get('patient_name') or 'Unknown'),
            sanitize_field(c.get('triage_priority') or 'Low'),
            str(status_rank),
            str(weight),
            str(epoch),
        ]))
    payload = '\n'.join(lines) + '\n'
    return run_c_command('priority_queue', payload)


def run_fifo_queue_c(appointments: list, action: str = 'LIST_ALL') -> dict:
    """Send OPD appointments to C FIFO Queue."""
    act = 'DEQUEUE_ONE' if action == 'DEQUEUE_ONE' else 'LIST_ALL'
    lines = [act, str(len(appointments))]
    for a in appointments:
        lines.append('|'.join([
            str(int(a.get('id') or 0)),
            sanitize_field(a.get('appointment_number') or 'APT-NEW'),
            sanitize_field(a.get('patient_name') or 'Unknown'),
            sanitize_field(a.get('doctor_name') or 'Unassigned'),
            sanitize_field(a.get('department') or 'OPD'),
            sanitize_field(a.get('appointment_date') or ''),
            sanitize_field(a.get('time_slot') or ''),
            sanitize_field(a.get('status') or 'Scheduled'),
            sanitize_field(a.get('created_at') or ''),
        ]))
    payload = '\n'.join(lines) + '\n'
    return run_c_command('fifo_queue', payload)


def run_linked_list_c(records: list, action: str = 'LIST_ALL', target_id: int = 0) -> dict:
    """Send patient medical history records to C Singly Linked List."""
    act = 'DELETE_ID' if action == 'DELETE_ID' else 'LIST_ALL'
    lines = [act, str(int(target_id)), str(len(records))]
    for r in records:
        epoch = parse_epoch_seconds(r.get('created_at')) if 'created_epoch' not in r else int(r['created_epoch'])
        lines.append('|'.join([
            str(int(r.get('id') or 0)),
            sanitize_field(r.get('record_type') or 'Encounter'),
            sanitize_field(r.get('diagnosis') or 'N/A'),
            sanitize_field(r.get('doctor_name') or 'Attending Physician'),
            sanitize_field(r.get('created_at') or ''),
            str(epoch),
        ]))
    payload = '\n'.join(lines) + '\n'
    return run_c_command('linked_list', payload)


def run_stack_c(operations: list, action: str = 'LIST_ALL') -> dict:
    """Send recent hospital operations to C LIFO Stack."""
    act = 'POP_ONE' if action == 'POP_ONE' else 'LIST_ALL'
    lines = [act, str(len(operations))]
    for op in operations:
        lines.append('|'.join([
            str(int(op.get('id') or 0)),
            sanitize_field(op.get('action_type') or 'ACTION'),
            sanitize_field(op.get('actor_name') or op.get('performed_by_name') or 'Staff'),
            sanitize_field(op.get('details') or ''),
            sanitize_field(op.get('created_at') or ''),
        ]))
    payload = '\n'.join(lines) + '\n'
    return run_c_command('stack', payload)


def _format_patient_lines(patients: list) -> list:
    lines = [str(len(patients))]
    for p in patients:
        lines.append('|'.join([
            str(int(p.get('id') or 0)),
            sanitize_field(p.get('patient_id') or ''),
            sanitize_field(p.get('full_name') or 'Unknown'),
            str(int(p.get('age') or 0)),
            sanitize_field(p.get('phone') or ''),
            sanitize_field(p.get('current_status') or 'Registered'),
        ]))
    return lines


def run_hash_table_c(patients: list, lookup_id: str = '') -> dict:
    """Build C Hash Table (djb2 + separate chaining) and optionally lookup patient_id."""
    lines = [sanitize_field(lookup_id)] + _format_patient_lines(patients)
    return run_c_command('hash_table', '\n'.join(lines) + '\n')


def run_search_c(patients: list, mode: str, query: str) -> dict:
    """Run Linear Search or Binary Search in C over patient records."""
    m = 'BINARY' if mode.upper() == 'BINARY' else 'LINEAR'
    lines = [m, sanitize_field(query)] + _format_patient_lines(patients)
    return run_c_command('search', '\n'.join(lines) + '\n')


def run_sort_c(patients: list, algorithm: str = 'BUBBLE', field: str = 'age', ascending: bool = True) -> dict:
    """Run Bubble, Selection, or Insertion Sort in C over patient records."""
    algo = algorithm.upper()
    if algo not in ('BUBBLE', 'SELECTION', 'INSERTION'):
        algo = 'BUBBLE'
    fld = field if field in ('age', 'patient_id', 'full_name') else 'age'
    order = 'ASC' if ascending else 'DESC'
    lines = [algo, fld, order] + _format_patient_lines(patients)
    return run_c_command('sort', '\n'.join(lines) + '\n')


def get_simulated_graph_metadata() -> dict:
    """Return simulated 9-node topology with Haversine edge weights."""
    nodes = [{'index': idx, 'name': name, 'lat': lat, 'lng': lng}
             for idx, (name, lat, lng) in enumerate(SIMULATED_GRAPH_LOCATIONS)]
    edges = []
    for u, v in SIMULATED_GRAPH_EDGES:
        _, lat1, lng1 = SIMULATED_GRAPH_LOCATIONS[u]
        _, lat2, lng2 = SIMULATED_GRAPH_LOCATIONS[v]
        edges.append({'u': u, 'v': v, 'weight_km': _haversine_km(lat1, lng1, lat2, lng2)})
    return {'nodes': nodes, 'edges': edges}


def run_dijkstra_c(src_idx: int, dst_idx: int) -> dict:
    """Run Dijkstra's shortest path in C over the simulated 9-location ambulance graph."""
    meta = get_simulated_graph_metadata()
    nodes = meta['nodes']
    edges = meta['edges']
    lines = [f"{int(src_idx)}|{int(dst_idx)}|{len(nodes)}|{len(edges)}"]
    for node in nodes:
        lines.append(sanitize_field(node['name']))
    for edge in edges:
        lines.append(f"{edge['u']}|{edge['v']}|{edge['weight_km']}")
    result = run_c_command('dijkstra', '\n'.join(lines) + '\n')
    result['graph'] = meta
    return result


def get_module_source(module_name: str) -> dict:
    """Read the actual .h and .c source files compiled into algocare_dsa.exe."""
    if module_name not in SOURCE_MODULES:
        raise KeyError(f"Unknown DSA source module: {module_name}")
    header_rel, c_rel = SOURCE_MODULES[module_name]
    header_path = C_ENGINE_DIR / header_rel
    c_path = C_ENGINE_DIR / c_rel
    return {
        'module': module_name,
        'header_file': f"backend/c_engine/{header_rel}",
        'source_file': f"backend/c_engine/{c_rel}",
        'header_code': header_path.read_text(encoding='utf-8'),
        'source_code': c_path.read_text(encoding='utf-8'),
    }
