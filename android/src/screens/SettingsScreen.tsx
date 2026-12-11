import React, { useState, useCallback } from 'react';
import {
  View,
  Text,
  TextInput,
  TouchableOpacity,
  FlatList,
  StyleSheet,
  Alert,
  Linking,
} from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';
import type { Lang } from '../i18n/translations';
import { WifiService } from '../services/WifiService';
import {
  BleService,
  getBleManager,
  scanForDevices,
  type ScannedDevice,
} from '../services/BleService';

const SettingsScreen: React.FC = () => {
  const store = useRotatorStore();
  const t = translations[store.lang];

  const [wifiHost, setWifiHost] = useState(store.wifiHost);
  const [wifiPort, setWifiPort] = useState(String(store.wifiPort));
  const [bleDevices, setBleDevices] = useState<ScannedDevice[]>([]);
  const [scanning, setScanning] = useState(false);

  const connectWifi = useCallback(async () => {
    store.connection?.disconnect();
    const host = wifiHost.trim();
    const port = parseInt(wifiPort, 10) || 3000;
    store.setWifiHost(host);
    store.setWifiPort(port);

    const service = new WifiService(host, port);
    service.onStatus((connected) => {
      useRotatorStore.getState().setConnected(connected);
    });
    service.onPosition((az, el) => {
      useRotatorStore.getState().setPosition(az, el);
    });

    store.setConnection(service);
    store.setConnectionType('wifi');

    try {
      await service.connect();
    } catch (e: any) {
      Alert.alert('Error', e.message || 'Connection failed');
    }
  }, [wifiHost, wifiPort, store]);

  const scanBle = useCallback(async () => {
    setScanning(true);
    setBleDevices([]);
    const manager = getBleManager();
    await scanForDevices(manager, (device) => {
      setBleDevices((prev) => [...prev, device]);
    });
    setScanning(false);
  }, []);

  const connectBle = useCallback(
    async (deviceId: string) => {
      store.connection?.disconnect();
      const manager = getBleManager();
      const service = new BleService(manager, deviceId);

      service.onStatus((connected) => {
        useRotatorStore.getState().setConnected(connected);
      });
      service.onPosition((az, el) => {
        useRotatorStore.getState().setPosition(az, el);
      });

      store.setConnection(service);
      store.setConnectionType('ble');
      store.setBleDeviceId(deviceId);

      try {
        await service.connect();
      } catch (e: any) {
        Alert.alert('Error', e.message || 'BLE connection failed');
      }
    },
    [store],
  );

  const disconnectAll = () => {
    store.connection?.disconnect();
    store.setConnection(null);
    store.setConnected(false);
    store.setConnectionType('none');
  };

  const toggleLang = () => {
    store.setLang(store.lang === 'ru' ? 'en' : 'ru');
  };

  return (
    <View style={styles.container}>
      {/* Connection status */}
      {store.connected && (
        <TouchableOpacity style={styles.disconnectBtn} onPress={disconnectAll}>
          <Text style={styles.disconnectText}>{t.disconnect}</Text>
        </TouchableOpacity>
      )}

      {/* Обратная связь */}
      <View style={styles.card}>
        <Text style={styles.cardTitle}>{store.lang === 'ru' ? 'Обратная связь' : 'Feedback'}</Text>
        <TouchableOpacity onPress={() => Linking.openURL('mailto:alexsandr23.83@mail.ru')}>
          <Text style={{ color: '#4da3ff', fontSize: 15 }}>alexsandr23.83@mail.ru</Text>
        </TouchableOpacity>
      </View>

      {/* Wi-Fi */}
      <View style={styles.card}>
        <Text style={styles.cardTitle}>{t.wifiConnect}</Text>
        <View style={styles.row}>
          <TextInput
            style={[styles.input, { flex: 2 }]}
            value={wifiHost}
            onChangeText={setWifiHost}
            placeholder={t.serverAddress}
            placeholderTextColor="#666"
            autoCapitalize="none"
          />
          <TextInput
            style={[styles.input, { flex: 1 }]}
            value={wifiPort}
            onChangeText={setWifiPort}
            placeholder={t.port}
            placeholderTextColor="#666"
            keyboardType="numeric"
          />
        </View>
        <TouchableOpacity style={styles.connectBtn} onPress={connectWifi}>
          <Text style={styles.connectText}>{t.connect} Wi-Fi</Text>
        </TouchableOpacity>
      </View>

      {/* BLE */}
      <View style={styles.card}>
        <Text style={styles.cardTitle}>{t.bleConnect}</Text>
        <TouchableOpacity style={styles.scanBtn} onPress={scanBle}>
          <Text style={styles.scanText}>
            {scanning ? t.scanning : t.scan}
          </Text>
        </TouchableOpacity>
        {bleDevices.length === 0 && !scanning && (
          <Text style={styles.noDevices}>{t.noDevices}</Text>
        )}
        <FlatList
          data={bleDevices}
          keyExtractor={(item) => item.id}
          scrollEnabled={false}
          renderItem={({ item }) => (
            <TouchableOpacity
              style={styles.bleItem}
              onPress={() => connectBle(item.id)}
            >
              <Text style={styles.bleName}>{item.name || 'Unknown'}</Text>
              <Text style={styles.bleRssi}>
                {item.rssi != null ? `${item.rssi} dBm` : ''}
              </Text>
            </TouchableOpacity>
          )}
        />
      </View>

      {/* Location */}
      <View style={styles.card}>
        <Text style={styles.cardTitle}>{t.myLocation}</Text>
        <View style={styles.row}>
          <Text style={styles.locLabel}>Lat: {store.myLat.toFixed(4)}</Text>
          <Text style={styles.locLabel}>Lon: {store.myLon.toFixed(4)}</Text>
        </View>
      </View>

      {/* Language */}
      <View style={styles.card}>
        <Text style={styles.cardTitle}>{t.language}</Text>
        <TouchableOpacity style={styles.langBtn} onPress={toggleLang}>
          <Text style={styles.langText}>
            <Text style={store.lang === 'ru' ? styles.langActive : undefined}>
              RU
            </Text>
            {' | '}
            <Text style={store.lang === 'en' ? styles.langActive : undefined}>
              EN
            </Text>
          </Text>
        </TouchableOpacity>
      </View>
    </View>
  );
};

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: '#1a1a2e',
    padding: 12,
    gap: 10,
  },
  card: {
    backgroundColor: '#0f3460',
    borderRadius: 8,
    padding: 12,
  },
  cardTitle: {
    fontSize: 12,
    color: '#f0a500',
    textTransform: 'uppercase',
    letterSpacing: 1,
    marginBottom: 8,
    fontWeight: '600',
  },
  row: {
    flexDirection: 'row',
    gap: 8,
    marginBottom: 8,
  },
  input: {
    padding: 8,
    borderWidth: 1,
    borderColor: '#444',
    borderRadius: 4,
    backgroundColor: '#111',
    color: '#eee',
    fontSize: 14,
  },
  connectBtn: {
    backgroundColor: '#4ecca3',
    paddingVertical: 10,
    borderRadius: 6,
    alignItems: 'center',
  },
  connectText: {
    color: '#111',
    fontWeight: '600',
    fontSize: 14,
  },
  disconnectBtn: {
    backgroundColor: '#e94560',
    paddingVertical: 10,
    borderRadius: 6,
    alignItems: 'center',
  },
  disconnectText: {
    color: '#fff',
    fontWeight: '600',
    fontSize: 14,
  },
  scanBtn: {
    backgroundColor: '#16213e',
    paddingVertical: 10,
    borderRadius: 6,
    alignItems: 'center',
    marginBottom: 8,
  },
  scanText: {
    color: '#eee',
    fontSize: 14,
  },
  noDevices: {
    color: '#666',
    textAlign: 'center',
    padding: 8,
    fontSize: 12,
  },
  bleItem: {
    flexDirection: 'row',
    justifyContent: 'space-between',
    paddingVertical: 8,
    paddingHorizontal: 8,
    borderBottomWidth: 1,
    borderBottomColor: '#1a1a2e',
  },
  bleName: {
    color: '#eee',
    fontSize: 13,
  },
  bleRssi: {
    color: '#aaa',
    fontSize: 12,
  },
  locLabel: {
    color: '#aaa',
    fontSize: 13,
  },
  langBtn: {
    paddingVertical: 8,
    alignItems: 'center',
  },
  langText: {
    color: '#eee',
    fontSize: 16,
    fontWeight: '600',
  },
  langActive: {
    color: '#e94560',
  },
});

export default SettingsScreen;
