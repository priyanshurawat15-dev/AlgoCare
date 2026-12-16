import React, { useState, useEffect, useCallback } from 'react';
import {
  Cpu,
  Code2,
  Play,
  RefreshCw,
  Plus,
  ArrowRight,
  Terminal,
  Layers,
  AlertCircle,
} from 'lucide-react';
import { api } from '../../services/api';
import { useToast } from '../../context/ToastContext';
import { DsaAdvancedVisualizers } from './DsaAdvancedVisualizers';

type DsaModuleKey =
  | 'priority_queue'
  | 'queue'
  | 'linked_list'
  | 'stack'
  | 'hash_table'
  | 'search'
  | 'sort'
  | 'graph';

interface HeapItem {
  id: number;
  case_code: string;
  patient_name: string;
  triage_priority: 'Critical' | 'High' | 'Medium' | 'Low';
  status_rank: number;
  priority_weight: number;
  arrived_epoch: number;
  status?: string;
}

interface PriorityQueueResult {
  ok: boolean;
  algorithm: string;
  heap_array: HeapItem[];
  ordered: HeapItem[];
  extracted_first: HeapItem | null;
  metrics: {
    input_size: number;
    comparisons: number;
    swaps: number;
  };
  trace: string[];
}

interface QueueItem {
  id: number;
  appointment_number: string;
  patient_name: string;
  doctor_name: string;
  department: string;
  appointment_date: string;
  time_slot: string;
  status: string;
  created_at: string;
}

interface FifoQueueResult {
  ok: boolean;
  algorithm: string;
  queue: QueueItem[];
  front: QueueItem | null;
  rear: QueueItem | null;
  dequeued: QueueItem | null;
  metrics: {
    input_size: number;
    remaining_size: number;
  };
  trace: string[];
}

interface SourcePayload {
  module: string;
  header_file: string;
  source_file: string;
  header_code: string;
  source_code: string;
}

interface LinkedListItem {
  id: number;
  record_type: string;
  diagnosis: string;
  doctor_name: string;
  created_at: string;
  created_epoch: number;
}

interface LinkedListResult {
  ok: boolean;
  algorithm: string;
  nodes: LinkedListItem[];
  head: LinkedListItem | null;
  metrics: { input_size: number; list_size: number };
  trace: string[];
}

interface StackItem {
  id: number;
  action_type: string;
  actor_name: string;
  details: string;
  created_at: string;
}

interface StackResult {
  ok: boolean;
  algorithm: string;
  stack: StackItem[];
  top: StackItem | null;
  popped: StackItem | null;
  metrics: { input_size: number; stack_size: number };
  trace: string[];
}

const PRIORITY_COLORS: Record<string, string> = {
  Critical: 'bg-rose-50 text-rose-800 border-rose-300',
  High: 'bg-amber-50 text-amber-800 border-amber-300',
  Medium: 'bg-sky-50 text-sky-800 border-sky-300',
  Low: 'bg-slate-50 text-slate-700 border-slate-300',
};

export const DSAConceptsView: React.FC = () => {
  const { error, success } = useToast();
  const [activeModule, setActiveModule] = useState<DsaModuleKey>('priority_queue');
  const [sourceTab, setSourceTab] = useState<'c' | 'h'>('c');
  const [sourceData, setSourceData] = useState<SourcePayload | null>(null);
  const [isLoading, setIsLoading] = useState<boolean>(false);

  // Min-Heap state
  const [pqItems, setPqItems] = useState<HeapItem[]>([]);
  const [pqResult, setPqResult] = useState<PriorityQueueResult | null>(null);
  const [newCaseName, setNewCaseName] = useState<string>('');
  const [newCasePriority, setNewCasePriority] = useState<'Critical' | 'High' | 'Medium' | 'Low'>('Critical');

  // FIFO Queue state
  const [fifoItems, setFifoItems] = useState<QueueItem[]>([]);
  const [fifoResult, setFifoResult] = useState<FifoQueueResult | null>(null);
  const [newAptPatient, setNewAptPatient] = useState<string>('');
  const [newAptSlot, setNewAptSlot] = useState<string>('05:00 PM');

  // Linked List state
  const [llItems, setLlItems] = useState<LinkedListItem[]>([]);
  const [llResult, setLlResult] = useState<LinkedListResult | null>(null);
  const [newDiagnosis, setNewDiagnosis] = useState<string>('');
  const [newRecordType, setNewRecordType] = useState<string>('Checkup');

  // Stack state
  const [stackItems, setStackItems] = useState<StackItem[]>([]);
  const [stackResult, setStackResult] = useState<StackResult | null>(null);
  const [newStackAction, setNewStackAction] = useState<string>('TRIAGED');
  const [newStackDetails, setNewStackDetails] = useState<string>('');
  const [advancedTrace, setAdvancedTrace] = useState<string[]>([]);

  const loadSource = useCallback(
    async (mod: DsaModuleKey) => {
      try {
        const res = await api.get<SourcePayload>(`/dsa/source/${mod}`);
        setSourceData(res);
      } catch (err: any) {
        error(err.message || 'Failed to load C source code');
      }
    },
    [error]
  );

  const loadLivePriorityQueue = useCallback(async () => {
    setIsLoading(true);
    try {
      const res = await api.get<PriorityQueueResult>('/dsa/priority-queue/live');
      setPqResult(res);
      setPqItems(res.ordered || []);
    } catch (err: any) {
      error(err.message || 'Failed to execute C Min-Heap');
    } finally {
      setIsLoading(false);
    }
  }, [error]);

  const loadLiveFifoQueue = useCallback(async () => {
    setIsLoading(true);
    try {
      const res = await api.get<FifoQueueResult>('/dsa/fifo-queue/live');
      setFifoResult(res);
      setFifoItems(res.queue || []);
    } catch (err: any) {
      error(err.message || 'Failed to execute C FIFO Queue');
    } finally {
      setIsLoading(false);
    }
  }, [error]);

  const loadLiveLinkedList = useCallback(async () => {
    setIsLoading(true);
    try {
      const res = await api.get<LinkedListResult>('/dsa/linked-list/live');
      setLlResult(res);
      setLlItems(res.nodes || []);
    } catch (err: any) {
      error(err.message || 'Failed to execute C Linked List');
    } finally {
      setIsLoading(false);
    }
  }, [error]);

  const loadLiveStack = useCallback(async () => {
    setIsLoading(true);
    try {
      const res = await api.get<StackResult>('/dsa/stack/live');
      setStackResult(res);
      // Reverse back to insertion order for pushing
      setStackItems([...(res.stack || [])].reverse());
    } catch (err: any) {
      error(err.message || 'Failed to execute C Stack');
    } finally {
      setIsLoading(false);
    }
  }, [error]);

  useEffect(() => {
    loadSource(activeModule);
    if (activeModule === 'priority_queue') {
      loadLivePriorityQueue();
    } else if (activeModule === 'queue') {
      loadLiveFifoQueue();
    } else if (activeModule === 'linked_list') {
      loadLiveLinkedList();
    } else if (activeModule === 'stack') {
      loadLiveStack();
    }
  }, [activeModule, loadSource, loadLivePriorityQueue, loadLiveFifoQueue, loadLiveLinkedList, loadLiveStack]);

  const handleSimulatePqInsert = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!newCaseName.trim()) {
      error('Enter a patient name to insert into the Min-Heap.');
      return;
    }
    const weightMap = { Critical: 1, High: 2, Medium: 3, Low: 4 };
    const nextItem: HeapItem = {
      id: 900 + pqItems.length + 1,
      case_code: `SIM-${String(pqItems.length + 1).padStart(3, '0')}`,
      patient_name: newCaseName.trim(),
      triage_priority: newCasePriority,
      status_rank: 1,
      priority_weight: weightMap[newCasePriority],
      arrived_epoch: Math.floor(Date.now() / 1000),
      status: 'Waiting',
    };
    const updated = [...pqItems, nextItem];
    setIsLoading(true);
    try {
      const res = await api.post<PriorityQueueResult>('/dsa/priority-queue/simulate', {
        items: updated,
        action: 'SORT_ALL',
      });
      setPqResult(res);
      setPqItems(updated);
      setNewCaseName('');
      success(`Inserted ${nextItem.case_code} (${newCasePriority}) via C Min-Heap.`);
    } catch (err: any) {
      error(err.message || 'C simulation failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handlePqExtractMin = async () => {
    if (pqItems.length === 0) {
      error('Heap is empty.');
      return;
    }
    setIsLoading(true);
    try {
      const res = await api.post<PriorityQueueResult>('/dsa/priority-queue/simulate', {
        items: pqItems,
        action: 'EXTRACT_ONE',
      });
      setPqResult(res);
      setPqItems(res.ordered || []);
      if (res.extracted_first) {
        success(`Extracted root: ${res.extracted_first.case_code} (${res.extracted_first.triage_priority})`);
      }
    } catch (err: any) {
      error(err.message || 'Extract-Min failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handleSimulateFifoEnqueue = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!newAptPatient.trim()) {
      error('Enter a patient name to enqueue.');
      return;
    }
    const nextApt: QueueItem = {
      id: 900 + fifoItems.length + 1,
      appointment_number: `APT-SIM-${String(fifoItems.length + 1).padStart(2, '0')}`,
      patient_name: newAptPatient.trim(),
      doctor_name: 'Dr. Amitav Ghosh',
      department: 'General Medicine',
      appointment_date: new Date().toISOString().slice(0, 10),
      time_slot: newAptSlot,
      status: 'Scheduled',
      created_at: new Date().toISOString().slice(0, 19).replace('T', ' '),
    };
    const updated = [...fifoItems, nextApt];
    setIsLoading(true);
    try {
      const res = await api.post<FifoQueueResult>('/dsa/fifo-queue/simulate', {
        items: updated,
        action: 'LIST_ALL',
      });
      setFifoResult(res);
      setFifoItems(res.queue || []);
      setNewAptPatient('');
      success(`Enqueued ${nextApt.appointment_number} at REAR via C FIFO Queue.`);
    } catch (err: any) {
      error(err.message || 'C FIFO enqueue failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handleFifoDequeue = async () => {
    if (fifoItems.length === 0) {
      error('FIFO Queue is empty.');
      return;
    }
    setIsLoading(true);
    try {
      const res = await api.post<FifoQueueResult>('/dsa/fifo-queue/simulate', {
        items: fifoItems,
        action: 'DEQUEUE_ONE',
      });
      setFifoResult(res);
      setFifoItems(res.queue || []);
      if (res.dequeued) {
        success(`Dequeued FRONT: ${res.dequeued.appointment_number} (${res.dequeued.patient_name})`);
      }
    } catch (err: any) {
      error(err.message || 'Dequeue failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handleSimulateLlInsert = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!newDiagnosis.trim()) {
      error('Enter a diagnosis to insert into the Linked List.');
      return;
    }
    const nextNode: LinkedListItem = {
      id: 900 + llItems.length + 1,
      record_type: newRecordType,
      diagnosis: newDiagnosis.trim(),
      doctor_name: 'Dr. Ananya Sen',
      created_at: new Date().toISOString().slice(0, 19).replace('T', ' '),
      created_epoch: Math.floor(Date.now() / 1000),
    };
    const updated = [...llItems, nextNode];
    setIsLoading(true);
    try {
      const res = await api.post<LinkedListResult>('/dsa/linked-list/simulate', {
        items: updated,
        action: 'LIST_ALL',
      });
      setLlResult(res);
      setLlItems(res.nodes || []);
      setNewDiagnosis('');
      success(`Inserted node #${nextNode.id} chronologically via C Linked List.`);
    } catch (err: any) {
      error(err.message || 'Linked List insert failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handleLlDelete = async (targetId: number) => {
    setIsLoading(true);
    try {
      const res = await api.post<LinkedListResult>('/dsa/linked-list/simulate', {
        items: llItems,
        action: 'DELETE_ID',
        target_id: targetId,
      });
      setLlResult(res);
      setLlItems(res.nodes || []);
      success(`Deleted node #${targetId} via C Linked List.`);
    } catch (err: any) {
      error(err.message || 'Linked List delete failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handleSimulateStackPush = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!newStackDetails.trim()) {
      error('Enter operation details to push onto Stack.');
      return;
    }
    const nextOp: StackItem = {
      id: 900 + stackItems.length + 1,
      action_type: newStackAction,
      actor_name: 'Hospital Staff',
      details: newStackDetails.trim(),
      created_at: new Date().toISOString().slice(0, 19).replace('T', ' '),
    };
    const updated = [...stackItems, nextOp];
    setIsLoading(true);
    try {
      const res = await api.post<StackResult>('/dsa/stack/simulate', {
        items: updated,
        action: 'LIST_ALL',
      });
      setStackResult(res);
      setStackItems(updated);
      setNewStackDetails('');
      success(`Pushed #${nextOp.id} [${nextOp.action_type}] onto C Stack.`);
    } catch (err: any) {
      error(err.message || 'Stack push failed');
    } finally {
      setIsLoading(false);
    }
  };

  const handleStackPop = async () => {
    if (stackItems.length === 0) {
      error('Stack is empty.');
      return;
    }
    setIsLoading(true);
    try {
      const res = await api.post<StackResult>('/dsa/stack/simulate', {
        items: stackItems,
        action: 'POP_ONE',
      });
      setStackResult(res);
      setStackItems([...(res.stack || [])].reverse());
      if (res.popped) {
        success(`Popped TOP: #${res.popped.id} [${res.popped.action_type}]`);
      }
    } catch (err: any) {
      error(err.message || 'Stack pop failed');
    } finally {
      setIsLoading(false);
    }
  };

  return (
    <div className="space-y-6">
      {/* Academic Architecture Header */}
      <div className="bg-white rounded-xl border border-slate-200 p-5">
        <div className="flex flex-col md:flex-row md:items-center md:justify-between gap-4">
          <div>
            <div className="flex items-center gap-2">
              <Cpu className="w-5 h-5 text-indigo-600" />
              <h2 className="text-lg font-bold text-slate-900">
                Data Structures &amp; Algorithms in C — Live Execution Lab
              </h2>
            </div>
            <p className="text-sm text-slate-600 mt-1">
              Every operation below invokes the compiled C11 binary{' '}
              <code className="px-1.5 py-0.5 bg-slate-100 rounded text-xs font-mono text-slate-800">
                algocare_dsa.exe
              </code>{' '}
              from Flask via <code className="text-xs font-mono">stdin/stdout</code> JSON. In-memory C structures
              are rebuilt per request from live SQLite records.
            </p>
          </div>
          <div className="flex items-center gap-2 shrink-0">
            <span className="px-2.5 py-1 rounded-md text-xs font-semibold bg-emerald-50 text-emerald-700 border border-emerald-200">
              GCC C11 Subprocess
            </span>
            <span className="px-2.5 py-1 rounded-md text-xs font-semibold bg-indigo-50 text-indigo-700 border border-indigo-200">
              All 8 C11 Modules Active
            </span>
          </div>
        </div>

        {/* Compact 8-Concept Quick Summary Strip */}
        <div className="mt-4 pt-3 border-t border-slate-100 grid grid-cols-2 sm:grid-cols-4 gap-2 text-[11px]">
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">Min-Heap PQ</span> • <span className="font-mono text-indigo-700">O(log n)</span>
            <div className="text-slate-500">Emergency Triage</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">FIFO Queue</span> • <span className="font-mono text-emerald-700">O(1)</span>
            <div className="text-slate-500">OPD Appointments</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">Linked List</span> • <span className="font-mono text-amber-700">O(n)</span>
            <div className="text-slate-500">Medical History</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">LIFO Stack</span> • <span className="font-mono text-emerald-700">O(1)</span>
            <div className="text-slate-500">Activity Audit</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">Hash Table</span> • <span className="font-mono text-emerald-700">O(1) avg</span>
            <div className="text-slate-500">Patient ID Lookup</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">Linear / Binary</span> • <span className="font-mono text-indigo-700">O(n) / O(log n)</span>
            <div className="text-slate-500">Patient &amp; Doctor Search</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">Bubble/Sel/Ins</span> • <span className="font-mono text-amber-700">O(n²)</span>
            <div className="text-slate-500">Patient Sorting</div>
          </div>
          <div className="p-2 rounded bg-slate-50 border border-slate-200">
            <span className="font-bold text-slate-800">Graph + Dijkstra</span> • <span className="font-mono text-indigo-700">O(V²)</span>
            <div className="text-slate-500">EMS Shortest Path</div>
          </div>
        </div>

        {/* Module Tabs */}
        <div className="flex flex-wrap gap-2 mt-4 pt-4 border-t border-slate-100">
          <button
            onClick={() => setActiveModule('priority_queue')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'priority_queue'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            1. Min-Heap Priority Queue (Emergency Triage)
          </button>
          <button
            onClick={() => setActiveModule('queue')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'queue'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            2. FIFO Queue (OPD Appointments)
          </button>
          <button
            onClick={() => setActiveModule('linked_list')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'linked_list'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            3. Singly Linked List (Medical History)
          </button>
          <button
            onClick={() => setActiveModule('stack')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'stack'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            4. LIFO Stack (Activity History)
          </button>
          <button
            onClick={() => setActiveModule('hash_table')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'hash_table'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            5. Hash Table (Patient Lookup)
          </button>
          <button
            onClick={() => setActiveModule('search')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'search'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            6. Linear &amp; Binary Search
          </button>
          <button
            onClick={() => setActiveModule('sort')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'sort'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            7. Sorting Algorithms
          </button>
          <button
            onClick={() => setActiveModule('graph')}
            className={`px-3.5 py-2 rounded-lg text-sm font-medium border transition-colors cursor-pointer ${
              activeModule === 'graph'
                ? 'bg-indigo-600 text-white border-indigo-600'
                : 'bg-white text-slate-700 border-slate-200 hover:bg-slate-50'
            }`}
          >
            8. Graph + Dijkstra (EMS Route)
          </button>
        </div>
      </div>

      {/* Explanation + Complexity Grid */}
      {activeModule === 'priority_queue' && (
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-3">
            <h3 className="text-base font-bold text-slate-900">
              Why Min-Heap Priority Queue for Emergency Triage?
            </h3>
            <p className="text-sm text-slate-600 leading-relaxed">
              In an emergency department, patients cannot be treated in simple First-In-First-Out order. A
              <strong> Critical</strong> patient (weight = 1) arriving later must immediately precede a{' '}
              <strong>Low</strong> priority patient (weight = 4) who arrived earlier. A binary{' '}
              <strong>Min-Heap</strong> stores the highest-urgency case at <code className="text-xs font-mono">heap[0]</code>.
            </p>
            <div className="bg-slate-50 border border-slate-200 rounded-lg p-3 text-xs text-slate-700 space-y-1">
              <p className="font-semibold text-slate-900">Composite Comparison Key in C (pq_compare):</p>
              <p>
                1. <strong>Status Rank</strong> (Waiting=1 &lt; Assigned=2 &lt; Under Treatment=3 &lt; Transferred=4 &lt; Resolved=5)
              </p>
              <p>
                2. <strong>Priority Weight</strong> (Critical=1 &lt; High=2 &lt; Medium=3 &lt; Low=4)
              </p>
              <p>
                3. <strong>Arrival Epoch</strong> (earlier arrival wins tie-break, preserving FIFO within same severity)
              </p>
            </div>
          </div>

          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-3">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr>
                  <td className="py-2 font-medium text-slate-700">pq_insert (Sift-Up)</td>
                  <td className="py-2 text-right font-mono font-semibold text-indigo-700">O(log n)</td>
                </tr>
                <tr>
                  <td className="py-2 font-medium text-slate-700">pq_extract_min (Sift-Down)</td>
                  <td className="py-2 text-right font-mono font-semibold text-indigo-700">O(log n)</td>
                </tr>
                <tr>
                  <td className="py-2 font-medium text-slate-700">pq_peek (Root)</td>
                  <td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td>
                </tr>
                <tr>
                  <td className="py-2 font-medium text-slate-700">Space (Dynamic Array)</td>
                  <td className="py-2 text-right font-mono font-semibold text-slate-700">O(n)</td>
                </tr>
              </tbody>
            </table>
          </div>
        </div>
      )}
      {activeModule === 'queue' && (
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-3">
            <h3 className="text-base font-bold text-slate-900">
              Why Linked FIFO Queue for OPD Appointments?
            </h3>
            <p className="text-sm text-slate-600 leading-relaxed">
              Regular Outpatient Department (OPD) consultations follow strict fairness:{' '}
              <strong>First-In, First-Out (FIFO)</strong>. Unlike emergency triage, no patient jumps ahead of
              another. Using a singly linked list with <code className="text-xs font-mono">front</code> and{' '}
              <code className="text-xs font-mono">rear</code> pointers allows constant-time{' '}
              <code className="text-xs font-mono">O(1)</code> enqueue and dequeue with zero array shifting.
            </p>
            <div className="bg-slate-50 border border-slate-200 rounded-lg p-3 text-xs text-slate-700 space-y-1">
              <p className="font-semibold text-slate-900">Ordering Rule in AlgoCare:</p>
              <p>
                Active <code className="font-mono">Scheduled</code> / <code className="font-mono">Confirmed</code>{' '}
                appointments are enqueued in SQLite <code className="font-mono">(created_at ASC, id ASC)</code> arrival order.
              </p>
            </div>
          </div>

          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-3">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr>
                  <td className="py-2 font-medium text-slate-700">queue_enqueue (at rear)</td>
                  <td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td>
                </tr>
                <tr>
                  <td className="py-2 font-medium text-slate-700">queue_dequeue (from front)</td>
                  <td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td>
                </tr>
                <tr>
                  <td className="py-2 font-medium text-slate-700">queue_peek (front)</td>
                  <td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td>
                </tr>
                <tr>
                  <td className="py-2 font-medium text-slate-700">Space (Linked Nodes)</td>
                  <td className="py-2 text-right font-mono font-semibold text-slate-700">O(n)</td>
                </tr>
              </tbody>
            </table>
          </div>
        </div>
      )}
      {activeModule === 'linked_list' && (
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-3">
            <h3 className="text-base font-bold text-slate-900">
              Why Singly Linked List for Patient Medical History?
            </h3>
            <p className="text-sm text-slate-600 leading-relaxed">
              A patient&apos;s clinical history grows dynamically over time. Using a{' '}
              <strong>Singly Linked List</strong> (<code className="text-xs font-mono">MedicalListNode*</code>{' '}
              allocated via <code className="text-xs font-mono">malloc</code>), nodes are inserted in chronological
              order without shifting contiguous array elements, and each node points to the next encounter.
            </p>
          </div>
          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-3">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr><td className="py-2 font-medium text-slate-700">Chronological Insert</td><td className="py-2 text-right font-mono font-semibold text-amber-700">O(n)</td></tr>
                <tr><td className="py-2 font-medium text-slate-700">Insert at Head</td><td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td></tr>
                <tr><td className="py-2 font-medium text-slate-700">Traversal / Delete</td><td className="py-2 text-right font-mono font-semibold text-amber-700">O(n)</td></tr>
                <tr><td className="py-2 font-medium text-slate-700">Space (n nodes)</td><td className="py-2 text-right font-mono font-semibold text-slate-700">O(n)</td></tr>
              </tbody>
            </table>
          </div>
        </div>
      )}
      {activeModule === 'stack' && (
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-3">
            <h3 className="text-base font-bold text-slate-900">
              Why LIFO Stack for Recent Hospital Activity?
            </h3>
            <p className="text-sm text-slate-600 leading-relaxed">
              Hospital audit trails and recent action feeds require showing the <strong>most recent operation first</strong>.
              A <strong>Last-In, First-Out (LIFO) Stack</strong> pushes each new event onto{' '}
              <code className="text-xs font-mono">top</code> in <code className="text-xs font-mono">O(1)</code> time so
              the latest triage or dispatch action is always immediately accessible via <code className="text-xs font-mono">peek/pop</code>.
            </p>
          </div>
          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-3">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr><td className="py-2 font-medium text-slate-700">stack_push (at top)</td><td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td></tr>
                <tr><td className="py-2 font-medium text-slate-700">stack_pop (from top)</td><td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td></tr>
                <tr><td className="py-2 font-medium text-slate-700">stack_peek (top)</td><td className="py-2 text-right font-mono font-semibold text-emerald-700">O(1)</td></tr>
                <tr><td className="py-2 font-medium text-slate-700">Space (Linked Nodes)</td><td className="py-2 text-right font-mono font-semibold text-slate-700">O(n)</td></tr>
              </tbody>
            </table>
          </div>
        </div>
      )}

      {/* Interactive Visualizer + Execution Controls */}
      {activeModule === 'priority_queue' && (
        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-5">
          <div className="flex flex-col md:flex-row md:items-center md:justify-between gap-3">
            <div>
              <h3 className="text-base font-bold text-slate-900 flex items-center gap-2">
                <Layers className="w-4 h-4 text-indigo-600" />
                Interactive C Min-Heap Visualizer
              </h3>
              <p className="text-xs text-slate-500">
                Insert a simulated case or extract the highest-urgency root using{' '}
                <code className="font-mono">priority_queue.c</code>.
              </p>
            </div>
            <div className="flex flex-wrap items-center gap-2">
              <button
                onClick={loadLivePriorityQueue}
                disabled={isLoading}
                className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-medium border border-slate-200 text-slate-700 hover:bg-slate-50 cursor-pointer"
              >
                <RefreshCw className={`w-3.5 h-3.5 ${isLoading ? 'animate-spin' : ''}`} />
                Reload SQLite Cases
              </button>
              <button
                onClick={handlePqExtractMin}
                disabled={isLoading || pqItems.length === 0}
                className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-semibold bg-rose-600 text-white hover:bg-rose-700 disabled:opacity-50 cursor-pointer"
              >
                <Play className="w-3.5 h-3.5" />
                Extract-Min (Treat Top Case)
              </button>
            </div>
          </div>

          {/* Insert Form */}
          <form onSubmit={handleSimulatePqInsert} className="flex flex-wrap items-end gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
            <div className="flex-1 min-w-[200px]">
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">
                Simulated Patient Name
              </label>
              <input
                type="text"
                value={newCaseName}
                onChange={(e) => setNewCaseName(e.target.value)}
                placeholder="e.g., Arjun Verma"
                className="w-full px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg"
              />
            </div>
            <div>
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">
                Triage Priority
              </label>
              <select
                value={newCasePriority}
                onChange={(e) => setNewCasePriority(e.target.value as any)}
                className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg"
              >
                <option value="Critical">Critical (Weight 1)</option>
                <option value="High">High (Weight 2)</option>
                <option value="Medium">Medium (Weight 3)</option>
                <option value="Low">Low (Weight 4)</option>
              </select>
            </div>
            <button
              type="submit"
              disabled={isLoading}
              className="inline-flex items-center gap-1.5 px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer"
            >
              <Plus className="w-4 h-4" />
              Heap Insert
            </button>
          </form>

          {/* Metrics Bar */}
          {pqResult && (
            <div className="grid grid-cols-3 gap-3 text-center">
              <div className="p-2.5 rounded-lg bg-slate-50 border border-slate-200">
                <div className="text-[11px] text-slate-500 uppercase font-semibold">Heap Size</div>
                <div className="text-lg font-bold text-slate-900 font-mono">{pqResult.heap_array.length}</div>
              </div>
              <div className="p-2.5 rounded-lg bg-slate-50 border border-slate-200">
                <div className="text-[11px] text-slate-500 uppercase font-semibold">C Comparisons</div>
                <div className="text-lg font-bold text-indigo-700 font-mono">{pqResult.metrics.comparisons}</div>
              </div>
              <div className="p-2.5 rounded-lg bg-slate-50 border border-slate-200">
                <div className="text-[11px] text-slate-500 uppercase font-semibold">C Heap Swaps</div>
                <div className="text-lg font-bold text-amber-700 font-mono">{pqResult.metrics.swaps}</div>
              </div>
            </div>
          )}

          {/* Internal Heap Array Representation */}
          <div>
            <h4 className="text-xs font-bold text-slate-700 uppercase tracking-wider mb-2">
              Internal C Min-Heap Array (Parent = (i-1)/2, Left = 2i+1, Right = 2i+2)
            </h4>
            {pqResult && pqResult.heap_array.length > 0 ? (
              <div className="grid grid-cols-1 sm:grid-cols-2 lg:grid-cols-3 gap-2.5">
                {pqResult.heap_array.map((item, idx) => (
                  <div
                    key={`${item.case_code}-${idx}`}
                    className={`p-3 rounded-lg border ${PRIORITY_COLORS[item.triage_priority] || 'bg-slate-50 border-slate-200'}`}
                  >
                    <div className="flex items-center justify-between text-xs font-mono mb-1">
                      <span className="font-bold">heap[{idx}] {idx === 0 ? '★ ROOT' : ''}</span>
                      <span>w={item.priority_weight} | sr={item.status_rank}</span>
                    </div>
                    <div className="text-sm font-bold">{item.case_code} — {item.patient_name}</div>
                    <div className="text-[11px] opacity-80 mt-0.5">
                      Priority: {item.triage_priority} | Parent: {idx === 0 ? 'None' : `heap[${Math.floor((idx - 1) / 2)}]`}
                    </div>
                  </div>
                ))}
              </div>
            ) : (
              <div className="text-sm text-slate-500 p-4 border border-dashed border-slate-300 rounded-lg text-center">
                Heap is empty. Click &quot;Reload SQLite Cases&quot; or insert a simulated case.
              </div>
            )}
          </div>
        </div>
      )}
      {activeModule === 'queue' && (
        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-5">
          <div className="flex flex-col md:flex-row md:items-center md:justify-between gap-3">
            <div>
              <h3 className="text-base font-bold text-slate-900 flex items-center gap-2">
                <Layers className="w-4 h-4 text-indigo-600" />
                Interactive C Linked FIFO Queue Visualizer
              </h3>
              <p className="text-xs text-slate-500">
                Enqueue at REAR or Dequeue from FRONT using <code className="font-mono">queue.c</code>.
              </p>
            </div>
            <div className="flex flex-wrap items-center gap-2">
              <button
                onClick={loadLiveFifoQueue}
                disabled={isLoading}
                className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-medium border border-slate-200 text-slate-700 hover:bg-slate-50 cursor-pointer"
              >
                <RefreshCw className={`w-3.5 h-3.5 ${isLoading ? 'animate-spin' : ''}`} />
                Reload SQLite Appointments
              </button>
              <button
                onClick={handleFifoDequeue}
                disabled={isLoading || fifoItems.length === 0}
                className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-semibold bg-indigo-600 text-white hover:bg-indigo-700 disabled:opacity-50 cursor-pointer"
              >
                <Play className="w-3.5 h-3.5" />
                Dequeue Front (Call Next)
              </button>
            </div>
          </div>

          <form onSubmit={handleSimulateFifoEnqueue} className="flex flex-wrap items-end gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
            <div className="flex-1 min-w-[200px]">
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">
                Patient Name
              </label>
              <input
                type="text"
                value={newAptPatient}
                onChange={(e) => setNewAptPatient(e.target.value)}
                placeholder="e.g., Neha Kulkarni"
                className="w-full px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg"
              />
            </div>
            <div>
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">
                Time Slot
              </label>
              <input
                type="text"
                value={newAptSlot}
                onChange={(e) => setNewAptSlot(e.target.value)}
                className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg w-32"
              />
            </div>
            <button
              type="submit"
              disabled={isLoading}
              className="inline-flex items-center gap-1.5 px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer"
            >
              <Plus className="w-4 h-4" />
              Enqueue Rear
            </button>
          </form>

          {/* Linked List FIFO Chain */}
          <div>
            <h4 className="text-xs font-bold text-slate-700 uppercase tracking-wider mb-2">
              Linked FIFO Chain (FRONT → ... → REAR → NULL)
            </h4>
            {fifoResult && fifoResult.queue.length > 0 ? (
              <div className="flex flex-wrap items-center gap-2">
                {fifoResult.queue.map((apt, idx) => (
                  <React.Fragment key={`${apt.appointment_number}-${idx}`}>
                    <div className="p-3 rounded-lg border border-slate-200 bg-slate-50 min-w-[190px]">
                      <div className="flex items-center justify-between text-[11px] font-mono text-indigo-700 font-bold">
                        <span>{idx === 0 ? 'FRONT' : idx === fifoResult.queue.length - 1 ? 'REAR' : `NODE #${idx}`}</span>
                        <span>{apt.time_slot}</span>
                      </div>
                      <div className="text-sm font-bold text-slate-900 mt-0.5">{apt.appointment_number}</div>
                      <div className="text-xs text-slate-700">{apt.patient_name}</div>
                      <div className="text-[11px] text-slate-500">{apt.doctor_name}</div>
                    </div>
                    {idx < fifoResult.queue.length - 1 && (
                      <ArrowRight className="w-4 h-4 text-slate-400 shrink-0" />
                    )}
                  </React.Fragment>
                ))}
                <span className="px-2 py-1 text-xs font-mono text-slate-500 bg-slate-100 rounded">NULL</span>
              </div>
            ) : (
              <div className="text-sm text-slate-500 p-4 border border-dashed border-slate-300 rounded-lg text-center">
                Queue is empty. Click &quot;Reload SQLite Appointments&quot; or enqueue a patient.
              </div>
            )}
          </div>
        </div>
      )}

      {activeModule === 'linked_list' && (
        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-5">
          <div className="flex flex-col md:flex-row md:items-center md:justify-between gap-3">
            <div>
              <h3 className="text-base font-bold text-slate-900 flex items-center gap-2">
                <Layers className="w-4 h-4 text-indigo-600" />
                Interactive C Singly Linked List Visualizer
              </h3>
              <p className="text-xs text-slate-500">
                Chronological traversal (<code className="font-mono">HEAD -&gt; ... -&gt; NULL</code>) using <code className="font-mono">linked_list.c</code>.
              </p>
            </div>
            <button
              onClick={loadLiveLinkedList}
              disabled={isLoading}
              className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-medium border border-slate-200 text-slate-700 hover:bg-slate-50 cursor-pointer"
            >
              <RefreshCw className={`w-3.5 h-3.5 ${isLoading ? 'animate-spin' : ''}`} />
              Reload SQLite Medical Records
            </button>
          </div>

          <form onSubmit={handleSimulateLlInsert} className="flex flex-wrap items-end gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
            <div className="flex-1 min-w-[200px]">
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">Diagnosis / Note</label>
              <input
                type="text"
                value={newDiagnosis}
                onChange={(e) => setNewDiagnosis(e.target.value)}
                placeholder="e.g., Post-Op Followup"
                className="w-full px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg"
              />
            </div>
            <div>
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">Record Type</label>
              <select
                value={newRecordType}
                onChange={(e) => setNewRecordType(e.target.value)}
                className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg"
              >
                <option value="Checkup">Checkup</option>
                <option value="Emergency">Emergency</option>
                <option value="Lab Report">Lab Report</option>
              </select>
            </div>
            <button type="submit" disabled={isLoading} className="inline-flex items-center gap-1.5 px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer">
              <Plus className="w-4 h-4" /> Insert Node
            </button>
          </form>

          <div className="flex flex-wrap items-center gap-2">
            {llResult && llResult.nodes.length > 0 ? (
              <>
                {llResult.nodes.map((node, idx) => (
                  <React.Fragment key={`${node.id}-${idx}`}>
                    <div className="p-3 rounded-lg border border-slate-200 bg-slate-50 min-w-[200px]">
                      <div className="flex items-center justify-between text-[11px] font-mono text-indigo-700 font-bold">
                        <span>{idx === 0 ? 'HEAD' : `NODE #${idx}`} (id={node.id})</span>
                        <button onClick={() => handleLlDelete(node.id)} className="text-rose-600 hover:underline cursor-pointer">del</button>
                      </div>
                      <div className="text-sm font-bold text-slate-900 mt-0.5">{node.diagnosis}</div>
                      <div className="text-xs text-slate-600">{node.record_type} • {node.doctor_name}</div>
                    </div>
                    <ArrowRight className="w-4 h-4 text-slate-400 shrink-0" />
                  </React.Fragment>
                ))}
                <span className="px-2 py-1 text-xs font-mono text-slate-500 bg-slate-100 rounded">NULL</span>
              </>
            ) : (
              <div className="text-sm text-slate-500 p-4 border border-dashed border-slate-300 rounded-lg w-full text-center">Linked List is empty.</div>
            )}
          </div>
        </div>
      )}

      {activeModule === 'stack' && (
        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-5">
          <div className="flex flex-col md:flex-row md:items-center md:justify-between gap-3">
            <div>
              <h3 className="text-base font-bold text-slate-900 flex items-center gap-2">
                <Layers className="w-4 h-4 text-indigo-600" />
                Interactive C LIFO Stack Visualizer
              </h3>
              <p className="text-xs text-slate-500">Push or Pop recent hospital activity using <code className="font-mono">stack.c</code>.</p>
            </div>
            <div className="flex flex-wrap gap-2">
              <button onClick={loadLiveStack} disabled={isLoading} className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-medium border border-slate-200 text-slate-700 hover:bg-slate-50 cursor-pointer">
                <RefreshCw className={`w-3.5 h-3.5 ${isLoading ? 'animate-spin' : ''}`} /> Reload SQLite Logs
              </button>
              <button onClick={handleStackPop} disabled={isLoading || stackItems.length === 0} className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-semibold bg-rose-600 text-white hover:bg-rose-700 disabled:opacity-50 cursor-pointer">
                <Play className="w-3.5 h-3.5" /> Pop Top
              </button>
            </div>
          </div>

          <form onSubmit={handleSimulateStackPush} className="flex flex-wrap items-end gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
            <div>
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">Action Type</label>
              <select value={newStackAction} onChange={(e) => setNewStackAction(e.target.value)} className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg">
                <option value="TRIAGED">TRIAGED</option>
                <option value="BED_ALLOCATED">BED_ALLOCATED</option>
                <option value="DISPATCHED">DISPATCHED</option>
              </select>
            </div>
            <div className="flex-1 min-w-[200px]">
              <label className="block text-[11px] font-semibold text-slate-600 uppercase mb-1">Details</label>
              <input type="text" value={newStackDetails} onChange={(e) => setNewStackDetails(e.target.value)} placeholder="e.g., Assigned ICU-02 to EMG-2026-002" className="w-full px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg" />
            </div>
            <button type="submit" disabled={isLoading} className="inline-flex items-center gap-1.5 px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer">
              <Plus className="w-4 h-4" /> Push Top
            </button>
          </form>

          <div className="space-y-2 max-h-72 overflow-y-auto">
            {stackResult && stackResult.stack.length > 0 ? (
              stackResult.stack.map((item, idx) => (
                <div key={`${item.id}-${idx}`} className={`p-3 rounded-lg border flex items-center justify-between ${idx === 0 ? 'bg-indigo-50 border-indigo-300' : 'bg-slate-50 border-slate-200'}`}>
                  <div>
                    <div className="text-xs font-mono font-bold text-indigo-700">
                      {idx === 0 ? '★ TOP OF STACK' : `DEPTH ${idx}`} • [{item.action_type}]
                    </div>
                    <div className="text-sm text-slate-900 font-medium">{item.details}</div>
                    <div className="text-[11px] text-slate-500">By {item.actor_name}</div>
                  </div>
                  <span className="text-xs font-mono text-slate-400">#{item.id}</span>
                </div>
              ))
            ) : (
              <div className="text-sm text-slate-500 p-4 border border-dashed border-slate-300 rounded-lg text-center">Stack is empty.</div>
            )}
          </div>
        </div>
      )}

      {(activeModule === 'hash_table' ||
        activeModule === 'search' ||
        activeModule === 'sort' ||
        activeModule === 'graph') && (
        <DsaAdvancedVisualizers
          activeModule={activeModule}
          onTraceUpdate={setAdvancedTrace}
        />
      )}

      {/* Step-by-Step C Execution Trace & Actual C Source Code */}
      <div className="grid grid-cols-1 lg:grid-cols-2 gap-6">
        <div className="bg-white rounded-xl border border-slate-200 p-5 flex flex-col">
          <div className="flex items-center gap-2 mb-3">
            <Terminal className="w-4 h-4 text-indigo-600" />
            <h3 className="text-base font-bold text-slate-900">Step-by-Step C Execution Trace</h3>
          </div>
          <div className="bg-slate-900 text-slate-100 rounded-lg p-3.5 font-mono text-xs space-y-1.5 max-h-96 overflow-y-auto flex-1">
            {(activeModule === 'priority_queue'
              ? pqResult?.trace
              : activeModule === 'queue'
              ? fifoResult?.trace
              : activeModule === 'linked_list'
              ? llResult?.trace
              : activeModule === 'stack'
              ? stackResult?.trace
              : advancedTrace)?.map((step, i) => (
              <div key={i} className="flex gap-2">
                <span className="text-slate-500 select-none">{String(i + 1).padStart(2, '0')}.</span>
                <span className="text-emerald-300">{step}</span>
              </div>
            )) || (
              <div className="text-slate-400 flex items-center gap-2">
                <AlertCircle className="w-4 h-4" />
                No trace available yet.
              </div>
            )}
          </div>
        </div>

        <div className="bg-white rounded-xl border border-slate-200 p-5 flex flex-col">
          <div className="flex items-center justify-between gap-2 mb-3">
            <div className="flex items-center gap-2">
              <Code2 className="w-4 h-4 text-indigo-600" />
              <h3 className="text-base font-bold text-slate-900">Actual Compiled C Source</h3>
            </div>
            <div className="flex gap-1">
              <button
                onClick={() => setSourceTab('c')}
                className={`px-2.5 py-1 rounded text-xs font-mono cursor-pointer ${
                  sourceTab === 'c' ? 'bg-slate-900 text-white' : 'bg-slate-100 text-slate-700'
                }`}
              >
                .c
              </button>
              <button
                onClick={() => setSourceTab('h')}
                className={`px-2.5 py-1 rounded text-xs font-mono cursor-pointer ${
                  sourceTab === 'h' ? 'bg-slate-900 text-white' : 'bg-slate-100 text-slate-700'
                }`}
              >
                .h
              </button>
            </div>
          </div>
          {sourceData && (
            <div className="text-[11px] font-mono text-slate-500 mb-2">
              File: {sourceTab === 'c' ? sourceData.source_file : sourceData.header_file}
            </div>
          )}
          <pre className="bg-slate-900 text-slate-100 rounded-lg p-3.5 font-mono text-xs max-h-96 overflow-auto flex-1">
            <code>{sourceTab === 'c' ? sourceData?.source_code : sourceData?.header_code}</code>
          </pre>
        </div>
      </div>
    </div>
  );
};
