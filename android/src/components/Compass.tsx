import React from 'react';
import { View, StyleSheet } from 'react-native';
import Svg, { Circle, Line, Text as SvgText } from 'react-native-svg';

interface CompassProps {
  currentAz: number;
  currentEl: number;
  targetAz?: number | null;
  size?: number;
}

const Compass: React.FC<CompassProps> = ({
  currentAz,
  currentEl,
  targetAz,
  size = 200,
}) => {
  const cx = 100;
  const cy = 100;
  const needleLen = 78;
  const targetLen = 72;

  // SVG: 0° = right, so rotate -90 to make 0° = top (North)
  const azRad = ((currentAz - 90) * Math.PI) / 180;
  const needleX = cx + needleLen * Math.cos(azRad);
  const needleY = cy + needleLen * Math.sin(azRad);

  let targetX = cx;
  let targetY = cy;
  let showTarget = false;
  if (targetAz != null) {
    const tRad = ((targetAz - 90) * Math.PI) / 180;
    targetX = cx + targetLen * Math.cos(tRad);
    targetY = cy + targetLen * Math.sin(tRad);
    showTarget = true;
  }

  // EL arc (concentric circle at elevation-proportional radius)
  const elRadius = 90 * (1 - currentEl / 90);

  return (
    <View style={[styles.container, { width: size, height: size }]}>
      <Svg viewBox="0 0 200 200" width={size} height={size}>
        {/* Rings */}
        <Circle cx={cx} cy={cy} r={90} fill="none" stroke="#333" strokeWidth={1} />
        <Circle cx={cx} cy={cy} r={60} fill="none" stroke="#222" strokeWidth={1} />
        <Circle cx={cx} cy={cy} r={30} fill="none" stroke="#222" strokeWidth={1} />

        {/* Cardinal labels */}
        <SvgText x={100} y={14} fill="#eee" fontSize={12} textAnchor="middle">
          N
        </SvgText>
        <SvgText x={190} y={104} fill="#eee" fontSize={12} textAnchor="middle">
          E
        </SvgText>
        <SvgText x={100} y={196} fill="#eee" fontSize={12} textAnchor="middle">
          S
        </SvgText>
        <SvgText x={12} y={104} fill="#eee" fontSize={12} textAnchor="middle">
          W
        </SvgText>

        {/* EL circle (green, dashed) */}
        {currentEl > 0 && (
          <Circle
            cx={cx}
            cy={cy}
            r={Math.max(5, elRadius)}
            fill="none"
            stroke="#4ecca3"
            strokeWidth={1.5}
            strokeDasharray="4,3"
            opacity={0.5}
          />
        )}

        {/* Target line (orange) */}
        {showTarget && (
          <Line
            x1={cx}
            y1={cy}
            x2={targetX}
            y2={targetY}
            stroke="#f0a500"
            strokeWidth={2}
            opacity={0.6}
          />
        )}

        {/* AZ needle (red) */}
        <Line
          x1={cx}
          y1={cy}
          x2={needleX}
          y2={needleY}
          stroke="#e94560"
          strokeWidth={3}
        />

        {/* Center dot */}
        <Circle cx={cx} cy={cy} r={4} fill="#e94560" />
      </Svg>
    </View>
  );
};

const styles = StyleSheet.create({
  container: {
    alignItems: 'center',
    justifyContent: 'center',
  },
});

export default Compass;
