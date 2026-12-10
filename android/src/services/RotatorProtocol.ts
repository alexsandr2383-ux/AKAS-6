export interface IRotatorConnection {
  connect(): Promise<void>;
  disconnect(): void;
  goto(az: number, el: number): void;
  stop(axis?: 'az' | 'el'): void;
  rotate(dir: 'cw' | 'ccw' | 'up' | 'down'): void;
  query(): void;
  onPosition(cb: (az: number, el: number) => void): () => void;
  onStatus(cb: (connected: boolean) => void): () => void;
}
