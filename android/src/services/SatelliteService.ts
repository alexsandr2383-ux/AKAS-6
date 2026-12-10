import * as satellite from 'satellite.js';

export interface SatelliteData {
  name: string;
  satrec: satellite.SatRec;
  lat: number;
  lon: number;
  alt: number;
  az: number;
  el: number;
}

export interface SatGroup {
  key: string;
  label: string;
}

export const SAT_GROUPS: SatGroup[] = [
  { key: 'amateur', label: 'satAmateur' },
  { key: 'stations', label: 'satStations' },
  { key: 'visual', label: 'satBrightest' },
  { key: 'weather', label: 'satWeather' },
  { key: 'starlink', label: 'Starlink' },
  { key: 'gps-ops', label: 'GPS' },
  { key: 'geo', label: 'satGeo' },
];

export async function loadTLE(group: string): Promise<SatelliteData[]> {
  const url = `https://celestrak.org/NORAD/elements/gp.php?GROUP=${group}&FORMAT=tle`;
  const resp = await fetch(url);
  const text = await resp.text();
  return parseTLE(text);
}

function parseTLE(text: string): SatelliteData[] {
  const lines = text.trim().split('\n').map((l) => l.trim());
  const sats: SatelliteData[] = [];
  for (let i = 0; i + 2 < lines.length; i += 3) {
    if (!lines[i + 1].startsWith('1') || !lines[i + 2].startsWith('2')) continue;
    try {
      const satrec = satellite.twoline2satrec(lines[i + 1], lines[i + 2]);
      sats.push({ name: lines[i], satrec, lat: 0, lon: 0, alt: 0, az: 0, el: 0 });
    } catch {}
  }
  return sats;
}

export function updateSatPosition(
  sat: SatelliteData,
  observerLat: number,
  observerLon: number,
  date: Date = new Date(),
): SatelliteData {
  const posVel = satellite.propagate(sat.satrec, date);
  if (!posVel.position || typeof posVel.position === 'boolean') return sat;

  const gmst = satellite.gstime(date);
  const geo = satellite.eciToGeodetic(posVel.position as satellite.EciVec3<number>, gmst);
  const latDeg = satellite.degreesLat(geo.latitude);
  const lonDeg = satellite.degreesLong(geo.longitude);
  const altKm = geo.height;

  const obsGeo = {
    longitude: (observerLon * Math.PI) / 180,
    latitude: (observerLat * Math.PI) / 180,
    height: 0,
  };
  const ecf = satellite.eciToEcf(posVel.position as satellite.EciVec3<number>, gmst);
  const look = satellite.ecfToLookAngles(obsGeo, ecf);

  return {
    ...sat,
    lat: latDeg,
    lon: lonDeg,
    alt: altKm * 1000,
    az: (look.azimuth * 180) / Math.PI,
    el: (look.elevation * 180) / Math.PI,
  };
}

// Celestial body calculations

export interface CelestialBody {
  name: string;
  symbol: string;
  ra?: number;
  dec?: number;
}

export const CELESTIAL_BODIES: CelestialBody[] = [
  { name: 'Sun', symbol: '☀' },
  { name: 'Moon', symbol: '☽' },
  { name: 'Mercury', symbol: '☿' },
  { name: 'Venus', symbol: '♀' },
  { name: 'Mars', symbol: '♂' },
  { name: 'Jupiter', symbol: '♃' },
  { name: 'Saturn', symbol: '♄' },
  { name: 'Polaris', symbol: '★', ra: 37.9542, dec: 89.2641 },
  { name: 'Sirius', symbol: '★', ra: 101.287, dec: -16.7161 },
  { name: 'Betelgeuse', symbol: '★', ra: 88.793, dec: 7.407 },
  { name: 'Vega', symbol: '★', ra: 279.235, dec: 38.784 },
  { name: 'Arcturus', symbol: '★', ra: 213.915, dec: 19.182 },
];

function raDecToAzEl(
  ra: number,
  dec: number,
  date: Date,
  lat: number,
  lon: number,
): { az: number; el: number } {
  const JD = date.getTime() / 86400000 + 2440587.5;
  const T = (JD - 2451545.0) / 36525;
  const GMST =
    (280.46061837 + 360.98564736629 * (JD - 2451545.0) + 0.000387933 * T * T) % 360;
  const LST = ((GMST + lon) * Math.PI) / 180;
  const HA = LST - ra;
  const latRad = (lat * Math.PI) / 180;

  const alt = Math.asin(
    Math.sin(dec) * Math.sin(latRad) + Math.cos(dec) * Math.cos(latRad) * Math.cos(HA),
  );
  const az = Math.atan2(
    -Math.cos(dec) * Math.sin(HA),
    Math.sin(dec) * Math.cos(latRad) - Math.cos(dec) * Math.sin(latRad) * Math.cos(HA),
  );
  return {
    az: (((az * 180) / Math.PI) + 360) % 360,
    el: (alt * 180) / Math.PI,
  };
}

function computeSunPosition(date: Date, lat: number, lon: number) {
  const JD = date.getTime() / 86400000 + 2440587.5;
  const n = JD - 2451545.0;
  const L = (280.46 + 0.9856474 * n) % 360;
  const g = (((357.528 + 0.9856003 * n) % 360) * Math.PI) / 180;
  const lambda =
    ((L + 1.915 * Math.sin(g) + 0.02 * Math.sin(2 * g)) * Math.PI) / 180;
  const epsilon = (23.439 * Math.PI) / 180;
  const ra = Math.atan2(Math.cos(epsilon) * Math.sin(lambda), Math.cos(lambda));
  const dec = Math.asin(Math.sin(epsilon) * Math.sin(lambda));
  return raDecToAzEl(ra, dec, date, lat, lon);
}

function computeMoonPosition(date: Date, lat: number, lon: number) {
  const JD = date.getTime() / 86400000 + 2440587.5;
  const T = (JD - 2451545.0) / 36525;
  const L0 = (218.316 + 481267.8813 * T) % 360;
  const M = (((134.963 + 477198.8676 * T) % 360) * Math.PI) / 180;
  const F = (((93.272 + 483202.0175 * T) % 360) * Math.PI) / 180;
  const lonRad = ((L0 + 6.289 * Math.sin(M)) * Math.PI) / 180;
  const latRad = ((5.128 * Math.sin(F)) * Math.PI) / 180;
  const epsilon = (23.439 * Math.PI) / 180;
  const ra = Math.atan2(
    Math.sin(lonRad) * Math.cos(epsilon) - Math.tan(latRad) * Math.sin(epsilon),
    Math.cos(lonRad),
  );
  const dec = Math.asin(
    Math.sin(latRad) * Math.cos(epsilon) +
      Math.cos(latRad) * Math.sin(epsilon) * Math.sin(lonRad),
  );
  return raDecToAzEl(ra, dec, date, lat, lon);
}

function computePlanetPosition(name: string, date: Date, lat: number, lon: number) {
  const JD = date.getTime() / 86400000 + 2440587.5;
  const T = (JD - 2451545.0) / 36525;

  const planets: Record<string, { L: number; a: number; e: number; i: number; node: number; peri: number }> = {
    Mercury: { L: 252.251 + 149472.6746 * T, a: 0.387, e: 0.2056, i: 7.005, node: 48.331, peri: 77.456 },
    Venus: { L: 181.98 + 58517.8157 * T, a: 0.723, e: 0.0068, i: 3.394, node: 76.68, peri: 131.564 },
    Mars: { L: 355.433 + 19140.2993 * T, a: 1.524, e: 0.0934, i: 1.85, node: 49.558, peri: 336.06 },
    Jupiter: { L: 34.351 + 3034.9057 * T, a: 5.203, e: 0.0484, i: 1.303, node: 100.464, peri: 14.331 },
    Saturn: { L: 50.077 + 1222.1138 * T, a: 9.537, e: 0.0542, i: 2.489, node: 113.666, peri: 93.057 },
  };

  const p = planets[name];
  if (!p) return { az: 0, el: -90 };

  const Le = (100.464 + 36000.7698 * T) % 360;
  const Me = (((357.529 + 35999.0503 * T) % 360) * Math.PI) / 180;
  const Ce = 1.915 * Math.sin(Me) + 0.02 * Math.sin(2 * Me);
  const earthLon = ((Le + Ce) * Math.PI) / 180;
  const earthR = 1.00014 - 0.01671 * Math.cos(Me) - 0.00014 * Math.cos(2 * Me);

  const Mp = (((p.L - p.peri) % 360) * Math.PI) / 180;
  const Cp =
    ((2 * p.e * Math.sin(Mp) + 1.25 * p.e * p.e * Math.sin(2 * Mp)) * 180) / Math.PI;
  const planetLon = (((p.L + Cp) % 360) * Math.PI) / 180;
  const planetR =
    (p.a * (1 - p.e * p.e)) / (1 + p.e * Math.cos(Mp + (Cp * Math.PI) / 180));

  const x = planetR * Math.cos(planetLon) - earthR * Math.cos(earthLon);
  const y = planetR * Math.sin(planetLon) - earthR * Math.sin(earthLon);
  const z =
    planetR *
    Math.sin((p.i * Math.PI) / 180) *
    Math.sin(planetLon - (p.node * Math.PI) / 180);

  const epsilon = (23.439 * Math.PI) / 180;
  const ecLon = Math.atan2(y, x);
  const ecLat = Math.atan2(z, Math.sqrt(x * x + y * y));

  const ra = Math.atan2(
    Math.sin(ecLon) * Math.cos(epsilon) - Math.tan(ecLat) * Math.sin(epsilon),
    Math.cos(ecLon),
  );
  const dec = Math.asin(
    Math.sin(ecLat) * Math.cos(epsilon) +
      Math.cos(ecLat) * Math.sin(epsilon) * Math.sin(ecLon),
  );

  return raDecToAzEl(ra, dec, date, lat, lon);
}

export function computeCelestialPosition(
  body: CelestialBody,
  date: Date,
  lat: number,
  lon: number,
): { az: number; el: number } {
  if (body.name === 'Sun') return computeSunPosition(date, lat, lon);
  if (body.name === 'Moon') return computeMoonPosition(date, lat, lon);
  if (body.ra !== undefined && body.dec !== undefined) {
    const ra = (body.ra * Math.PI) / 180;
    const dec = (body.dec * Math.PI) / 180;
    return raDecToAzEl(ra, dec, date, lat, lon);
  }
  return computePlanetPosition(body.name, date, lat, lon);
}

// Geo calculations
export function calcBearing(
  lat1: number,
  lon1: number,
  lat2: number,
  lon2: number,
): number {
  const dLon = ((lon2 - lon1) * Math.PI) / 180;
  const la1 = (lat1 * Math.PI) / 180;
  const la2 = (lat2 * Math.PI) / 180;
  const y = Math.sin(dLon) * Math.cos(la2);
  const x =
    Math.cos(la1) * Math.sin(la2) - Math.sin(la1) * Math.cos(la2) * Math.cos(dLon);
  return (((Math.atan2(y, x) * 180) / Math.PI) + 360) % 360;
}

export function haversine(
  lat1: number,
  lon1: number,
  lat2: number,
  lon2: number,
): number {
  const R = 6371000;
  const dLat = ((lat2 - lat1) * Math.PI) / 180;
  const dLon = ((lon2 - lon1) * Math.PI) / 180;
  const a =
    Math.sin(dLat / 2) ** 2 +
    Math.cos((lat1 * Math.PI) / 180) *
      Math.cos((lat2 * Math.PI) / 180) *
      Math.sin(dLon / 2) ** 2;
  return R * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
}
