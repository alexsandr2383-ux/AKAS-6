import React from 'react';
import { View, TouchableOpacity, Text, StyleSheet } from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';

const ControlPad: React.FC = () => {
  const { connection, lang } = useRotatorStore();
  const t = translations[lang];

  const rotate = (dir: 'cw' | 'ccw' | 'up' | 'down') => {
    connection?.rotate(dir);
  };

  const stop = (axis?: 'az' | 'el') => {
    connection?.stop(axis);
  };

  return (
    <View style={styles.grid}>
      <TouchableOpacity style={styles.btn} onPress={() => rotate('ccw')}>
        <Text style={styles.btnText}>◀ CCW</Text>
      </TouchableOpacity>
      <TouchableOpacity style={styles.btn} onPress={() => rotate('up')}>
        <Text style={styles.btnText}>▲ UP</Text>
      </TouchableOpacity>
      <TouchableOpacity style={styles.btn} onPress={() => rotate('cw')}>
        <Text style={styles.btnText}>CW ▶</Text>
      </TouchableOpacity>

      <TouchableOpacity style={styles.btn} onPress={() => stop('az')}>
        <Text style={styles.btnText}>{t.stopAz}</Text>
      </TouchableOpacity>
      <TouchableOpacity style={styles.stopBtn} onPress={() => stop()}>
        <Text style={styles.stopBtnText}>{t.stop}</Text>
      </TouchableOpacity>
      <TouchableOpacity style={styles.btn} onPress={() => stop('el')}>
        <Text style={styles.btnText}>{t.stopEl}</Text>
      </TouchableOpacity>

      <View style={styles.empty} />
      <TouchableOpacity style={styles.btn} onPress={() => rotate('down')}>
        <Text style={styles.btnText}>▼ DN</Text>
      </TouchableOpacity>
      <View style={styles.empty} />
    </View>
  );
};

const styles = StyleSheet.create({
  grid: {
    flexDirection: 'row',
    flexWrap: 'wrap',
    gap: 6,
  },
  btn: {
    width: '31%',
    paddingVertical: 12,
    backgroundColor: '#1a1a3e',
    borderRadius: 6,
    alignItems: 'center',
  },
  btnText: {
    color: '#eee',
    fontSize: 14,
  },
  stopBtn: {
    width: '31%',
    paddingVertical: 12,
    backgroundColor: '#e94560',
    borderRadius: 6,
    alignItems: 'center',
  },
  stopBtnText: {
    color: '#fff',
    fontSize: 14,
    fontWeight: '700',
  },
  empty: {
    width: '31%',
  },
});

export default ControlPad;
