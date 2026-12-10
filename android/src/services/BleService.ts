import { BleManager, Device, Characteristic } from 'react-native-ble-plx';
import type { IRotatorConnection } from './RotatorProtocol';

// Nordic UART Service UUIDs
const UART_SERVICE_UUID = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
const UART_TX_CHAR_UUID = '6e400002-b5a3-f393-e0a9-e50e24dcca9e'; // Write to peripheral
const UART_RX_CHAR_UUID = '6e400003-b5a3-f393-e0a9-e50e24dcca9e'; // Read from peripheral

export class BleService implements IRotatorConnection {
  private manager: BleManager;
  private device: Device | null = null;
  private deviceId: string;
  private positionCallbacks: Array<(az: number, el: number) => void> = [];
  private statusCallbacks: Array<(connected: boolean) => void> = [];
  private rxBuffer = '';
  private pollTimer: ReturnType<typeof setInterval> | null = null;

  constructor(manager: BleManager, deviceId: string) {
    this.manager = manager;
    this.deviceId = deviceId;
  }

  async connect(): Promise<void> {
    try {
      this.device = await this.manager.connectToDevice(this.deviceId, {
        requestMTU: 512,
      });
      await this.device.discoverAllServicesAndCharacteristics();
      this.notifyStatus(true);

      // Monitor RX characteristic for responses
      this.device.monitorCharacteristicForService(
        UART_SERVICE_UUID,
        UART_RX_CHAR_UUID,
        (error, characteristic) => {
          if (error) {
            console.warn('BLE RX error:', error.message);
            return;
          }
          if (characteristic?.value) {
            const decoded = atob(characteristic.value);
            this.handleData(decoded);
          }
        },
      );

      // Start polling position
      this.pollTimer = setInterval(() => this.query(), 500);

      // Monitor disconnection
      this.manager.onDeviceDisconnected(this.deviceId, () => {
        this.notifyStatus(false);
        this.stopPolling();
      });
    } catch (e) {
      this.notifyStatus(false);
      throw e;
    }
  }

  disconnect(): void {
    this.stopPolling();
    if (this.device) {
      this.manager.cancelDeviceConnection(this.deviceId).catch(() => {});
      this.device = null;
    }
    this.notifyStatus(false);
  }

  private stopPolling(): void {
    if (this.pollTimer) {
      clearInterval(this.pollTimer);
      this.pollTimer = null;
    }
  }

  private async sendCommand(cmd: string): Promise<void> {
    if (!this.device) return;
    const data = btoa(cmd + '\r');
    try {
      await this.device.writeCharacteristicWithResponseForService(
        UART_SERVICE_UUID,
        UART_TX_CHAR_UUID,
        data,
      );
    } catch (e) {
      console.warn('BLE write error:', e);
    }
  }

  private handleData(data: string): void {
    this.rxBuffer += data;
    const lines = this.rxBuffer.split('\r\n');
    this.rxBuffer = lines.pop() || '';

    for (const line of lines) {
      const trimmed = line.trim();
      if (!trimmed) continue;

      if (trimmed.startsWith('+0')) {
        const az = parseInt(trimmed.substring(2), 10) || 0;
        this.notifyPosition(az, 0);
      } else if (trimmed.startsWith('AZ=')) {
        const m = trimmed.match(/AZ=(\d+)\s*EL=(\d+)/);
        if (m) {
          this.notifyPosition(parseInt(m[1], 10), parseInt(m[2], 10));
        }
      }
    }
  }

  goto(az: number, el: number): void {
    const azStr = String(Math.round(az)).padStart(3, '0');
    const elStr = String(Math.round(el)).padStart(3, '0');
    this.sendCommand(`W${azStr} ${elStr}`);
  }

  stop(axis?: 'az' | 'el'): void {
    if (axis === 'az') this.sendCommand('SA');
    else if (axis === 'el') this.sendCommand('SE');
    else this.sendCommand('S');
  }

  rotate(dir: 'cw' | 'ccw' | 'up' | 'down'): void {
    const dirMap = { cw: 'R', ccw: 'L', up: 'U', down: 'D' };
    this.sendCommand(dirMap[dir]);
  }

  query(): void {
    this.sendCommand('C2');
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

// Singleton BLE manager
let bleManagerInstance: BleManager | null = null;

export function getBleManager(): BleManager {
  if (!bleManagerInstance) {
    bleManagerInstance = new BleManager();
  }
  return bleManagerInstance;
}

export interface ScannedDevice {
  id: string;
  name: string | null;
  rssi: number | null;
}

export function scanForDevices(
  manager: BleManager,
  onDevice: (device: ScannedDevice) => void,
  duration = 5000,
): Promise<void> {
  return new Promise((resolve) => {
    const found = new Set<string>();
    manager.startDeviceScan(
      [UART_SERVICE_UUID],
      { allowDuplicates: false },
      (error, device) => {
        if (error) {
          console.warn('BLE scan error:', error.message);
          return;
        }
        if (device && !found.has(device.id)) {
          found.add(device.id);
          onDevice({
            id: device.id,
            name: device.name || device.localName,
            rssi: device.rssi,
          });
        }
      },
    );

    setTimeout(() => {
      manager.stopDeviceScan();
      resolve();
    }, duration);
  });
}
