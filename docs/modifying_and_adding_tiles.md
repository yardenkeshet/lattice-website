## Adding new tile types and calculation modes

The DLL binding lives in `dll_instance.py`, and `main.py` dispatches to it on the backend; on the frontend, everything is configured in one place, `calculation_params.ts`. There's an easy path for most new calculation modes, and a slightly longer one if the DLL function's signature doesn't match the existing pattern (extra parameters, extra surfaces, etc. — see Ruling and Extrusion below for examples of that).

### Backend

#### Adding a new tile type

Tile types don't need a new dispatch path — every calculation mode calls the same `MSDLLGetTile` / `MSDLLMSFrom*` functions with a `tile_type` integer and a fixed-size `tile_params` array, so adding a tile type is just:

1. Have the DLL support a new tile enum value (this is a DLL-side change — see `gershon/Interface.h`).
2. In `main.py`, add the new enum constant and map it, next to the existing ones:

```python
MSDLL_TILE_CROSS          = 0
MSDLL_TILE_DIAGONAL       = 1
MSDLL_TILE_CROSS_DIAGONAL = 2
MSDLL_TILE_NEW_TILE       = 3

TILE_TYPE_MAP = {
    "cross":          MSDLL_TILE_CROSS,
    "diagonal":       MSDLL_TILE_DIAGONAL,
    "cross_diagonal": MSDLL_TILE_CROSS_DIAGONAL,
    "new_tile":       MSDLL_TILE_NEW_TILE,
}
```

The string key (`"new_tile"`) is what the frontend sends as `tileType` — it must match the key you add to `TILE_DEFS` in `calculation_params.ts` (see Frontend below) exactly.

3. Add the number of shape parameters the DLL reads for this tile to `TILE_PARAM_COUNTS` (right below `TILE_TYPE_MAP`):

```python
TILE_PARAM_COUNTS = {
    "cross":          3,
    "diagonal":       3,
    "cross_diagonal": 3,
    "new_tile":       4,
}
```

The frontend sends the parameters as the `tileParams` array (`values` for `calculate_tile`), and `parse_tile_params()` in `main.py` turns it into a `c_double` array for the DLL's `double *TileParams`. The DLL reads a fixed number of values per tile type, so a short list is padded with zeros up to that tile's `TILE_PARAM_COUNTS` entry (`MIN_TILE_PARAMS`, 3, for unlisted types). **Don't skip this step for a tile that reads more than 3 values** — otherwise a short list makes the DLL read past the end of the array.

#### Adding a new calculation mode

Calculation modes map to DLL surface functions (`MSDLLMSFromRuling`, `MSDLLMSFromRevolution`, `MSDLLMSFromExtrusion`, ...). Each one is bound once in `dll_instance.py` and dispatched once in `main.py`.

1. **Bind the DLL function** in `dll_instance.py`, inside `DllInstance.__init__` (set `restype`/`argtypes`) and as a thin wrapper method, following the existing ones. Tessellation fineness is global DLL state, so route the call through `_call_with_tolerance`, which applies the request's tolerance right before the call:

```python
# in __init__:
self._dll.MSDLLMSFromNewMode.restype = c_char_p
self._dll.MSDLLMSFromNewMode.argtypes = [
    c_char_p, POINTER(c_int), POINTER(c_double), c_int,
    POINTER(c_double), c_char_p, c_char_p,
]

# as a method on DllInstance:
def from_new_mode(self, srf_igs: bytes, num_tiles, graded, tile_type, tile_params,
                  out_igs: bytes, out_obj: bytes, tolerance: int):
    return self._call_with_tolerance(tolerance, self._dll.MSDLLMSFromNewMode,
                                     srf_igs, num_tiles, graded, tile_type, tile_params,
                                     out_igs, out_obj)
```

2. **Add the mode constant and a `do_...` function** in `main.py`, next to `do_revolution` / `do_extrusion` / `do_ruling`. All `do_*` functions share one signature, so `CALC_MODE_DISPATCH` can call any of them the same way; each ignores the inputs it doesn't use (`igs_path2` is only set for two-surface modes, `extrude_length` only matters for extrusion):

```python
CALC_MODE_NEW_MODE = 'new_mode'

def do_new_mode(dll_instance, out_folder, igs_path, igs_path2, num_tiles, tile_params,
                grading_params, tile_type_int, extrude_length, tolerance):
    out_igs = os.path.join(out_folder, "MSNewMode.igs").encode('ascii')
    out_obj = os.path.join(out_folder, "MSNewMode.obj").encode('ascii')
    dll_error = dll_instance.from_new_mode(
        igs_path.encode('ascii'), num_tiles, grading_params, tile_type_int, tile_params,
        out_igs, out_obj, tolerance,
    )
    if dll_error:
        raise RuntimeError(dll_error)
    obj_content = read_obj_file(out_obj.decode('ascii'))
    return obj_content, "MSNewMode.obj", "MSNewMode.igs"
```

3. **Register it** in three places near the top of `main.py`:

```python
CALC_MODE_FILES_REQUIRED = {
    ...,
    CALC_MODE_NEW_MODE: 1,   # 2 if it needs a second surface file, like Ruling
}

VALID_CALC_MODES = {CALC_MODE_RULING, CALC_MODE_EXTRUSION, CALC_MODE_REVOLUTION, CALC_MODE_NEW_MODE}

CALC_MODE_DISPATCH = {
    CALC_MODE_EXTRUSION:  do_extrusion,
    CALC_MODE_REVOLUTION: do_revolution,
    CALC_MODE_RULING:     do_ruling,
    CALC_MODE_NEW_MODE:   do_new_mode,
}
```

   A mode with `CALC_MODE_FILES_REQUIRED` > 1 automatically gets its second surface file required, decoded, and passed in as `igs_path2`. If the mode needs a brand-new input (another scalar, like Extrusion's `extrude_length`), parse it in the `calculate` socket handler, put it in the job payload, and pass it through `_run_calculate_dll_phase()` to the `do_*` functions — that means extending the shared `do_*` signature.

4. **Match the frontend.** The mode key (`'new_mode'`) must equal what the frontend sends as `calcMode` — add it to `CALC_MODE_DEFS` in `calculation_params.ts` (see Frontend below) with the matching key, and update `backend_api.md` once both sides are in sync.

### Frontend

All tile types and calculation modes are configured in one place: `react_frontend/src/calculation_params.ts`. You don't need to touch any UI components — `LatticeMenu`, `TileMenu`, and `TileCard` all read from these config objects.

#### Editing existing calculation modes
Go to `CALC_MODE_DEFS` in `calculation_params.ts` and adjust as you like:
```ts
[YOUR_MODE]: {
    label: 'Your Mode',
    requiredFilesCount: 1, // how many surface files this mode needs (2 for Ruling)
},
```

#### Adding a new calculation mode

Calculation modes map to the DLL surface functions (`MSDLLMSFromRuling`, `MSDLLMSFromRevolution`, `MSDLLMSFromExtrusion`). To add one:

1. Add a new string constant for the mode key in `react_frontend/src/lib/parameters.ts` (alongside `EXTRUSION`, `REVOLUTION`, `RULING`), and export it.
2. Add an entry to `CALC_MODE_DEFS` in `calculation_params.ts`:

```ts
[YOUR_MODE]: { label: 'Your Mode', requiredFilesCount: 1 },
```

- `label` — display name shown in the UI.
- `requiredFilesCount` — how many IGS surface files the user must upload for this mode (e.g. `2` for Ruling, which needs two surfaces). Must match `CALC_MODE_FILES_REQUIRED` in `main.py`.

3. Make sure the corresponding backend handling exists — the mode key must match what `main.py` / `dll_instance.py` expect on the `calculate` socket event (see `backend_api.md`), and the Backend subsection above.

#### Adding a new tile type

Tile types correspond to the DLL's tile enum (`CROSS = 0`, `DIAGONAL = 1`, `CROSS_DIAGONAL = 2`, `SPRING = 3`). The spring tile is already wired up but commented out on both sides — see `"spring"` in `main.py` and `SPRING` in `calculation_params.ts` / `lib/parameters.ts`; uncomment all of them together to enable it. To add one:

1. Add the tile's preview image to `react_frontend/src/assets/TileTypes/` and import it at the top of `calculation_params.ts`:

```ts
import yourTileImg from './assets/TileTypes/your-tile.png'
```

2. Add a string constant for the tile key in `react_frontend/src/lib/parameters.ts` (alongside `CROSS`, `DIAGONAL`, `CROSS_DIAGONAL`), and export it.
3. Add an entry to `TILE_DEFS` in `calculation_params.ts`:

```ts
[YOUR_TILE]: {
    label: 'Your Tile',
    imageUrl: yourTileImg,
    sliders: [
        { label: 'Param Name', min: 0.0, max: 1.0, defaultValue: 0.5, step: 0.01 },
        // one entry per tile parameter, in the order the DLL/backend expects
    ],
},
```

- `sliders` defines both the UI (shown in `TileMenu`) and the parameter values sent to the backend in `calculateTile` calls — order matters and must match what the backend expects for this tile type.
- The tile key (`YOUR_TILE`) must match the string value the backend/DLL mapping expects (see `backend_api.md` for the tile type → DLL enum mapping, and the Backend subsection above).

#### Notes

- `CalcMode` and `TileType` are derived automatically from the keys of `CALC_MODE_DEFS` and `TILE_DEFS` (`keyof typeof ...`), so adding a new key automatically extends these types everywhere they're used — no manual type updates needed.
- `TileCard`, `TileMenu`, and `LatticeMenu` iterate over these records generically, so new tiles/modes appear in the UI automatically once added here.
- Double-check `backend_api.md` for the exact string values the backend expects for tile types and calculation modes — the frontend keys must match exactly.

## Changing the calculation queue capacity

Only one calculation runs at a time (the DLL isn't safe for concurrent calls — see `calc_queue.py`'s own module docstring). Everyone else waits in line. The queue's waiting room is bounded: once it's full, a new request is rejected outright with "Site is too busy right now" rather than being queued indefinitely.

That limit is one constant, **`MAX_QUEUE_WAITING`**, defined in `main.py` right next to the tile/calc-mode config (`TILE_TYPE_MAP`, `VALID_CALC_MODES`, etc.) under the `# Queue capacity` header, near the top of the file:

```python
MAX_QUEUE_WAITING = 10
```

Change that one number and restart `python main.py` — nothing else to touch. It's passed into `CalcQueueManager` at construction (`queue_manager = CalcQueueManager(..., max_waiting=MAX_QUEUE_WAITING)`); `calc_queue.py` itself doesn't hardcode a limit for the live app — it only keeps its own `MAX_WAITING` as a default for callers (tests) that construct a `CalcQueueManager` without specifying one.

This caps how many requests can be *waiting*, not how fast they're processed — raising it doesn't speed anything up, it just lets more people queue up behind the one calculation that's running before new requests start getting rejected.
