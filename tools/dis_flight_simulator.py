#!/usr/bin/env python3
"""
DIS Flight Simulator — 使用 open-dis 库生成飞机飞行数据并通过 DIS 协议以 20Hz 发送。

用法:
    python dis_flight_simulator.py

功能:
    - 从起点经纬高到终点经纬高生成飞行轨迹
    - 飞行路径包含爬升、俯冲、左转、右转等多样化姿态
    - 将经纬高(LLA)转换为ECEF坐标
    - 计算速度、航向角(psi)、俯仰角(theta)、滚转角(phi)
    - 使用 open-dis (opendis.dis7) 库构建 Entity State PDU (IEEE 1278.1-2012)
    - 以20Hz频率通过UDP发送到 127.0.0.1:3001

Unreal项目侧:
    CesiumDISDemoManager 监听UDP 3001端口, 收到Entity State PDU后:
    - 根据EntityType匹配本地StaticMesh/SkeletalMesh
    - 使用 CesiumGlobeAnchor 将ECEF坐标放置到地球上正确位置
    - 使用 ESU 姿态角 (psi/theta/phi) 设置模型朝向
"""

import socket
import time
import math
import argparse
import io

from opendis.dis7 import EntityStatePdu
from opendis.stream import DataOutputStream


# ════════════════════════════════════════════════════════════════════════
#  坐标转换工具
# ════════════════════════════════════════════════════════════════════════

# WGS84 椭球参数
WGS84_A = 6378137.0           # 长半轴 (米)
WGS84_F = 1.0 / 298.257223563  # 扁率
WGS84_B = WGS84_A * (1.0 - WGS84_F)  # 短半轴
WGS84_E2 = 2.0 * WGS84_F - WGS84_F * WGS84_F  # 第一偏心率的平方


def lla_to_ecef(lat_deg, lon_deg, alt):
    """
    经纬高(LLA) → ECEF (Earth-Centered, Earth-Fixed) 坐标。
    """
    lat = math.radians(lat_deg)
    lon = math.radians(lon_deg)

    sin_lat = math.sin(lat)
    cos_lat = math.cos(lat)
    sin_lon = math.sin(lon)
    cos_lon = math.cos(lon)

    N = WGS84_A / math.sqrt(1.0 - WGS84_E2 * sin_lat * sin_lat)

    x = (N + alt) * cos_lat * cos_lon
    y = (N + alt) * cos_lat * sin_lon
    z = (N * (1.0 - WGS84_E2) + alt) * sin_lat

    return (x, y, z)


def ecef_to_enu(ecef, ref_lat_deg, ref_lon_deg, ref_alt):
    """ECEF → ENU (East-North-Up) 局部坐标。"""
    ref_lat = math.radians(ref_lat_deg)
    ref_lon = math.radians(ref_lon_deg)

    sin_lat = math.sin(ref_lat)
    cos_lat = math.cos(ref_lat)
    sin_lon = math.sin(ref_lon)
    cos_lon = math.cos(ref_lon)

    ref_ecef = lla_to_ecef(ref_lat_deg, ref_lon_deg, ref_alt)
    dx = ecef[0] - ref_ecef[0]
    dy = ecef[1] - ref_ecef[1]
    dz = ecef[2] - ref_ecef[2]

    east  = -sin_lon * dx + cos_lon * dy
    north = -sin_lat * cos_lon * dx - sin_lat * sin_lon * dy + cos_lat * dz
    up    =  cos_lat * cos_lon * dx + cos_lat * sin_lon * dy + sin_lat * dz

    return (east, north, up)


def normalize_angle(angle_rad):
    """将角度归一化到 [-pi, pi]。"""
    while angle_rad > math.pi:
        angle_rad -= 2.0 * math.pi
    while angle_rad < -math.pi:
        angle_rad += 2.0 * math.pi
    return angle_rad


# ════════════════════════════════════════════════════════════════════════
#  使用 open-dis 构建 Entity State PDU (IEEE 1278.1-2012)
# ════════════════════════════════════════════════════════════════════════

def build_entity_state_pdu(
    site=1,
    application=1,
    entity=1,
    force_id=1,          # 1=Friendly
    ecef_x=0.0,
    ecef_y=0.0,
    ecef_z=0.0,
    vel_x=0.0,
    vel_y=0.0,
    vel_z=0.0,
    psi=0.0,             # 航向角 (弧度), 0=北, 顺时针正
    theta=0.0,           # 俯仰角 (弧度), 正=机头上仰
    phi=0.0,             # 滚转角 (弧度), 正=右翼下倾
    marking="F22",
    exercise_id=1,
    timestamp=0,
):
    """使用 open-dis 库构建 DIS v7 Entity State PDU (Type 1)。"""
    pdu = EntityStatePdu()

    # PDU Header
    pdu.protocolVersion = 7
    pdu.exerciseID = exercise_id
    pdu.timestamp = timestamp

    # Entity ID
    pdu.entityID.simulationAddress.site = site
    pdu.entityID.simulationAddress.application = application
    pdu.entityID.entityNumber = entity

    # Force ID
    pdu.forceId = force_id

    # Entity Type (平台/空中/战斗机)
    pdu.entityType.entityKind = 1    # Platform
    pdu.entityType.domain = 2        # Air
    pdu.entityType.country = 0       # Default
    pdu.entityType.category = 1      # Fighter
    pdu.entityType.subcategory = 1
    pdu.entityType.specific = 1
    pdu.entityType.extra = 0

    # Alternate Entity Type
    pdu.alternativeEntityType.entityKind = 1
    pdu.alternativeEntityType.domain = 2
    pdu.alternativeEntityType.country = 0
    pdu.alternativeEntityType.category = 1
    pdu.alternativeEntityType.subcategory = 1
    pdu.alternativeEntityType.specific = 1
    pdu.alternativeEntityType.extra = 0

    # Entity Linear Velocity (ECEF, m/s)
    pdu.entityLinearVelocity.x = float(vel_x)
    pdu.entityLinearVelocity.y = float(vel_y)
    pdu.entityLinearVelocity.z = float(vel_z)

    # Entity Location (ECEF, meters, double64)
    pdu.entityLocation.x = float(ecef_x)
    pdu.entityLocation.y = float(ecef_y)
    pdu.entityLocation.z = float(ecef_z)

    # Entity Orientation (Euler angles, radians)
    pdu.entityOrientation.psi = float(psi)
    pdu.entityOrientation.theta = float(theta)
    pdu.entityOrientation.phi = float(phi)

    # Entity Appearance
    pdu.entityAppearance = 0

    # Dead Reckoning Parameters
    pdu.deadReckoningParameters.deadReckoningAlgorithm = 2
    pdu.deadReckoningParameters.parameters = [0] * 15
    pdu.deadReckoningParameters.entityLinearAcceleration.x = 0.0
    pdu.deadReckoningParameters.entityLinearAcceleration.y = 0.0
    pdu.deadReckoningParameters.entityLinearAcceleration.z = 0.0
    pdu.deadReckoningParameters.entityAngularVelocity.x = 0.0
    pdu.deadReckoningParameters.entityAngularVelocity.y = 0.0
    pdu.deadReckoningParameters.entityAngularVelocity.z = 0.0

    # Entity Marking (11 bytes ASCII)
    pdu.marking.characterSet = 1
    marking_chars = [ord(c) for c in marking[:11].ljust(11, '\x00')]
    pdu.marking.characters = marking_chars

    # Capabilities
    pdu.capabilities = 0

    # 序列化
    buf = io.BytesIO()
    stream = DataOutputStream(buf)
    pdu.serialize(stream)
    data = buf.getvalue()

    return data


# ════════════════════════════════════════════════════════════════════════
#  飞行轨迹生成（多元化姿态）
# ════════════════════════════════════════════════════════════════════════

def generate_flight_path(
    start_lat, start_lon, start_alt,
    end_lat, end_lon, end_alt,
    duration_sec=60.0,
    rate_hz=20,
    maneuver_intensity=1.0,
):
    """
    生成从起点到终点的飞行轨迹，包含爬升、俯冲、左转、右转等多样化姿态。

    飞行阶段:
      Phase 1 (0-25%):   爬升 + 右转
      Phase 2 (25-50%):  巡航 + 左转
      Phase 3 (50-75%):  俯冲 + 右转
      Phase 4 (75-100%): 拉平 + 直飞进场

    参数:
        maneuver_intensity: 机动强度系数 (0.0=直线飞行, 1.0=标准机动, 2.0=激烈机动)

    返回:
        list of dict, 每个元素包含 ecef, velocity, psi, theta, phi, lat, lon, alt, progress
    """
    num_points = int(duration_sec * rate_hz)
    dt = 1.0 / rate_hz

    # 基础航向角（从起点到终点的罗盘航向）
    base_heading = math.atan2(
        end_lon - start_lon,
        end_lat - start_lat
    )  # 弧度, 0=北, 顺时针正

    # 基础航向的法向量方向（用于横向偏移）
    perp_heading = base_heading + math.pi / 2.0

    # 总水平距离 (近似, 度→公里)
    total_lat_dist = (end_lat - start_lat)
    total_lon_dist = (end_lon - start_lon)
    total_horizontal_deg = math.sqrt(total_lat_dist**2 + total_lon_dist**2)

    # 横向偏移幅度 (经纬度) — 机动强度×距离比例
    lateral_amp_deg = total_horizontal_deg * 0.15 * maneuver_intensity
    # 高度变化幅度
    alt_amp = 3000.0 * maneuver_intensity  # ±3000m 变化

    # 生成 LLA 轨迹点 (带机动偏移)
    lla_points = []
    for i in range(num_points + 1):
        t = i / num_points if num_points > 0 else 1.0

        # 基础线性插值
        base_lat = start_lat + (end_lat - start_lat) * t
        base_lon = start_lon + (end_lon - start_lon) * t
        base_alt = start_alt + (end_alt - start_alt) * t

        # ── 横向偏移 (S形转弯) ──
        # 使用 2 个正弦波叠加产生 S 形路径
        lateral_offset_deg = lateral_amp_deg * (
            math.sin(2.0 * math.pi * t * 2.0) * 0.6 +  # 主波: 2个完整S弯
            math.sin(2.0 * math.pi * t * 4.0) * 0.15    # 次波: 细微抖动
        )

        # 将横向偏移投影到经纬度
        lat_offset = lateral_offset_deg * math.cos(perp_heading)
        lon_offset = lateral_offset_deg * math.sin(perp_heading)

        # ── 高度变化 (爬升-俯冲-爬升) ──
        # Phase 1: 爬升 (0-25%)
        # Phase 2: 巡航微降 (25-50%)
        # Phase 3: 俯冲 (50-75%)
        # Phase 4: 拉平进场 (75-100%)
        alt_offset = alt_amp * (
            math.sin(2.0 * math.pi * t * 1.5) * 0.5 +  # 主波: 爬升-俯冲
            math.sin(2.0 * math.pi * t * 3.0) * 0.1     # 次波: 细微高度变化
        )

        lat = base_lat + lat_offset
        lon = base_lon + lon_offset
        alt = base_alt + alt_offset

        lla_points.append((lat, lon, alt))

    # 计算每个点的 ECEF 坐标、速度、姿态角
    path_data = []
    prev_psi = 0.0

    for i in range(num_points + 1):
        lat, lon, alt = lla_points[i]
        ecef = lla_to_ecef(lat, lon, alt)

        # 计算速度 (ECEF): 使用中心差分
        if i < num_points:
            next_lat, next_lon, next_alt = lla_points[i + 1]
            next_ecef = lla_to_ecef(next_lat, next_lon, next_alt)
            vx = (next_ecef[0] - ecef[0]) / dt
            vy = (next_ecef[1] - ecef[1]) / dt
            vz = (next_ecef[2] - ecef[2]) / dt
        else:
            prev_lat, prev_lon, prev_alt = lla_points[i - 1] if i > 0 else lla_points[i]
            prev_ecef = lla_to_ecef(prev_lat, prev_lon, prev_alt)
            vx = (ecef[0] - prev_ecef[0]) / dt
            vy = (ecef[1] - prev_ecef[1]) / dt
            vz = (ecef[2] - prev_ecef[2]) / dt

        velocity = (vx, vy, vz)

        # 将 ECEF 速度转换到当前点的 ENU 局部坐标系
        east, north, up = ecef_to_enu(
            (ecef[0] + vx, ecef[1] + vy, ecef[2] + vz),
            lat, lon, alt
        )

        # 航向角 psi: 0=北, 顺时针正 (DIS 标准罗盘航向)
        psi = math.atan2(east, north)

        # 俯仰角 theta: 正=机头上仰
        horizontal_speed = math.sqrt(east**2 + north**2)
        if horizontal_speed > 0.01:
            theta = math.atan2(up, horizontal_speed)
        else:
            theta = 0.0

        # 限制俯仰角范围 (±30度)
        max_pitch = math.radians(30.0)
        theta = max(-max_pitch, min(max_pitch, theta))

        # 滚转角 phi: 根据航向变化率计算 (协调转弯)
        # 航向变化率 dpsi/dt
        if i > 0:
            dpsi = normalize_angle(psi - prev_psi)
            turn_rate = dpsi / dt  # 弧度/秒
        else:
            turn_rate = 0.0

        # 滚转角 ≈ atan(turn_rate * speed / g)
        # 协调转弯: phi = atan(v * omega / g)
        g = 9.80665
        speed = math.sqrt(vx**2 + vy**2 + vz**2)
        if speed > 1.0 and abs(turn_rate) > 0.001:
            phi = math.atan(turn_rate * speed / g)
        else:
            phi = 0.0

        # 限制滚转角范围 (±60度)
        max_roll = math.radians(60.0)
        phi = max(-max_roll, min(max_roll, phi))

        prev_psi = psi

        path_data.append({
            'ecef': ecef,
            'velocity': velocity,
            'psi': psi,
            'theta': theta,
            'phi': phi,
            'lat': lat,
            'lon': lon,
            'alt': alt,
            'progress': i / num_points if num_points > 0 else 1.0,
        })

    return path_data


# ════════════════════════════════════════════════════════════════════════
#  主发送循环
# ════════════════════════════════════════════════════════════════════════

def run_simulator(
    start_lat, start_lon, start_alt,
    end_lat, end_lon, end_alt,
    host='127.0.0.1',
    port=3001,
    rate_hz=20,
    duration_sec=60.0,
    loop=True,
    marking='F22',
    site=1,
    application=1,
    entity=1,
    speed_ms=100.0,
    maneuver_intensity=1.0,
):
    """运行DIS飞行模拟器, 以指定频率发送Entity State PDU。"""
    start_ecef = lla_to_ecef(start_lat, start_lon, start_alt)
    end_ecef = lla_to_ecef(end_lat, end_lon, end_alt)
    total_dist = math.sqrt(
        (end_ecef[0] - start_ecef[0])**2 +
        (end_ecef[1] - start_ecef[1])**2 +
        (end_ecef[2] - start_ecef[2])**2
    )

    if speed_ms > 0:
        duration_sec = total_dist / speed_ms

    print(f"[DIS Flight Simulator] 初始化... (open-dis v7)")
    print(f"  起点: lat={start_lat}, lon={start_lon}, alt={start_alt}m")
    print(f"  终点: lat={end_lat}, lon={end_lon}, alt={end_alt}m")
    print(f"  总距离: {total_dist/1000:.2f} km")
    print(f"  飞行速度: {speed_ms:.1f} m/s ({speed_ms*3.6:.1f} km/h)")
    print(f"  飞行时长: {duration_sec:.1f}s, 发送频率: {rate_hz}Hz")
    print(f"  机动强度: {maneuver_intensity:.1f}x")
    print(f"  目标: {host}:{port}")
    print(f"  标识: marking='{marking}', entity={site}:{application}:{entity}")

    print(f"[DIS Flight Simulator] 生成飞行轨迹 (含爬升/俯冲/转弯)...")
    path_data = generate_flight_path(
        start_lat, start_lon, start_alt,
        end_lat, end_lon, end_alt,
        duration_sec=duration_sec,
        rate_hz=rate_hz,
        maneuver_intensity=maneuver_intensity,
    )
    print(f"  共 {len(path_data)} 个数据点")

    avg_speed = total_dist / duration_sec if duration_sec > 0 else 0
    print(f"  平均速度: {avg_speed:.1f} m/s ({avg_speed*3.6:.1f} km/h)")

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    dt = 1.0 / rate_hz
    iteration = 0

    print(f"[DIS Flight Simulator] 开始发送数据 (Ctrl+C 停止)...")

    try:
        while True:
            for i, point in enumerate(path_data):
                t_start = time.time()

                ecef = point['ecef']
                vel = point['velocity']

                dis_timestamp = int((time.time() % 3600) / 3600 * 0x7FFFFFFF)

                pdu_data = build_entity_state_pdu(
                    site=site,
                    application=application,
                    entity=entity,
                    force_id=1,
                    ecef_x=ecef[0],
                    ecef_y=ecef[1],
                    ecef_z=ecef[2],
                    vel_x=vel[0],
                    vel_y=vel[1],
                    vel_z=vel[2],
                    psi=point['psi'],
                    theta=point['theta'],
                    phi=point['phi'],
                    marking=marking,
                    timestamp=dis_timestamp,
                )

                sock.sendto(pdu_data, (host, port))

                iteration += 1
                if iteration % 20 == 0:
                    speed = math.sqrt(vel[0]**2 + vel[1]**2 + vel[2]**2)
                    print(f"  [{iteration:5d}] progress={point['progress']*100:5.1f}%  "
                          f"lat={point['lat']:.6f} lon={point['lon']:.6f} alt={point['alt']:.0f}m  "
                          f"psi={math.degrees(point['psi']):6.1f}° "
                          f"theta={math.degrees(point['theta']):+5.1f}° "
                          f"phi={math.degrees(point['phi']):+5.1f}°  "
                          f"speed={speed:.1f}m/s  "
                          f"pdu={len(pdu_data)}B")

                elapsed = time.time() - t_start
                sleep_time = dt - elapsed
                if sleep_time > 0:
                    time.sleep(sleep_time)

            if not loop:
                break

            print(f"[DIS Flight Simulator] 循环 #{iteration // len(path_data)} 完成, 重新开始...")

    except KeyboardInterrupt:
        print(f"\n[DIS Flight Simulator] 已停止 (共发送 {iteration} 个PDU)")
    finally:
        sock.close()


# ════════════════════════════════════════════════════════════════════════
#  命令行入口
# ════════════════════════════════════════════════════════════════════════

def main():
    parser = argparse.ArgumentParser(
        description='DIS Flight Simulator - 使用open-dis库生成飞机飞行数据并以DIS协议发送',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
示例:
  python dis_flight_simulator.py
  python dis_flight_simulator.py --start-lat 39.9 --start-lon 116.4 --start-alt 10000 --end-lat 31.2 --end-lon 121.5 --end-alt 10000
  python dis_flight_simulator.py --speed 100 --rate 20 --marking F22
  python dis_flight_simulator.py --speed 200 --no-loop
  python dis_flight_simulator.py --duration 120 --speed 0
  python dis_flight_simulator.py --maneuver 2.0  (激烈机动)
  python dis_flight_simulator.py --maneuver 0.0  (直线飞行)
        """
    )

    parser.add_argument('--start-lat', type=float, default=39.9042,
                        help='起点纬度 (度), 默认: 北京 39.9042')
    parser.add_argument('--start-lon', type=float, default=116.4074,
                        help='起点经度 (度), 默认: 北京 116.4074')
    parser.add_argument('--start-alt', type=float, default=10000.0,
                        help='起点高度 (米), 默认: 10000')
    parser.add_argument('--end-lat', type=float, default=31.2304,
                        help='终点纬度 (度), 默认: 上海 31.2304')
    parser.add_argument('--end-lon', type=float, default=121.4737,
                        help='终点经度 (度), 默认: 上海 121.4737')
    parser.add_argument('--end-alt', type=float, default=10000.0,
                        help='终点高度 (米), 默认: 10000')
    parser.add_argument('--host', type=str, default='127.0.0.1',
                        help='目标主机, 默认: 127.0.0.1')
    parser.add_argument('--port', type=int, default=3001,
                        help='目标端口, 默认: 3001 (DIS标准端口)')
    parser.add_argument('--rate', type=int, default=20,
                        help='发送频率 (Hz), 默认: 20')
    parser.add_argument('--duration', type=float, default=0.0,
                        help='飞行时长 (秒), 默认: 0=根据速度自动计算')
    parser.add_argument('--speed', type=float, default=100.0,
                        help='飞行速度 (m/s), 默认: 100')
    parser.add_argument('--marking', type=str, default='F22',
                        help='DIS实体标识字符串, 默认: F22')
    parser.add_argument('--site', type=int, default=1, help='DIS Site ID')
    parser.add_argument('--application', type=int, default=1, help='DIS Application ID')
    parser.add_argument('--entity', type=int, default=1, help='DIS Entity ID')
    parser.add_argument('--no-loop', action='store_true',
                        help='不循环播放 (只播放一次)')
    parser.add_argument('--maneuver', type=float, default=1.0,
                        help='机动强度系数 (0.0=直线, 1.0=标准, 2.0=激烈), 默认: 1.0')

    args = parser.parse_args()

    run_simulator(
        start_lat=args.start_lat,
        start_lon=args.start_lon,
        start_alt=args.start_alt,
        end_lat=args.end_lat,
        end_lon=args.end_lon,
        end_alt=args.end_alt,
        host=args.host,
        port=args.port,
        rate_hz=args.rate,
        duration_sec=args.duration if args.duration > 0 else 60.0,
        loop=not args.no_loop,
        marking=args.marking,
        site=args.site,
        application=args.application,
        entity=args.entity,
        speed_ms=args.speed,
        maneuver_intensity=args.maneuver,
    )


if __name__ == '__main__':
    main()
