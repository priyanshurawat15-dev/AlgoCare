# AlgoCare

**Data Structures & Algorithms in C — Through a Practical Healthcare Application**

AlgoCare is an academic **Data Structures and Algorithms (DSA) in C** project built on top of a functional Hospital & Emergency Management System. Core ordering, lookup, traversal, sorting, and routing operations are executed by a compiled **C11 engine** (`backend/c_engine/algocare_dsa.exe`) invoked by the active **Python Flask** backend via `stdin`/`stdout` JSON.

---

## Implemented Data Structures & Algorithms (C11)

| # | Concept | C Source | Healthcare Application | Time Complexity |
| :--- | :--- | :--- | :--- | :--- |
| 1 | **Min-Heap Priority Queue** | `priority_queue.c/.h` | Emergency Triage Queue (status + severity + arrival tie-break) | `O(log n)` insert/extract |
| 2 | **Linked FIFO Queue** | `queue.c/.h` | OPD Appointment Waiting List `(created_at, id)` | `O(1)` enqueue/dequeue |
| 3 | **Singly Linked List** | `linked_list.c/.h` | Chronological Patient Medical History (`malloc`/`free`) | `O(n)` chronological insert |
| 4 | **LIFO Stack** | `stack.c/.h` | Recent Hospital Activity & Audit Trail | `O(1)` push/pop/peek |
| 5 | **Hash Table (Separate Chaining)** | `hash_table.c/.h` | `djb2` Patient ID Lookup (`m = 11` buckets) | `O(1)` avg lookup |
| 6 | **Linear & Binary Search** | `search.c/.h` | Partial name/phone search vs. sorted `patient_id` search | `O(n)` / `O(log n)` |
| 7 | **Bubble, Selection, Insertion Sort** | `sort.c/.h` | Patient directory sorting with comparison/swap counters | `O(n²)` worst, `O(n)` best |
| 8 | **Weighted Graph + Dijkstra** | `graph.c/.h` | Simulated 9-node EMS Ambulance shortest-path routing | `O(V²)` |

---

## Confirmed Active Architecture

- **Frontend (`frontend/`)**: React 19 + TypeScript + Vite (`http://localhost:3000`, proxying `/api` → `http://localhost:5000`).
- **Active Backend (`backend/app/`)**: Python Flask + Flask-CORS + PyJWT + bcrypt + SQLite (`mediflow.sqlite`).
- **C11 DSA Engine (`backend/c_engine/`)**: Compiled to `algocare_dsa.exe` using MinGW `gcc -std=c11 -Wall -Wextra -Werror`.
- **Legacy Backend (`backend/src/`)**: Unused TypeScript/Express files retained for reference only; not executed at runtime.

---

## Prerequisites (Windows)

- **GCC (MinGW)** (`gcc --version`)
- **Python 3.10+** (`python --version`)
- **Node.js 20+** & **npm** (`node --version`)

---

## Fresh-Clone Setup & Run Instructions (Windows PowerShell)

### 1. Create & Activate Python Virtual Environment
```powershell
python -m venv backend\venv
.\backend\venv\Scripts\Activate.ps1
```

### 2. Install Backend & Frontend Dependencies
```powershell
pip install -r backend\requirements.txt
npm --prefix frontend install
```

### 3. Configure Environment Variables (Optional for Local Dev, Required for Production)
```powershell
Copy-Item backend\.env.example backend\.env
```
Edit `backend\.env` if deploying in production (`ALGOCARE_ENV=production` requires `SECRET_KEY` and `JWT_SECRET`).

### 4. Compile the C11 DSA Engine & Run C Unit Tests
```powershell
powershell -ExecutionPolicy Bypass -File backend\c_engine\build.ps1
```

### 5. Initialize & Seed SQLite Database, then Start Flask Backend (Terminal 1)
```powershell
python backend\run.py --seed
```
- Creates tables and seeds demo data if the database is empty (never overwrites existing data unless `--seed --force` is passed).
- Backend API runs on `http://localhost:5000`.

### 6. Start the React Frontend (Terminal 2)
```powershell
npm --prefix frontend run dev
```
Open **`http://localhost:3000`** in your browser.

---

## Demo Accounts (1-Click Login)

The login screen and header include a **1-Click Demo Switcher** for all 5 roles:

| Role | Username | Password | Name |
| :--- | :--- | :--- | :--- |
| **Admin** | `admin` | `admin123` | Priyanshu rwt |
| **Emergency Doctor** | `dr.ananya` | `doctor123` | Ashita Dobal |
| **Triage Nurse** | `nurse.sarah` | `nurse123` | Sarah Thomas, RN |
| **Receptionist** | `recep.rohit` | `recep123` | Rohit Verma |
| **Ambulance Staff** | `driver.arun` | `amb123` | Arun Kumar |
