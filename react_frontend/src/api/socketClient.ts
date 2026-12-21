import { io, Socket } from 'socket.io-client';
import type {
  CalculatePayload,
  CalculateTilePayload,
  ResultPayload,
  TileOBJResult,
  ModelOBJResult,
  ErrorPayload,
  UpdatePayload,
  LogLine,
  QueueStatusPayload,
  QueueRejectedPayload,
} from './types';

// ─── Raw server-emitted shapes (before normalisation) ────────────────────────

interface RawResult {
  kind?: string;
  filename?: string;
  obj_gz_b64?: string;
  timings?: TileOBJResult['timings'];
  args_echo?: ModelOBJResult['args_echo'];
  download_token?: string;
  saved_input_paths?: ModelOBJResult['saved_input_paths'];
}

interface RawError {
  msg?: string;
  message?: string;
}

// ─── Public callback types ────────────────────────────────────────────────────

type ResultHandler = (payload: ResultPayload) => void;
type ErrorHandler = (payload: ErrorPayload) => void;
type LogHandler = (line: LogLine) => void;
type ConnectHandler = () => void;
type DisconnectHandler = (reason: string) => void;

// ─── LatticeSocketClient ──────────────────────────────────────────────────────

export class LatticeSocketClient {
  private socket: Socket;

  // '||' (not '??') deliberately: VITE_BACKEND_URL is left blank in .env for
  // local dev, and '??' doesn't treat an empty string as missing.
  constructor(serverUrl = import.meta.env.VITE_BACKEND_URL || import.meta.env.VITE_BACKEND_LOCAL_URL || '') {
    this.socket = io(serverUrl);
    this.socket.on('result', this.handleRawResult.bind(this));
    if (import.meta.env.DEV) {
      this.socket.on('[DEV] connect', () => console.log('[socket] connected', this.socket.id))
      this.socket.on('[DEV] disconnect', (reason) => console.log('[socket] disconnected:', reason))
    }
  }

  // ── Lifecycle ──────────────────────────────────────────────────────────────

  disconnect(): void {
    this.socket.disconnect();
  }

  get connected(): boolean {
    return this.socket.connected;
  }

  // ── Client → Server ───────────────────────────────────────────────────────

  calculate(payload: CalculatePayload): void {
    if (import.meta.env.DEV) {
      console.log('[socket] emit calculate:', { filename: payload.filename, args: payload.args, silent: payload.silent });
    }
    this.socket.emit('calculate', payload);
  }

  calculateTile(payload: CalculateTilePayload): void {
    if (import.meta.env.DEV) {
      console.log('[socket] emit calculate_tile:', payload);
    }
    this.socket.emit('calculate_tile', payload);
  }

/** Sets the global tessellation fineness on the server's DLLs. Resolves
 *  once the server has applied it. */
setTolerance(tolerance: number): Promise<void> {
  return new Promise(resolve => {
    this.socket.emit('set_tolerance', { tolerance }, () => resolve());
  });
}

  // ── Server → Client ───────────────────────────────────────────────────────

  onConnect(handler: ConnectHandler): () => void {
    this.socket.on('connect', handler);
    return () => this.socket.off('connect', handler);
  }

  onDisconnect(handler: DisconnectHandler): () => void {
    this.socket.on('disconnect', handler);
    return () => this.socket.off('disconnect', handler);
  }

  /**
   * Unified result handler — receives TileOBJResult and ModelOBJResult.
   * Use the `kind` discriminant to branch:
   *   if (payload.kind === 'tile_obj') { ... }
   *   if (payload.kind === 'model_obj') { ... }
   */
  onResult(handler: ResultHandler): () => void {
    this.resultHandlers.add(handler);
    return () => this.resultHandlers.delete(handler);
  }

  onError(handler: ErrorHandler): () => void {
    this.socket.on('error', (raw: RawError) => {
      handler({ message: raw.msg ?? raw.message ?? 'Unknown server error' });
    });
    return () => this.socket.off('error', handler);
  }

  onUpdate(handler: (payload: UpdatePayload) => void): () => void {
    this.socket.on('update', handler);
    return () => this.socket.off('update', handler);
  }

  onLogUpdate(handler: LogHandler): () => void {
    this.socket.on('log_update', handler);
    return () => this.socket.off('log_update', handler);
  }

  onLogError(handler: LogHandler): () => void {
    this.socket.on('log_error', handler);
    return () => this.socket.off('log_error', handler);
  }

  onQueueStatus(handler: (payload: QueueStatusPayload) => void): () => void {
    this.socket.on('queue_status', handler);
    return () => this.socket.off('queue_status', handler);
  }

  onQueueRejected(handler: (payload: QueueRejectedPayload) => void): () => void {
    this.socket.on('queue_rejected', handler);
    return () => this.socket.off('queue_rejected', handler);
  }

  // ── Internal ──────────────────────────────────────────────────────────────

  private resultHandlers = new Set<ResultHandler>();

  private handleRawResult(raw: RawResult): void {
    const payload: ResultPayload = raw.kind === 'model_obj'
      ? {
          kind: 'model_obj',
          filename: raw.filename ?? '',
          obj_gz_b64: raw.obj_gz_b64 ?? '',
          download_token: raw.download_token ?? '',
          timings: raw.timings!,
          args_echo: raw.args_echo,
          saved_input_paths: raw.saved_input_paths,
        }
      : {
          kind: 'tile_obj',
          filename: raw.filename ?? '',
          obj_gz_b64: raw.obj_gz_b64 ?? '',
          timings: raw.timings!,
        };

    this.resultHandlers.forEach((h) => h(payload));
  }
}

// ─── Singleton ────────────────────────────────────────────────────────────────

let _client: LatticeSocketClient | null = null;

export function getLatticeSocket(): LatticeSocketClient {
  if (!_client) _client = new LatticeSocketClient();
  return _client;
}