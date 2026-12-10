import React, { useState, useEffect } from 'react';
import {
  View,
  Text,
  FlatList,
  TouchableOpacity,
  StyleSheet,
  Alert,
} from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';
import {
  CELESTIAL_BODIES,
  computeCelestialPosition,
  type CelestialBody,
} from '../services/SatelliteService';

interface CelWithPos extends CelestialBody {
  az: number;
  el: number;
}

const CelestialScreen: React.FC = () => {
  const {
    myLat,
    myLon,
    lang,
    connection,
    trackingCelName,
    setTrackingCel,
    setTarget,
  } = useRotatorStore();
  const t = translations[lang];
  const [bodies, setBodies] = useState<CelWithPos[]>([]);

  useEffect(() => {
    const update = () => {
      const now = new Date();
      setBodies(
        CELESTIAL_BODIES.map((b) => ({
          ...b,
          ...computeCelestialPosition(b, now, myLat, myLon),
        })),
      );
    };
    update();
    const timer = setInterval(update, 5000);
    return () => clearInterval(timer);
  }, [myLat, myLon]);

  // Auto-track
  useEffect(() => {
    if (!trackingCelName) return;
    const body = bodies.find((b) => b.name === trackingCelName);
    if (!body) return;
    const az = Math.round(body.az);
    const el = Math.max(0, Math.round(body.el));
    connection?.goto(az, el);
    setTarget(az, el);
  }, [trackingCelName, bodies, connection, setTarget]);

  const handleTrack = (name: string) => {
    if (trackingCelName === name) {
      setTrackingCel(null);
      return;
    }
    const body = bodies.find((b) => b.name === name);
    if (!body) return;
    Alert.alert(
      `${t.tracking}: ${t[name] || name}`,
      `AZ: ${body.az.toFixed(1)}° EL: ${body.el.toFixed(1)}°`,
      [
        { text: 'Cancel', style: 'cancel' },
        { text: 'OK', onPress: () => setTrackingCel(name) },
      ],
    );
  };

  return (
    <View style={styles.container}>
      <FlatList
        data={bodies}
        numColumns={2}
        keyExtractor={(item) => item.name}
        contentContainerStyle={styles.grid}
        renderItem={({ item }) => {
          const visible = item.el > 0;
          const isTracking = trackingCelName === item.name;
          return (
            <TouchableOpacity
              style={[
                styles.item,
                !visible && styles.itemBelow,
                isTracking && styles.itemTracking,
              ]}
              onPress={() => handleTrack(item.name)}
            >
              <Text style={styles.symbol}>{item.symbol}</Text>
              <Text style={styles.name}>{t[item.name] || item.name}</Text>
              <Text style={styles.az}>AZ: {item.az.toFixed(1)}°</Text>
              <Text style={[styles.el, visible ? styles.elOk : styles.elLow]}>
                EL: {item.el.toFixed(1)}°
              </Text>
            </TouchableOpacity>
          );
        }}
      />
    </View>
  );
};

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: '#1a1a2e',
  },
  grid: {
    padding: 8,
  },
  item: {
    flex: 1,
    margin: 4,
    padding: 12,
    backgroundColor: '#0f3460',
    borderRadius: 8,
    alignItems: 'center',
  },
  itemBelow: {
    opacity: 0.45,
  },
  itemTracking: {
    borderWidth: 1,
    borderColor: '#4ecca3',
    backgroundColor: 'rgba(78,204,163,0.2)',
  },
  symbol: {
    fontSize: 24,
    marginBottom: 4,
  },
  name: {
    color: '#eee',
    fontWeight: '600',
    fontSize: 13,
    marginBottom: 4,
  },
  az: {
    color: '#aaa',
    fontSize: 11,
  },
  el: {
    fontSize: 11,
  },
  elOk: {
    color: '#4ecca3',
  },
  elLow: {
    color: '#666',
  },
});

export default CelestialScreen;
