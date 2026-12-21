# Backend API Contract

Flask-SocketIO server running on `http://localhost:5003`.  
SocketIO transport: `threading` async mode, CORS open (`*`), max HTTP buffer 100 MB.

> **React frontend:** Do not talk to the server directly from UI components.  
> Use the typed wrappers in `react_frontend/src/api/` — all event strings, payload shapes,  
> and edge cases (inconsistent error fields) are encapsulated there.  
> See the [React API Layer](#react-api-layer) section at the bottom of this file.

---

## HTTP Endpoints

### `GET /`
Serves the main single-page app (`templates/index.html`).

---

### `GET /viewlog`
Renders the live log viewer page (`templates/full_log_view.html` + `static/log_viewer.js`).
The page uses SocketIO to receive `log_update` events. It defaults to showing all
levels including `DEBUG`. Each entry starts collapsed to one line (snapshot and
exception traceback hidden); clicking it toggles it open.

---

### `POST /download-results`

Downloads the result files for a completed calculation as a ZIP archive.

> **React frontend:** call `downloadResults(token)` from `react_frontend/src/api/httpClient.ts`.  
> It POSTs the token and triggers a browser file save — no form element needed.

**Request** — `application/x-www-form-urlencoded` form body:

| Field   | Type   | Description                                       |
|---------|--------|---------------------------------------------------|
| `token` | string | Single-use download token received in the `result` SocketIO event |

**Response**  
- `200 application/zip` — `results.zip` containing two files:
  - `<name>.obj` — output lattice mesh (OBJ)
  - `<name>.igs` — output IGES surface file
- `302` redirect to `/` if the token is missing, invalid, or already consumed.

> **Token is single-use.** It is removed from the server cache on first redemption.  
> The zip filenames vary by operation:
> - CROSS → `MSRevolv.obj` / `MSRevolv.igs`
> - DIAGONAL → `MSExtrd.obj` / `MSExtrd.igs`
> - CROSS_DIAGONAL → `MSRuled.obj` / `MSRuled.igs`

---

## Tessellation tolerance

Every request that makes the DLL write an OBJ — `calculate`, `calculate_tile` and
`POST /convert_igs_to_obj` (form field `tolerance`) — accepts an optional `tolerance`:
a number in **[0, 1]**, lower = finer, default **0.5** (`TOLERANCE_*` in `main.py`).
The server converts it to the DLL's whole-number fineness in **[2, 200]** (higher = finer)
on a log scale — 0 → 200, 0.5 → 20, 1 → 2 (`tolerance_to_fineness`).
The fineness is global state inside the DLL rather than an argument of any call, so
`DllInstance` calls `MSDLLSetPolyTolerance` immediately before every
`MSDLLGetTile` / `MSDLLMSFrom*` / `MSDLLIGES2OBJ` call on that instance. An
out-of-range or non-numeric value is rejected before the DLL is touched (an `error`
event for the socket events, HTTP 400 for the conversion endpoint).

## Socket.IO Events

### Client → Server

#### `calculate`
Triggers a full lattice generation from an uploaded STL surface.

> **React frontend:** call `socket.calculate(payload)` on the `LatticeSocketClient` singleton.  
> TypeScript type: `CalculatePayload` in `react_frontend/src/api/types.ts`.

**Payload:**
```jsonc
{
  "filename": "mypart.stl",          // original filename, used as output basename
  "stl_text_b64": "<base64 string>", // base64-encoded STL file content
  "binary": false,                   // optional: true if the STL is binary format
  "client_ts": 1234567890.123,       // performance.now() timestamp, used for round-trip timing
  "tolerance": 0.5,                  // optional: tessellation tolerance, number 0–1 (lower = finer); default 0.5
  "args": {
    "tileType": "cross",             // "cross" | "diagonal" | "cross_diagonal"
    "nt1": 20,                       // tile count X (integer)
    "nt2": 20,                       // tile count Z (integer)
    "nt3": 1,                        // scale/spacing (integer, cast from float)
    "g1": 2.0,                       // grading amplitude (float)
    "g2": 0.2,                       // grading frequency (float)
    "tileParams": [0.2, 0.0, 0.4]    // tile shape parameters, any length; defaults to [0.2, 0.0, 0.4], padded with 0s to at least 3
  }
}
```

**Tile type → DLL operation mapping:**

| `tileType` value  | DLL function called        | Output filenames              |
|-------------------|----------------------------|-------------------------------|
| `"cross"`         | `MSDLLMSFromRevolution`    | `MSRevolv.obj`, `MSRevolv.igs` |
| `"diagonal"`      | `MSDLLMSFromExtrusion`     | `MSExtrd.obj`, `MSExtrd.igs`  |
| `"cross_diagonal"`| `MSDLLMSFromRuling`        | `MSRuled.obj`, `MSRuled.igs`  |

> Note: `nt1`/`nt2`/`nt3` and `g1`/`g2` are extracted but the current DLL calls
> use hardcoded internal values — these parameters are wired up but not yet forwarded.

**Server responds with a single `result` emission** (see below).

---

#### `calculate_tile`
Generates a standalone tile preview (no surface input needed).

> **React frontend:** call `socket.calculateTile(payload)`.  
> TypeScript type: `CalculateTilePayload` in `react_frontend/src/api/types.ts`.

**Payload:**
```jsonc
{
  "type": "diagonal",          // "cross" | "diagonal" | "cross_diagonal"
  "values": [0.2, 0.1, 0.4],  // tile shape parameters, any length (padded with 0s to at least 3)
  "tolerance": 0.5             // optional: tessellation tolerance, number 0–1 (lower = finer); default 0.5
}
```

**Server responds with one `result` emission** containing the tile OBJ.

---

### Server → Client

#### `result`
Sent by the server after both `calculate` and `calculate_tile`.

> **`calculate` emits `result` exactly once**, with a payload that carries both the OBJ mesh
> mesh data and the download token together.
>
> **React frontend:** normalized by `LatticeSocketClient` into a `ResultPayload`
> discriminated union (`kind: 'stl' | 'token'`) for consistency with `calculate_tile`'s
> response shape. Subscribe via `socket.onResult(handler)` — no raw event string or
> shape-checking needed. TypeScript types: `STLResult`, `TokenResult`, `ResultPayload`
> in `react_frontend/src/api/types.ts`.

**`calculate` emission (OBJ preview data and download token together):**
```jsonc
{
  "filename": "mypart_reduced.obj",
  "obj_gz_b64": "<base64(gzip(obj))>",  // gzip-compressed OBJ text, base64-encoded
  "download_token": "550e8400-e29b-41d4-a716-446655440000",  // UUID v4
  "timings": {
    "client_to_server_ms": 42.1,   // round-trip send time (null if client_ts not provided)
    "time_processed_ms": 310.5,    // DLL computation time
    "time_compress_ms": 5.2,       // gzip time
    "time_parsed_ms": 0.1,
    "overall_ms": 380.0            // wall time from event receipt to emit
  },
  "args_echo": { /* original args object echoed back */ },
  "saved_input_paths": ["client_data/<sid>/<uuid>_part.igs"]  // paths to the original upload(s) this calc used (empty for silent/preview calcs)
}
```

**`calculate_tile` emission:**
```jsonc
{
  "filename": "<path to tile obj on server>",
  "obj_gz_b64": "<base64(gzip(obj))>",
  "timings": {
    "client_to_server_ms": 0,
    "time_processed_ms": 310.5,
    "time_compress_ms": 5.2,
    "time_parsed_ms": 0.1,
    "overall_ms": 380.0
  }
}
```

---

#### `log_update`
Emitted continuously to all clients by the background log-tail thread.  
Also emitted to a newly connecting client with the last 50 log lines.

**Payload:**
```jsonc
{ "data": "2026-04-25 12:00:00 INFO some log line" }
```

---

#### `log_error`
Emitted when the log-tail thread cannot read the log file.

**Payload:**
```jsonc
{ "data": "Log file 'lattice.log' not found during tailing." }
```

---

#### `error`
Emitted when a server-side error occurs during `calculate` or file I/O.

**Payload** (two inconsistent shapes exist in the code):
```jsonc
{ "msg": "No STL payload" }
// or
{ "message": "Error: STL ascii file not found at ..." }
```

> **React frontend:** both shapes are normalized to `ErrorPayload { message: string }` inside  
> `LatticeSocketClient.onError()`. Components always receive a single consistent type.

---

## Session Lifecycle

| Event        | Server action                                                                 |
|--------------|-------------------------------------------------------------------------------|
| `connect`    | Assigns `request.sid`; spawns per-client worker thread; starts log-tail thread (once) |
| `disconnect` | Deletes `last_results/<sid>/` folder; removes client from connected_clients map |

---

## Known Quirks

- **`tile_generated` event does not exist on the server.** The server emits `result` for tile responses too. The legacy frontend's `socket.on('tile_generated', …)` listener is dead code. *(Not present in the React client.)*
- **`nt1`/`nt2`/`nt3`/`g1`/`g2` not forwarded to DLL** — the current implementation routes by tile type only and uses hardcoded parameters inside `do_revolution`, `do_extrusion`, `do_Ruling`.
- **Static tile STL files** (`/static/tiles/TileCross.stl`, etc.) are served directly for the intro animation — these are not generated at runtime.
- **Cross-diagonal tiles produce much larger output meshes, which is why they're slower.** Diagnostic testing (2026-07-14) confirmed the DLL's own "microstructure building" phase (tracked via progress callbacks) is *not* the bottleneck — for cross-diagonal it actually completes faster than diagonal at the same tile count. The slowdown comes from a later, un-instrumented phase: writing the much larger output STL to disk (inside the DLL call, folded into `time_dll_ms`) and our own gzip compression of that larger payload afterward (measured at ~13s out of a ~36s total for one test run). This is inherent to cross-diagonal's higher triangle count per tile, not something happening before the DLL is invoked.

---

## React API Layer

The React frontend (`react_frontend/`) must not reference raw event strings or raw payload shapes directly. All communication goes through `react_frontend/src/api/`:

| File | Responsibility |
|------|---------------|
| `types.ts` | Single source of truth for all payload TypeScript interfaces |
| `socketClient.ts` | `LatticeSocketClient` class — typed emit methods, normalized event handlers, unsubscribe functions for `useEffect` cleanup |
| `httpClient.ts` | `downloadResults(token)` — replaces the legacy HTML form POST |
| `index.ts` | Barrel export — `import { getLatticeSocket, downloadResults } from '../api'` |

**Usage pattern in a React component:**
```tsx
import { getLatticeSocket, type ResultPayload } from '../api';

useEffect(() => {
  const socket = getLatticeSocket();
  const unsub = socket.onResult((payload: ResultPayload) => {
    if (payload.kind === 'stl') { /* render mesh */ }
    if (payload.kind === 'token') { /* show download button */ }
  });
  return unsub; // cleanup on unmount
}, []);
```