import type { IRotatorConnection } from './RotatorProtocol';

export class WifiService implements IRotatorConnection {
  private ws: WebSocket | null = null;
  private host: string;
  private port: number;
  private positionCallbacks: Array<(az: number, el: number) => void> = [];
  private statusCallbacks: Array<(connected: boolean) => void> = [];
  private reconnectTimer: ReturnType<typeof setTimeout> | null = null;
  private shouldReconnect = false;

  constructor(host: string, port: number) {
    this.host = host;
    this.port = port;
  }

  async connect(): Promise<void> {
    this.shouldReconnect = true;
    return this.doConnect();
  }

  private doConnect(): Promise<void> {
    return new Promise((resolve, reject) => {
      try {
        const url = `ws://${this.host}:${this.port}/ws`;
        this.ws = new WebSocket(url);

        this.ws.onopen = () => {
          this.notifyStatus(true);
          resolve();
        };

        this.ws.onmessage = (event) => {
          try {
            const msg = JSON.parse(event.data as string);
            if (msg.type === 'position') {
              this.notifyPosition(msg.az, msg.el);
            } else if (msg.type === 'serial') {
              this.notifyStatus(msg.status === 'connected');
            }
          } catch {}
        };

        this.ws.onclose = () => {
          this.notifyStatus(false);
          if (this.shouldReconnect) {
            this.reconnectTimer = setTimeout(() => this.doConnect(), 3000);
          }
        };

        this.ws.onerror = () => {
          reject(new Error('WebSocket connection failed'));
        };
      } catch (e) {
        reject(e);
      }
    });
  }

  disconnect(): void {
    this.shouldReconnect = false;
    if (this.reconnectTimer) {
      clearTimeout(this.reconnectTimer);
      this.reconnectTimer = null;
    }
    if (this.ws) {
      this.ws.onclose = null;
      this.ws.close();
      this.ws = null;
    }
    this.notifyStatus(false);
  }

  private send(obj: Record<string, unknown>): void {
    if (this.ws && this.ws.readyState === WebSocket.OPEN) {
      this.ws.send(JSON.stringify(obj));
    }
  }

  goto(az: number, el: number): void {
    this.send({ type: 'goto', az, el });
  }

  stop(axis?: 'az' | 'el'): void {
    this.send({ type: 'stop', axis: axis || 'all' });
  }

  rotate(dir: 'cw' | 'ccw' | 'up' | 'down'): void {
    this.send({ type: 'rotate', dir });
  }

  query(): void {
    this.send({ type: 'query' });
  }

  onPosition(cb: (az: number, el: number) => void): () => void {
    this.positionCallbacks.push(cb);
    return () => {
      this.positionCallbacks = this.positionCallbacks.filter((c) => c !== cb);
    };
  }

  onStatus(cb: (connected: boolean) => void): () => void {
    this.statusCallbacks.push(cb);
    return () => {
      this.statusCallbacks = this.statusCallbacks.filter((c) => c !== cb);
    };
  }

  private notifyPosition(az: number, el: number): void {
    this.positionCallbacks.forEach((cb) => cb(az, el));
  }

  private notifyStatus(connected: boolean): void {
    this.statusCallbacks.forEach((cb) => cb(connected));
  }
}
