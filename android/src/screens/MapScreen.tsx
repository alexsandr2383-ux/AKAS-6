import React, { useRef, useCallback, useState } from 'react';
import {
  View,
  StyleSheet,
  Alert,
  TextInput,
  TouchableOpacity,
  Text,
  PermissionsAndroid,
  Platform,
} from 'react-native';
import { WebView } from 'react-native-webview';
import Geolocation from '@react-native-community/geolocation';
import { useRotatorStore } from '../store/useRotatorStore';
import { translations } from '../i18n/translations';
import { calcBearing, haversine } from '../services/SatelliteService';

const MapScreen: React.FC = () => {
  const { myLat, myLon, currentAz, connection, lang, setTarget, setMyLocation } =
    useRotatorStore();
  const t = translations[lang];
  const webViewRef = useRef<WebView>(null);
  const [searchQuery, setSearchQuery] = useState('');

  const html = `
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no"/>
<link rel="stylesheet" href="https://unpkg.com/leaflet@1.9.4/dist/leaflet.css"/>
<style>*{margin:0;padding:0}body{background:#1a1a2e}#map{width:100vw;height:100vh}</style>
</head>
<body>
<div id="map"></div>
<script src="https://unpkg.com/leaflet@1.9.4/dist/leaflet.js"><\/script>
<script>
var map=L.map('map').setView([${myLat},${myLon}],6);
L.tileLayer('https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',{attribution:'OSM',maxZoom:19}).addTo(map);
var myMarker=L.circleMarker([${myLat},${myLon}],{radius:8,color:'#e94560',fillColor:'#e94560',fillOpacity:1}).addTo(map);
var az=${currentAz}*Math.PI/180,d=5;
var eLat=${myLat}+d*Math.cos(az),eLon=${myLon}+d*Math.sin(az)/Math.cos(${myLat}*Math.PI/180);
var azLine=L.polyline([[${myLat},${myLon}],[eLat,eLon]],{color:'#e94560',weight:2,dashArray:'8,4'}).addTo(map);
var searchMarker=null;

window.updateMyPos=function(lat,lon){
  myMarker.setLatLng([lat,lon]);
  var a=${currentAz}*Math.PI/180,dd=5;
  var el=lat+dd*Math.cos(a),eo=lon+dd*Math.sin(a)/Math.cos(lat*Math.PI/180);
  azLine.setLatLngs([[lat,lon],[el,eo]]);
  map.setView([lat,lon],map.getZoom());
};

window.addSearchMarker=function(lat,lon,name){
  if(searchMarker) map.removeLayer(searchMarker);
  searchMarker=L.marker([lat,lon]).addTo(map).bindPopup(name).openPopup();
  searchMarker.on('click',function(){
    window.ReactNativeWebView.postMessage(JSON.stringify({type:'mapClick',lat:lat,lon:lon}));
  });
  map.setView([lat,lon],12);
};

map.on('click',function(e){
  window.ReactNativeWebView.postMessage(JSON.stringify({type:'mapClick',lat:e.latlng.lat,lon:e.latlng.lng}));
});
<\/script>
</body>
</html>`;

  const handleMessage = useCallback(
    (event: { nativeEvent: { data: string } }) => {
      try {
        const msg = JSON.parse(event.nativeEvent.data);
        if (msg.type === 'mapClick') {
          const bearing = calcBearing(myLat, myLon, msg.lat, msg.lon);
          const dist = haversine(myLat, myLon, msg.lat, msg.lon) / 1000;
          const az = Math.round(bearing);

          Alert.alert(
            t.pointOnMap,
            `${t.bearing}: ${az}°\n${t.distance}: ${dist.toFixed(1)} ${t.km}`,
            [
              { text: 'Cancel', style: 'cancel' },
              {
                text: 'OK',
                onPress: () => {
                  connection?.goto(az, 0);
                  setTarget(az, 0);
                },
              },
            ],
          );
        }
      } catch {}
    },
    [myLat, myLon, connection, t, setTarget],
  );

  const handleSearch = useCallback(async () => {
    if (!searchQuery.trim()) return;
    try {
      const url = `https://nominatim.openstreetmap.org/search?format=json&q=${encodeURIComponent(searchQuery.trim())}`;
      const resp = await fetch(url, {
        headers: { 'User-Agent': 'RotatorNeroApp/1.0' },
      });
      const data = await resp.json();
      if (data.length === 0) {
        Alert.alert(t.noResults);
        return;
      }
      const place = data[0];
      const lat = parseFloat(place.lat);
      const lon = parseFloat(place.lon);
      const name = place.display_name?.split(',').slice(0, 2).join(',') || searchQuery;
      webViewRef.current?.injectJavaScript(
        `window.addSearchMarker(${lat},${lon},${JSON.stringify(name)});true;`,
      );
    } catch {
      Alert.alert(t.noResults);
    }
  }, [searchQuery, t]);

  const handleGps = useCallback(async () => {
    const requestPermission = async () => {
      if (Platform.OS === 'android') {
        const granted = await PermissionsAndroid.request(
          PermissionsAndroid.PERMISSIONS.ACCESS_FINE_LOCATION,
        );
        return granted === PermissionsAndroid.RESULTS.GRANTED;
      }
      return true;
    };

    const ok = await requestPermission();
    if (!ok) {
      Alert.alert(t.gpsError);
      return;
    }

    Geolocation.getCurrentPosition(
      (pos) => {
        const { latitude, longitude } = pos.coords;
        setMyLocation(latitude, longitude);
        webViewRef.current?.injectJavaScript(
          `window.updateMyPos(${latitude},${longitude});true;`,
        );
        Alert.alert(t.gpsUpdated);
      },
      () => Alert.alert(t.gpsError),
      { enableHighAccuracy: true, timeout: 15000, maximumAge: 10000 },
    );
  }, [setMyLocation, t]);

  return (
    <View style={styles.container}>
      <WebView
        ref={webViewRef}
        source={{ html }}
        style={styles.map}
        onMessage={handleMessage}
        javaScriptEnabled
        domStorageEnabled
        originWhitelist={['*']}
      />

      {/* Search overlay */}
      <View style={styles.searchOverlay}>
        <TextInput
          style={styles.searchInput}
          placeholder={t.searchPlace}
          placeholderTextColor="#888"
          value={searchQuery}
          onChangeText={setSearchQuery}
          onSubmitEditing={handleSearch}
          returnKeyType="search"
        />
        <TouchableOpacity style={styles.searchBtn} onPress={handleSearch}>
          <Text style={styles.searchBtnText}>🔍</Text>
        </TouchableOpacity>
      </View>

      {/* Control buttons overlay (bottom-left) */}
      <View style={styles.controlOverlay}>
        <TouchableOpacity
          style={styles.ctrlBtn}
          onPress={() => connection?.rotate('ccw')}>
          <Text style={styles.ctrlText}>CCW</Text>
        </TouchableOpacity>
        <TouchableOpacity
          style={[styles.ctrlBtn, styles.stopBtn]}
          onPress={() => connection?.stop()}>
          <Text style={styles.ctrlText}>{t.stop}</Text>
        </TouchableOpacity>
        <TouchableOpacity
          style={styles.ctrlBtn}
          onPress={() => connection?.rotate('cw')}>
          <Text style={styles.ctrlText}>CW</Text>
        </TouchableOpacity>
      </View>

      {/* GPS button (bottom-right) */}
      <TouchableOpacity style={styles.gpsBtn} onPress={handleGps}>
        <Text style={styles.gpsBtnText}>📍</Text>
      </TouchableOpacity>
    </View>
  );
};

const styles = StyleSheet.create({
  container: {
    flex: 1,
    backgroundColor: '#1a1a2e',
  },
  map: {
    flex: 1,
  },
  searchOverlay: {
    position: 'absolute',
    top: 10,
    left: 10,
    right: 10,
    flexDirection: 'row',
    alignItems: 'center',
  },
  searchInput: {
    flex: 1,
    height: 40,
    backgroundColor: 'rgba(26,26,46,0.9)',
    borderRadius: 8,
    paddingHorizontal: 12,
    color: '#fff',
    fontSize: 14,
    borderWidth: 1,
    borderColor: '#e94560',
  },
  searchBtn: {
    width: 40,
    height: 40,
    marginLeft: 6,
    backgroundColor: 'rgba(233,69,96,0.9)',
    borderRadius: 8,
    justifyContent: 'center',
    alignItems: 'center',
  },
  searchBtnText: {
    fontSize: 18,
  },
  controlOverlay: {
    position: 'absolute',
    bottom: 20,
    left: 10,
    flexDirection: 'row',
    gap: 4,
  },
  ctrlBtn: {
    backgroundColor: 'rgba(26,26,46,0.9)',
    paddingHorizontal: 12,
    paddingVertical: 8,
    borderRadius: 6,
    borderWidth: 1,
    borderColor: '#e94560',
  },
  stopBtn: {
    backgroundColor: 'rgba(233,69,96,0.9)',
  },
  ctrlText: {
    color: '#fff',
    fontSize: 12,
    fontWeight: 'bold',
  },
  gpsBtn: {
    position: 'absolute',
    bottom: 20,
    right: 10,
    width: 44,
    height: 44,
    backgroundColor: 'rgba(26,26,46,0.9)',
    borderRadius: 22,
    justifyContent: 'center',
    alignItems: 'center',
    borderWidth: 1,
    borderColor: '#e94560',
  },
  gpsBtnText: {
    fontSize: 20,
  },
});

export default MapScreen;
