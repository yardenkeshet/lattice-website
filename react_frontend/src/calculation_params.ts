import { CROSS, CROSS_DIAGONAL, DIAGONAL, EXTRUSION, REVOLUTION, RULING, type TileDef } from "./lib/parameters";
// import { SPRING } from "./lib/parameters";   // spring tile: disabled for now

// Calculation modes and their required number of input files
// to add a new calculation mode, add it to this list and to the CALC_MODE_DEFS object below
interface CalcModeDef { label: string, requiredFilesCount: number} 
export const CALC_MODE_DEFS: Record<string, CalcModeDef> = {
    [EXTRUSION]: { label: 'Extrusion', requiredFilesCount: 1, },
    [REVOLUTION]: { label: 'Revolution', requiredFilesCount: 1 },
    [RULING]: { label: 'Ruling', requiredFilesCount: 2 },
}

export type CalcMode = keyof typeof CALC_MODE_DEFS

export const MAX_EXTRUSION_LENGTH = 100;

// Tessellation tolerance for every OBJ the DLL writes (surface preview, tile,
// macro shape, lattice): a number in [0, 1], lower = finer. The backend maps it
// to the DLL's whole-number fineness in [2, 200] (0 -> 200, 0.5 -> 20, 1 -> 2).
// Keep in sync with TOLERANCE_* in main.py.
export const TESSELLATION_TOLERANCE = { min: 0, max: 1, default: 0.5, step: 0.05 } as const;

// images for the tile type buttons in the UI
// to add a new tile type follow these 2 steps:
// 1/2 add new image to react_frontend/src/assets/TileTypes/ and import it below
import crossImg from './assets/TileTypes/cross.png'
import diagonalImg from './assets/TileTypes/diagonal.png'
import crossDiagonalImg from './assets/TileTypes/cross-diagonal.png'
// import springImg from './assets/TileTypes/spring.png'   // spring tile: disabled for now

// 2/2 add new tile type to the TILE_DEFS object below, with its label, image and sliders
export const TILE_DEFS: Record<string, TileDef> = {
    [CROSS]: {
        label: 'Cross',
        imageUrl: crossImg,
        sliders: [
            { label: 'Outer Radius', min: 0.01, max: 0.5, defaultValue: 0.15, step: 0.01 },
            { label: 'Inner Radius', min: 0.0, max: 0.5, defaultValue: 0.05, step: 0.01 },
        ],
    },
    [DIAGONAL]: {
        label: 'Diagonal',
        imageUrl: diagonalImg,
        sliders: [
            { label: 'Center Size', min: 0.01, max: 0.49, defaultValue: 0.25, step: 0.01 },
            { label: 'End-Arm Size', min: 0.01, max: 0.5, defaultValue: 0.25, step: 0.01 },
            { label: 'Smoothing of Arms', min: 0.0, max: 1.0, defaultValue: 0.3, step: 0.01 },
        ],
    },
    [CROSS_DIAGONAL]: {
        label: 'Cross Diagonal',
        imageUrl: crossDiagonalImg,
        sliders: [
            { label: 'Cross Radius', min: 0.01, max: 0.4, defaultValue: 0.2, step: 0.01 },
            { label: 'Diagonal Relative Radius', min: 0.01, max: 2.0, defaultValue: 0.5, step: 0.01 },
        ],
    },
    // Spring tile: disabled for now. To enable, uncomment this entry, its
    // imports above, SPRING in lib/parameters.ts, and "spring" in main.py
    // (TILE_TYPE_MAP + TILE_PARAM_COUNTS). The DLL reads 4 params in this order.
    // [SPRING]: {
    //     label: 'Spring',
    //     imageUrl: springImg,
    //     sliders: [
    //         { label: 'Helix Loops', min: 1, max: 5, defaultValue: 2, step: 1 },
    //         { label: 'Helix Thickness', min: 0.01, max: 0.1, defaultValue: 0.05, step: 0.01 },
    //         { label: 'Helix Size', min: 0.1, max: 0.5, defaultValue: 0.4, step: 0.01 },
    //         { label: 'Base Thickness', min: 0.0, max: 0.2, defaultValue: 0.1, step: 0.01 },
    //     ],
    // },
    // [CROSS_DIAGONAL +"x"]: {
    //     label: 'Cross Diagonalx',
    //     imageUrl: crossDiagonalImg,
    //     sliders: [
    //         { label: 'Cross Radius', min: 0.01, max: 0.4, defaultValue: 0.2, step: 0.01 },
    //         { label: 'Diagonal Relative Radius', min: 0.01, max: 2.0, defaultValue: 0.5, step: 0.01 },
    //         { label: 'Diagonal Relative Radiusx', min: 0.01, max: 2.0, defaultValue: 0.5, step: 0.01 },
    //         { label: 'Diagonal Relative Radiusy', min: 0.01, max: 2.0, defaultValue: 0.5, step: 0.01 },
    //     ],
    // },
}

export type TileType = keyof typeof TILE_DEFS
