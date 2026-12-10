import React, { useState } from 'react';
import { View, TextInput, TouchableOpacity, Text, StyleSheet } from 'react-native';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';

const AngleInput: React.FC = () => {
  const { connection, lang, setTarget } = useRotatorStore();
  const t = translations[lang];
  const [az, setAz] = useState('0');
  const [el, setEl] = useState('0');

  const handleGo = () => {
    const azNum = Math.max(0, Math.min(359, parseInt(az, 10) || 0));
    const elNum = Math.max(0, Math.min(90, parseInt(el, 10) || 0));
    connection?.goto(azNum, elNum);
    setTarget(azNum, elNum);
  };

  return (
    <View style={styles.row}>
      <TextInput
        style={styles.input}
        value={az}
        onChangeText={setAz}
        keyboardType="numeric"
        placeholder="AZ"
        placeholderTextColor="#666"
        maxLength={3}
      />
      <TextInput
        style={styles.input}
        value={el}
        onChangeText={setEl}
        keyboardType="numeric"
        placeholder="EL"
        placeholderTextColor="#666"
        maxLength={2}
      />
      <TouchableOpacity style={styles.goBtn} onPress={handleGo}>
        <Text style={styles.goText}>{t.go}</Text>
      </TouchableOpacity>
    </View>
  );
};

const styles = StyleSheet.create({
  row: {
    flexDirection: 'row',
    gap: 6,
    alignItems: 'center',
    marginTop: 8,
  },
  input: {
    flex: 1,
    padding: 8,
    borderWidth: 1,
    borderColor: '#444',
    borderRadius: 4,
    backgroundColor: '#111',
    color: '#eee',
    textAlign: 'center',
    fontSize: 16,
  },
  goBtn: {
    paddingHorizontal: 16,
    paddingVertical: 8,
    backgroundColor: '#4ecca3',
    borderRadius: 4,
  },
  goText: {
    color: '#111',
    fontWeight: '600',
    fontSize: 16,
  },
});

export default AngleInput;
