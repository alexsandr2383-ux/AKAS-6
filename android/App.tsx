import React from 'react';
import { StatusBar, Text } from 'react-native';
import { NavigationContainer } from '@react-navigation/native';
import { createBottomTabNavigator } from '@react-navigation/bottom-tabs';
import { useRotatorStore } from './src/store/useRotatorStore';
import { translations } from './src/i18n/translations';

import HomeScreen from './src/screens/HomeScreen';
import MapScreen from './src/screens/MapScreen';
import SatelliteScreen from './src/screens/SatelliteScreen';
import CelestialScreen from './src/screens/CelestialScreen';
import SettingsScreen from './src/screens/SettingsScreen';

const Tab = createBottomTabNavigator();

const tabIcons: Record<string, { active: string; inactive: string }> = {
  Home: { active: '⊕', inactive: '⊕' },
  Map: { active: '◎', inactive: '◎' },
  Satellites: { active: '📡', inactive: '📡' },
  Celestial: { active: '☆', inactive: '☆' },
  Settings: { active: '⚙', inactive: '⚙' },
};

const App: React.FC = () => {
  const lang = useRotatorStore((s) => s.lang);
  const t = translations[lang];

  return (
    <NavigationContainer>
      <StatusBar barStyle="light-content" backgroundColor="#1a1a2e" />
      <Tab.Navigator
        screenOptions={({ route }) => ({
          headerStyle: { backgroundColor: '#16213e' },
          headerTintColor: '#eee',
          tabBarStyle: {
            backgroundColor: '#16213e',
            borderTopColor: '#0f3460',
            height: 56,
            paddingBottom: 4,
          },
          tabBarActiveTintColor: '#e94560',
          tabBarInactiveTintColor: '#888',
          tabBarIcon: ({ color }) => {
            const icon = tabIcons[route.name]?.active || '●';
            return (
              <Text style={{ color, fontSize: 20 }}>{icon}</Text>
            );
          },
        })}
      >
        <Tab.Screen
          name="Home"
          component={HomeScreen}
          options={{ title: t.home }}
        />
        <Tab.Screen
          name="Map"
          component={MapScreen}
          options={{ title: t.map }}
        />
        <Tab.Screen
          name="Satellites"
          component={SatelliteScreen}
          options={{ title: t.satellites }}
        />
        <Tab.Screen
          name="Celestial"
          component={CelestialScreen}
          options={{ title: t.celestial }}
        />
        <Tab.Screen
          name="Settings"
          component={SettingsScreen}
          options={{ title: t.settings }}
        />
      </Tab.Navigator>
    </NavigationContainer>
  );
};

export default App;
