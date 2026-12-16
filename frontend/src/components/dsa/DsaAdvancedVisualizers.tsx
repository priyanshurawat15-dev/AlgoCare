import React, { useState, useEffect, useCallback } from 'react';
import { Search, ArrowUpDown, Hash, Route, Play, RefreshCw, Plus } from 'lucide-react';
import { api } from '../../services/api';
import { useToast } from '../../context/ToastContext';

interface PatientItem {
  id: number;
  patient_id: string;
  full_name: string;
  age: number;
  phone: string;
  current_status: string;
}

interface HashBucket {
  index: number;
  chain: { raw_hash: number; patient: PatientItem }[];
}

export interface HashTableResult {
  ok: boolean;
  algorithm: string;
  table_size: number;
  buckets: HashBucket[];
  lookup: {
    query: string;
    found: boolean;
    bucket: number;
    probes: number;
    patient: PatientItem | null;
  };
  metrics: { count: number; collisions: number; load_factor: number };
  trace: string[];
}

export interface SearchResultPayload {
  ok: boolean;
  algorithm: string;
  matches: PatientItem[];
  metrics: { input_size: number; comparisons: number; matches: number };
  trace: string[];
}

export interface SortResultPayload {
  ok: boolean;
  algorithm: string;
  sorted: PatientItem[];
  metrics: { input_size: number; comparisons: number; swaps: number };
  trace: string[];
}

export interface DijkstraResultPayload {
  ok: boolean;
  algorithm: string;
  found: boolean;
  total_distance_km: number;
  path: { index: number; name: string }[];
  metrics: { vertices: number; edges: number; relaxed_edges: number; hops: number };
  trace: string[];
  graph: {
    nodes: { index: number; name: string; lat: number; lng: number }[];
    edges: { u: number; v: number; weight_km: number }[];
  };
}

interface Props {
  activeModule: 'hash_table' | 'search' | 'sort' | 'graph';
  onTraceUpdate: (trace: string[]) => void;
}

export const DsaAdvancedVisualizers: React.FC<Props> = ({ activeModule, onTraceUpdate }) => {
  const { error, success } = useToast();
  const [isLoading, setIsLoading] = useState(false);

  // Hash Table state
  const [htLookup, setHtLookup] = useState('MF-P-1003');
  const [htResult, setHtResult] = useState<HashTableResult | null>(null);
  const [customPatients, setCustomPatients] = useState<PatientItem[] | null>(null);
  const [newPid, setNewPid] = useState('MF-P-1012');
  const [newPName, setNewPName] = useState('');

  // Search state
  const [searchMode, setSearchMode] = useState<'LINEAR' | 'BINARY'>('BINARY');
  const [searchQuery, setSearchQuery] = useState('MF-P-1004');
  const [searchResult, setSearchResult] = useState<SearchResultPayload | null>(null);

  // Sort state
  const [sortAlgo, setSortAlgo] = useState<'BUBBLE' | 'SELECTION' | 'INSERTION'>('BUBBLE');
  const [sortField, setSortField] = useState<'age' | 'patient_id' | 'full_name'>('age');
  const [sortAsc, setSortAsc] = useState(true);
  const [sortResult, setSortResult] = useState<SortResultPayload | null>(null);

  // Dijkstra state
  const [srcNode, setSrcNode] = useState(0);
  const [dstNode, setDstNode] = useState(7);
  const [dijkstraResult, setDijkstraResult] = useState<DijkstraResultPayload | null>(null);

  const runHashTable = useCallback(
    async (itemsOverride?: PatientItem[] | null, queryOverride?: string) => {
      setIsLoading(true);
      try {
        const res = await api.post<HashTableResult>('/dsa/hash-table', {
          lookup_id: queryOverride !== undefined ? queryOverride : htLookup,
          items: itemsOverride !== undefined ? itemsOverride : customPatients,
        });
        setHtResult(res);
        onTraceUpdate(res.trace || []);
      } catch (err: any) {
        error(err.message || 'C Hash Table execution failed');
      } finally {
        setIsLoading(false);
      }
    },
    [htLookup, customPatients, onTraceUpdate, error]
  );

  const runSearch = useCallback(
    async (modeVal = searchMode, qVal = searchQuery) => {
      if (!qVal.trim()) return;
      setIsLoading(true);
      try {
        const res = await api.post<SearchResultPayload>('/dsa/search', {
          mode: modeVal,
          query: qVal.trim(),
        });
        setSearchResult(res);
        onTraceUpdate(res.trace || []);
      } catch (err: any) {
        error(err.message || 'C Search execution failed');
      } finally {
        setIsLoading(false);
      }
    },
    [searchMode, searchQuery, onTraceUpdate, error]
  );

  const runSort = useCallback(
    async (algoVal = sortAlgo, fieldVal = sortField, ascVal = sortAsc) => {
      setIsLoading(true);
      try {
        const res = await api.post<SortResultPayload>('/dsa/sort', {
          algorithm: algoVal,
          field: fieldVal,
          ascending: ascVal,
        });
        setSortResult(res);
        onTraceUpdate(res.trace || []);
      } catch (err: any) {
        error(err.message || 'C Sort execution failed');
      } finally {
        setIsLoading(false);
      }
    },
    [sortAlgo, sortField, sortAsc, onTraceUpdate, error]
  );

  const runDijkstra = useCallback(
    async (s = srcNode, d = dstNode) => {
      setIsLoading(true);
      try {
        const res = await api.post<DijkstraResultPayload>('/dsa/dijkstra', { src: s, dst: d });
        setDijkstraResult(res);
        onTraceUpdate(res.trace || []);
      } catch (err: any) {
        error(err.message || 'C Dijkstra execution failed');
      } finally {
        setIsLoading(false);
      }
    },
    [srcNode, dstNode, onTraceUpdate, error]
  );

  useEffect(() => {
    if (activeModule === 'hash_table') runHashTable(null, htLookup);
    if (activeModule === 'search') runSearch(searchMode, searchQuery);
    if (activeModule === 'sort') runSort(sortAlgo, sortField, sortAsc);
    if (activeModule === 'graph') runDijkstra(srcNode, dstNode);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [activeModule]);

  const handleAddCollisionPatient = async (e: React.FormEvent) => {
    e.preventDefault();
    if (!newPid.trim() || !newPName.trim()) {
      error('Enter both Patient ID and Name.');
      return;
    }
    const base: PatientItem[] =
      customPatients ||
      htResult?.buckets.flatMap((b) => b.chain.map((c) => c.patient)) ||
      [];
    const next: PatientItem = {
      id: 900 + base.length + 1,
      patient_id: newPid.trim(),
      full_name: newPName.trim(),
      age: 35,
      phone: '9876500000',
      current_status: 'Registered',
    };
    const updated = [...base, next];
    setCustomPatients(updated);
    setNewPName('');
    await runHashTable(updated, next.patient_id);
    success(`Inserted ${next.patient_id} into C Hash Table.`);
  };

  if (activeModule === 'hash_table') {
    return (
      <div className="space-y-6">
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-2">
            <h3 className="text-base font-bold text-slate-900">Why Hash Table (Separate Chaining) for Patient IDs?</h3>
            <p className="text-sm text-slate-600">
              Looking up a patient by exact ID (<code className="text-xs font-mono">MF-P-1003</code>) in a large hospital
              registry should not scan every record. Using <code className="text-xs font-mono">djb2</code> hashing modulo{' '}
              <code className="text-xs font-mono">11</code> buckets with linked-list separate chaining gives{' '}
              <strong>O(1)</strong> average-case lookup while gracefully handling hash collisions.
            </p>
          </div>
          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-2">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr><td className="py-1.5 text-slate-700">Insert / Search (Average)</td><td className="py-1.5 text-right font-mono font-semibold text-emerald-700">O(1)</td></tr>
                <tr><td className="py-1.5 text-slate-700">Worst Case (All Collide)</td><td className="py-1.5 text-right font-mono font-semibold text-rose-700">O(n)</td></tr>
                <tr><td className="py-1.5 text-slate-700">Space (Buckets + Chains)</td><td className="py-1.5 text-right font-mono font-semibold text-slate-700">O(n + m)</td></tr>
              </tbody>
            </table>
          </div>
        </div>

        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-4">
          <div className="flex flex-wrap items-center justify-between gap-3">
            <h3 className="text-base font-bold text-slate-900 flex items-center gap-2">
              <Hash className="w-4 h-4 text-indigo-600" />
              Separate Chaining Bucket Visualizer (m = 11)
            </h3>
            <button
              onClick={() => { setCustomPatients(null); runHashTable(null, htLookup); }}
              className="inline-flex items-center gap-1.5 px-3 py-1.5 rounded-lg text-xs font-medium border border-slate-200 hover:bg-slate-50 cursor-pointer"
            >
              <RefreshCw className={`w-3.5 h-3.5 ${isLoading ? 'animate-spin' : ''}`} /> Reset to SQLite Patients
            </button>
          </div>

          <div className="grid grid-cols-1 md:grid-cols-2 gap-3">
            <form onSubmit={(e) => { e.preventDefault(); runHashTable(); }} className="flex gap-2 p-3 bg-slate-50 rounded-lg border border-slate-200">
              <input
                type="text"
                value={htLookup}
                onChange={(e) => setHtLookup(e.target.value)}
                placeholder="Lookup ID (e.g. MF-P-1003)"
                className="flex-1 px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg font-mono"
              />
              <button type="submit" className="px-3.5 py-1.5 rounded-lg text-xs font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer">
                Hash Lookup
              </button>
            </form>

            <form onSubmit={handleAddCollisionPatient} className="flex gap-2 p-3 bg-slate-50 rounded-lg border border-slate-200">
              <input type="text" value={newPid} onChange={(e) => setNewPid(e.target.value)} placeholder="MF-P-1012" className="w-28 px-2.5 py-1.5 text-sm bg-white border border-slate-300 rounded-lg font-mono" />
              <input type="text" value={newPName} onChange={(e) => setNewPName(e.target.value)} placeholder="Custom Name" className="flex-1 px-2.5 py-1.5 text-sm bg-white border border-slate-300 rounded-lg" />
              <button type="submit" className="inline-flex items-center gap-1 px-3 py-1.5 rounded-lg text-xs font-semibold bg-slate-800 text-white cursor-pointer">
                <Plus className="w-3.5 h-3.5" /> Insert
              </button>
            </form>
          </div>

          {htResult && (
            <>
              <div className="grid grid-cols-4 gap-3 text-center">
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Keys (n)</div><div className="font-mono font-bold">{htResult.metrics.count}</div></div>
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Collisions</div><div className="font-mono font-bold text-amber-700">{htResult.metrics.collisions}</div></div>
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Load Factor</div><div className="font-mono font-bold">{htResult.metrics.load_factor.toFixed(2)}</div></div>
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Lookup</div><div className="font-mono font-bold text-indigo-700">{htResult.lookup.found ? `Bucket ${htResult.lookup.bucket} (${htResult.lookup.probes}p)` : 'Miss'}</div></div>
              </div>
              <div className="grid grid-cols-1 sm:grid-cols-2 gap-2">
                {htResult.buckets.map((b) => (
                  <div key={b.index} className={`p-2.5 rounded-lg border text-xs ${htResult.lookup.bucket === b.index ? 'border-indigo-400 bg-indigo-50/50' : 'border-slate-200 bg-slate-50'}`}>
                    <span className="font-mono font-bold text-slate-700">bucket[{b.index}]: </span>
                    {b.chain.length === 0 ? (
                      <span className="text-slate-400 font-mono">NULL</span>
                    ) : (
                      b.chain.map((c, idx) => (
                        <span key={c.patient.patient_id} className="inline-block mr-1.5 px-1.5 py-0.5 bg-white border border-slate-300 rounded font-mono">
                          {c.patient.patient_id} ({c.patient.full_name}){idx < b.chain.length - 1 ? ' →' : ''}
                        </span>
                      ))
                    )}
                  </div>
                ))}
              </div>
            </>
          )}
        </div>
      </div>
    );
  }

  if (activeModule === 'search') {
    return (
      <div className="space-y-6">
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-2">
            <h3 className="text-base font-bold text-slate-900">Linear Search vs. Binary Search in Patient Lookup</h3>
            <p className="text-sm text-slate-600">
              <strong>Linear Search</strong> scans unsorted records sequentially for partial name/phone matches (<em>O(n)</em>).
              <strong> Binary Search</strong> first ensures the <code className="text-xs font-mono">patient_id</code> array is sorted,
              then halves the search interval <code className="text-xs font-mono">[low, mid, high]</code> each step (<em>O(log n)</em>).
            </p>
          </div>
          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-2">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr><td className="py-1.5 text-slate-700">Linear Search (Unsorted)</td><td className="py-1.5 text-right font-mono font-semibold text-amber-700">O(n)</td></tr>
                <tr><td className="py-1.5 text-slate-700">Binary Search (Sorted ID)</td><td className="py-1.5 text-right font-mono font-semibold text-emerald-700">O(log n)</td></tr>
                <tr><td className="py-1.5 text-slate-700">Auxiliary Space</td><td className="py-1.5 text-right font-mono font-semibold text-slate-700">O(1)</td></tr>
              </tbody>
            </table>
          </div>
        </div>

        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-4">
          <h3 className="text-base font-bold text-slate-900 flex items-center gap-2">
            <Search className="w-4 h-4 text-indigo-600" /> Interactive C Search Runner
          </h3>
          <form onSubmit={(e) => { e.preventDefault(); runSearch(); }} className="flex flex-wrap gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
            <select
              value={searchMode}
              onChange={(e) => {
                const m = e.target.value as 'LINEAR' | 'BINARY';
                setSearchMode(m);
                setSearchQuery(m === 'BINARY' ? 'MF-P-1004' : 'Kavita');
              }}
              className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg"
            >
              <option value="BINARY">Binary Search (Exact patient_id)</option>
              <option value="LINEAR">Linear Search (Name / Phone / ID)</option>
            </select>
            <input
              type="text"
              value={searchQuery}
              onChange={(e) => setSearchQuery(e.target.value)}
              placeholder="Enter query..."
              className="flex-1 min-w-[200px] px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg font-mono"
            />
            <button type="submit" disabled={isLoading} className="inline-flex items-center gap-1.5 px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer">
              <Play className="w-3.5 h-3.5" /> Run C Search
            </button>
          </form>

          {searchResult && (
            <div className="space-y-3">
              <div className="text-xs font-mono text-slate-700">
                Comparisons: <strong>{searchResult.metrics.comparisons}</strong> / {searchResult.metrics.input_size} records • Matches: <strong>{searchResult.metrics.matches}</strong>
              </div>
              <div className="grid grid-cols-1 sm:grid-cols-2 gap-2">
                {searchResult.matches.map((p) => (
                  <div key={p.patient_id} className="p-3 rounded-lg border border-emerald-200 bg-emerald-50/50 text-xs">
                    <div className="font-mono font-bold text-emerald-800">{p.patient_id}</div>
                    <div className="text-sm font-bold text-slate-900">{p.full_name}</div>
                    <div className="text-slate-600">Age {p.age} • {p.phone}</div>
                  </div>
                ))}
                {searchResult.matches.length === 0 && (
                  <div className="text-sm text-slate-500 p-3 border border-dashed border-slate-300 rounded-lg">No matching patient found.</div>
                )}
              </div>
            </div>
          )}
        </div>
      </div>
    );
  }

  if (activeModule === 'sort') {
    return (
      <div className="space-y-6">
        <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
          <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-2">
            <h3 className="text-base font-bold text-slate-900">Sorting Patient Records in C (Bubble, Selection, Insertion)</h3>
            <p className="text-sm text-slate-600">
              Compare how <strong>Bubble Sort</strong> (adjacent swaps with early exit), <strong>Selection Sort</strong> (minimum swaps),
              and <strong>Insertion Sort</strong> (efficient on nearly-sorted data) behave on the same SQLite patient dataset.
            </p>
          </div>
          <div className="bg-white rounded-xl border border-slate-200 p-5">
            <h3 className="text-base font-bold text-slate-900 mb-2">Time &amp; Space Complexity</h3>
            <table className="w-full text-xs">
              <tbody className="divide-y divide-slate-100">
                <tr><td className="py-1.5 text-slate-700">Average / Worst Time</td><td className="py-1.5 text-right font-mono font-semibold text-amber-700">O(n²)</td></tr>
                <tr><td className="py-1.5 text-slate-700">Best (Bubble/Insertion)</td><td className="py-1.5 text-right font-mono font-semibold text-emerald-700">O(n)</td></tr>
                <tr><td className="py-1.5 text-slate-700">In-Place Space</td><td className="py-1.5 text-right font-mono font-semibold text-slate-700">O(1)</td></tr>
              </tbody>
            </table>
          </div>
        </div>

        <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-4">
          <div className="flex flex-wrap items-center gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
            <ArrowUpDown className="w-4 h-4 text-indigo-600" />
            <select value={sortAlgo} onChange={(e) => setSortAlgo(e.target.value as any)} className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg">
              <option value="BUBBLE">Bubble Sort</option>
              <option value="SELECTION">Selection Sort</option>
              <option value="INSERTION">Insertion Sort</option>
            </select>
            <select value={sortField} onChange={(e) => setSortField(e.target.value as any)} className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg">
              <option value="age">Sort by Age</option>
              <option value="full_name">Sort by Full Name</option>
              <option value="patient_id">Sort by Patient ID</option>
            </select>
            <select value={sortAsc ? 'ASC' : 'DESC'} onChange={(e) => setSortAsc(e.target.value === 'ASC')} className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg">
              <option value="ASC">Ascending</option>
              <option value="DESC">Descending</option>
            </select>
            <button onClick={() => runSort()} disabled={isLoading} className="px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer">
              Run C Sort
            </button>
          </div>

          {sortResult && (
            <>
              <div className="grid grid-cols-3 gap-3 text-center">
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Records</div><div className="font-mono font-bold">{sortResult.metrics.input_size}</div></div>
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Comparisons</div><div className="font-mono font-bold text-indigo-700">{sortResult.metrics.comparisons}</div></div>
                <div className="p-2 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Swaps / Shifts</div><div className="font-mono font-bold text-amber-700">{sortResult.metrics.swaps}</div></div>
              </div>
              <div className="overflow-x-auto">
                <table className="w-full text-xs text-left border border-slate-200 rounded-lg">
                  <thead className="bg-slate-50 text-slate-600 uppercase">
                    <tr><th className="p-2">ID</th><th className="p-2">Name</th><th className="p-2">Age</th><th className="p-2">Status</th></tr>
                  </thead>
                  <tbody className="divide-y divide-slate-100">
                    {sortResult.sorted.map((p) => (
                      <tr key={p.patient_id}><td className="p-2 font-mono">{p.patient_id}</td><td className="p-2 font-medium">{p.full_name}</td><td className="p-2 font-mono font-bold">{p.age}</td><td className="p-2">{p.current_status}</td></tr>
                    ))}
                  </tbody>
                </table>
              </div>
            </>
          )}
        </div>
      </div>
    );
  }

  // Dijkstra's Weighted Graph
  return (
    <div className="space-y-6">
      <div className="grid grid-cols-1 lg:grid-cols-3 gap-6">
        <div className="lg:col-span-2 bg-white rounded-xl border border-slate-200 p-5 space-y-2">
          <h3 className="text-base font-bold text-slate-900">Weighted Graph &amp; Dijkstra&apos;s Shortest Path (Simulated EMS Topology)</h3>
          <p className="text-sm text-slate-600">
            The 9 simulated city locations from the Ambulance module form a connected weighted graph where non-negative
            edge weights (km) are computed mathematically from simulated <code className="text-xs font-mono">(lat, lng)</code> coordinates.
            C executes <strong>Dijkstra&apos;s algorithm</strong> to compute the shortest dispatch path.
          </p>
        </div>
        <div className="bg-white rounded-xl border border-slate-200 p-5">
          <h3 className="text-base font-bold text-slate-900 mb-2">Time &amp; Space Complexity</h3>
          <table className="w-full text-xs">
            <tbody className="divide-y divide-slate-100">
              <tr><td className="py-1.5 text-slate-700">Dijkstra (Adj. Matrix)</td><td className="py-1.5 text-right font-mono font-semibold text-indigo-700">O(V²)</td></tr>
              <tr><td className="py-1.5 text-slate-700">Space (dist/prev/adj)</td><td className="py-1.5 text-right font-mono font-semibold text-slate-700">O(V²)</td></tr>
            </tbody>
          </table>
        </div>
      </div>

      <div className="bg-white rounded-xl border border-slate-200 p-5 space-y-4">
        <div className="flex flex-wrap items-center gap-3 p-3 bg-slate-50 rounded-lg border border-slate-200">
          <Route className="w-4 h-4 text-indigo-600" />
          <select value={srcNode} onChange={(e) => setSrcNode(Number(e.target.value))} className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg">
            {(dijkstraResult?.graph.nodes || []).map((n) => (
              <option key={n.index} value={n.index}>From: {n.name}</option>
            ))}
          </select>
          <select value={dstNode} onChange={(e) => setDstNode(Number(e.target.value))} className="px-3 py-1.5 text-sm bg-white border border-slate-300 rounded-lg">
            {(dijkstraResult?.graph.nodes || []).map((n) => (
              <option key={n.index} value={n.index}>To: {n.name}</option>
            ))}
          </select>
          <button onClick={() => runDijkstra()} disabled={isLoading} className="px-4 py-1.5 rounded-lg text-sm font-semibold bg-indigo-600 text-white hover:bg-indigo-700 cursor-pointer">
            Compute Shortest Path (C)
          </button>
        </div>

        {dijkstraResult && (
          <div className="space-y-3">
            <div className="grid grid-cols-3 gap-3 text-center">
              <div className="p-2.5 bg-emerald-50 rounded-lg border border-emerald-200"><div className="text-[11px] text-emerald-700">Shortest Distance</div><div className="font-mono font-bold text-emerald-900">{dijkstraResult.total_distance_km.toFixed(2)} km</div></div>
              <div className="p-2.5 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Hops</div><div className="font-mono font-bold">{dijkstraResult.metrics.hops}</div></div>
              <div className="p-2.5 bg-slate-50 rounded-lg border border-slate-200"><div className="text-[11px] text-slate-500">Edge Relaxations</div><div className="font-mono font-bold text-indigo-700">{dijkstraResult.metrics.relaxed_edges}</div></div>
            </div>
            <div className="flex flex-wrap items-center gap-2 p-3 bg-slate-50 rounded-lg border border-slate-200">
              {dijkstraResult.path.map((step, idx) => (
                <React.Fragment key={step.index}>
                  <span className="px-2.5 py-1 rounded-md bg-indigo-600 text-white text-xs font-semibold">
                    [{step.index}] {step.name}
                  </span>
                  {idx < dijkstraResult.path.length - 1 && <span className="text-slate-400 font-bold">→</span>}
                </React.Fragment>
              ))}
            </div>
          </div>
        )}
      </div>
    </div>
  );
};
