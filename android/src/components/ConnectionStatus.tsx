import React from 'react';
import { View, Text, StyleSheet } from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';

const ConnectionStatus: React.FC = () => {
  const { connected, connectionType, lang } = useRotatorStore();
  const t = translations[lang];

  const label =
    connectionType === 'none'
      ? t.disconnected
      : connected
        ? `${t.connected} (${connectionType.toUpperCase()})`
        : t.connecting;

  return (
    <View style={styles.container}>
      <View style={[styles.dot, connected ? styles.dotOk : styles.dotOff]} />
      <Text style={styles.text}>{label}</Text>
    </View>
  );
};

const styles = StyleSheet.create({
  container: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: 6,
    paddingHorizontal: 12,
    paddingVertical: 4,
  },
  dot: {
    width: 10,
    height: 10,
    borderRadius: 5,
  },
  dotOk: {
    backgroundColor: '#4ecca3',
  },
  dotOff: {
    backgroundColor: '#e94560',
  },
  text: {
    color: '#eee',
    fontSize: 12,
  },
});

export default ConnectionStatus;
