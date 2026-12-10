import { create } from 'zustand';
import type { Lang } from '../i18n/translations';
import type { IRotatorConnection } from '../services/RotatorProtocol';

export type ConnectionType = 'ble' | 'wifi' | 'none';

interface RotatorState {
  // Connection
  connectionType: ConnectionType;
  connected: boolean;
  connection: IRotatorConnection | null;

  // Position
  currentAz: number;
  currentEl: number;
  targetAz: number | null;
  targetEl: number | null;

  // Settings
  lang: Lang;
  bleDeviceId: string | null;
  wifiHost: string;
  wifiPort: number;

  // Location
  myLat: number;
  myLon: number;

  // Tracking
  trackingSatIndex: number | null;
  trackingCelName: string | null;

  // Actions
  setConnectionType: (type: ConnectionType) => void;
  setConnected: (connected: boolean) => void;
  setConnection: (conn: IRotatorConnection | null) => void;
  setPosition: (az: number, el: number) => void;
  setTarget: (az: number | null, el: number | null) => void;
  setLang: (lang: Lang) => void;
  setBleDeviceId: (id: string | null) => void;
  setWifiHost: (host: string) => void;
  setWifiPort: (port: number) => void;
  setMyLocation: (lat: number, lon: number) => void;
  setTrackingSat: (index: number | null) => void;
  setTrackingCel: (name: string | null) => void;
}

export const useRotatorStore = create<RotatorState>((set) => ({
  connectionType: 'none',
  connected: false,
  connection: null,
  currentAz: 0,
  currentEl: 0,
  targetAz: null,
  targetEl: null,
  lang: 'ru',
  bleDeviceId: null,
  wifiHost: '192.168.4.1',
  wifiPort: 3000,
  myLat: 55.751,
  myLon: 37.618,
  trackingSatIndex: null,
  trackingCelName: null,

  setConnectionType: (type) => set({ connectionType: type }),
  setConnected: (connected) => set({ connected }),
  setConnection: (conn) => set({ connection: conn }),
  setPosition: (az, el) => set({ currentAz: az, currentEl: el }),
  setTarget: (az, el) => set({ targetAz: az, targetEl: el }),
  setLang: (lang) => set({ lang }),
  setBleDeviceId: (id) => set({ bleDeviceId: id }),
  setWifiHost: (host) => set({ wifiHost: host }),
  setWifiPort: (port) => set({ wifiPort: port }),
  setMyLocation: (lat, lon) => set({ myLat: lat, myLon: lon }),
  setTrackingSat: (index) => set({ trackingSatIndex: index, trackingCelName: null }),
  setTrackingCel: (name) => set({ trackingCelName: name, trackingSatIndex: null }),
}));
