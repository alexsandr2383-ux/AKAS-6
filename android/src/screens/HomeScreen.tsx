import React, { useEffect } from 'react';
import { View, Text, ScrollView, StyleSheet } from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';
import Compass from '../components/Compass';
import ControlPad from '../components/ControlPad';
import AngleInput from '../components/AngleInput';
import ConnectionStatus from '../components/ConnectionStatus';

const HomeScreen: React.FC = () => {
  const { currentAz, currentEl, targetAz, connection, lang } = useRotatorStore();
  const t = translations[lang];

  useEffect(() => {
    if (!connection) return;
    const unsub = connection.onPosition((az, el) => {
      useRotatorStore.getState().setPosition(az, el);
    });
    return unsub;
  }, [connection]);

  return (
    <ScrollView style={styles.container} contentContainerStyle={styles.content}>
      <ConnectionStatus />

      <View style={styles.card}>
        <Text style={styles.cardTitle}>{t.position}</Text>
        <View style={styles.compassWrap}>
          <Compass
            currentAz={currentAz}
            currentEl={currentEl}
            targetAz={targetAz}
            size={180}
          />
        </View>
        <View style={styles.posDisplay}>
          <View style={styles.posItem}>
            <Text style={styles.azVal}>
              {String(currentAz).padStart(3, '0')}°
            </Text>
            <Text style={styles.posLabel}>AZ</Text>
          </View>
          <View style={styles.posItem}>
            <Text style={styles.elVal}>
              {String(currentEl).padStart(3, '0')}°
            </Text>
            <Text style={styles.posLabel}>EL</Text>
          </View>
        </View>
      </View>

      <View style={styles.card}>
        <Text style={styles.cardTitle}>{t.control}</Text>
        <ControlPad />
        <AngleInput />
      </View>
    </ScrollView>
  );
};

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: '#1a1a2e',
  },
  content: {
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
  compassWrap: {
    alignItems: 'center',
    paddingVertical: 8,
  },
  posDisplay: {
    flexDirection: 'row',
    justifyContent: 'space-around',
    marginTop: 8,
  },
  posItem: {
    alignItems: 'center',
  },
  azVal: {
    fontSize: 36,
    fontWeight: '700',
    color: '#e94560',
    fontFamily: 'monospace',
  },
  elVal: {
    fontSize: 36,
    fontWeight: '700',
    color: '#4ecca3',
    fontFamily: 'monospace',
  },
  posLabel: {
    fontSize: 12,
    color: '#aaa',
  },
});

export default HomeScreen;
