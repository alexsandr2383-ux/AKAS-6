import React, { useState, useEffect, useCallback } from 'react';
import {
  View,
  Text,
  FlatList,
  TouchableOpacity,
  TextInput,
  StyleSheet,
  Alert,
} from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';
import {
  loadTLE,
  updateSatPosition,
  SAT_GROUPS,
  type SatelliteData,
} from '../services/SatelliteService';

const SatelliteScreen: React.FC = () => {
  const {
    myLat,
    myLon,
    lang,
    connection,
    trackingSatIndex,
    setTrackingSat,
    setTarget,
  } = useRotatorStore();
  const t = translations[lang];

  const [sats, setSats] = useState<SatelliteData[]>([]);
  const [groupIdx, setGroupIdx] = useState(0);
  const [search, setSearch] = useState('');
  const [loading, setLoading] = useState(false);

  const fetchSats = useCallback(async () => {
    setLoading(true);
    try {
      const data = await loadTLE(SAT_GROUPS[groupIdx].key);
      setSats(data);
    } catch (e) {
      console.warn('TLE load error:', e);
    }
    setLoading(false);
  }, [groupIdx]);

  useEffect(() => {
    fetchSats();
  }, [fetchSats]);

  // Update positions periodically
  useEffect(() => {
    const timer = setInterval(() => {
      setSats((prev) =>
        prev.map((s) => updateSatPosition(s, myLat, myLon)),
      );
    }, 2000);
    return () => clearInterval(timer);
  }, [myLat, myLon]);

  // Auto-track
  useEffect(() => {
    if (trackingSatIndex == null || !sats[trackingSatIndex]) return;
    const sat = sats[trackingSatIndex];
    const az = Math.round(sat.az);
    const el = Math.max(0, Math.round(sat.el));
    connection?.goto(az, el);
    setTarget(az, el);
  }, [trackingSatIndex, sats, connection, setTarget]);

  const handleTrack = (index: number) => {
    if (trackingSatIndex === index) {
      setTrackingSat(null);
      return;
    }
    const sat = sats[index];
    Alert.alert(
      `${t.tracking}: ${sat.name}`,
      `AZ: ${sat.az.toFixed(1)}° EL: ${sat.el.toFixed(1)}°`,
      [
        { text: 'Cancel', style: 'cancel' },
        { text: 'OK', onPress: () => setTrackingSat(index) },
      ],
    );
  };

  const filtered = search
    ? sats.filter((s) => s.name.toLowerCase().includes(search.toLowerCase()))
    : sats;

  return (
    <View style={styles.container}>
      {/* Group selector */}
      <FlatList
        horizontal
        data={SAT_GROUPS}
        keyExtractor={(item) => item.key}
        style={styles.groupList}
        renderItem={({ item, index }) => (
          <TouchableOpacity
            style={[styles.groupBtn, index === groupIdx && styles.groupBtnActive]}
            onPress={() => setGroupIdx(index)}
          >
            <Text
              style={[
                styles.groupText,
                index === groupIdx && styles.groupTextActive,
              ]}
            >
              {t[item.label] || item.label}
            </Text>
          </TouchableOpacity>
        )}
      />

      {/* Search */}
      <TextInput
        style={styles.searchInput}
        value={search}
        onChangeText={setSearch}
        placeholder={t.satellites}
        placeholderTextColor="#666"
      />

      {loading && <Text style={styles.loadingText}>Loading TLE...</Text>}

      {/* Satellite list */}
      <FlatList
        data={filtered}
        keyExtractor={(_, i) => String(i)}
        renderItem={({ item, index }) => {
          const realIndex = sats.indexOf(item);
          const visible = item.el > 0;
          const isTracking = trackingSatIndex === realIndex;
          return (
            <TouchableOpacity
              style={[
                styles.satItem,
                !visible && styles.satBelow,
                isTracking && styles.satTracking,
              ]}
              onPress={() => handleTrack(realIndex)}
            >
              <Text style={styles.satIcon}>{visible ? '📡' : '○'}</Text>
              <Text style={styles.satName} numberOfLines={1}>
                {item.name}
              </Text>
              <View style={styles.satInfo}>
                <Text style={styles.satAz}>AZ:{item.az.toFixed(0)}°</Text>
                <Text style={[styles.satEl, visible ? styles.elOk : styles.elLow]}>
                  EL:{item.el.toFixed(1)}°
                </Text>
              </View>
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
  groupList: {
    maxHeight: 44,
    paddingHorizontal: 8,
    paddingVertical: 6,
  },
  groupBtn: {
    paddingHorizontal: 12,
    paddingVertical: 6,
    borderRadius: 16,
    backgroundColor: '#0f3460',
    marginRight: 6,
  },
  groupBtnActive: {
    backgroundColor: '#e94560',
  },
  groupText: {
    color: '#aaa',
    fontSize: 12,
  },
  groupTextActive: {
    color: '#fff',
  },
  searchInput: {
    margin: 8,
    padding: 8,
    borderWidth: 1,
    borderColor: '#444',
    borderRadius: 6,
    backgroundColor: '#111',
    color: '#eee',
    fontSize: 14,
  },
  loadingText: {
    color: '#666',
    textAlign: 'center',
    padding: 8,
  },
  satItem: {
    flexDirection: 'row',
    alignItems: 'center',
    paddingHorizontal: 12,
    paddingVertical: 10,
    borderBottomWidth: 1,
    borderBottomColor: '#1a1a2e',
    backgroundColor: '#16213e',
  },
  satBelow: {
    opacity: 0.4,
  },
  satTracking: {
    backgroundColor: 'rgba(78,204,163,0.25)',
    borderLeftWidth: 3,
    borderLeftColor: '#4ecca3',
  },
  satIcon: {
    fontSize: 14,
    marginRight: 8,
  },
  satName: {
    flex: 1,
    color: '#eee',
    fontSize: 13,
  },
  satInfo: {
    alignItems: 'flex-end',
  },
  satAz: {
    color: '#aaa',
    fontSize: 11,
  },
  satEl: {
    fontSize: 11,
  },
  elOk: {
    color: '#4ecca3',
  },
  elLow: {
    color: '#666',
  },
});

export default SatelliteScreen;
