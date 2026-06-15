@0x9db157816b4a9a38;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::sensor");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";
using StdGeometry = import "/ad_msg_idl/std_msgs/geometry.capnp";

enum SensorQuality {
    invalid @0;   # sensor offline
    bad @1;       # sensor online, but can not use
    downgrade @2; # have issue, but can work
    perfect @3;   # running well, nothing happend
}
struct DualAntennaHeading {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Frame actual timestamp ns (or closest actual time)
    actualTimeNs @1 :UInt64;

    # Sensor quality
    status @2 :SensorQuality;

    # For status debug
    statusInfo @3 :Text;

    # The heading is the angle from True North of the primary antenna to
    # secondary antenna vector in clockwise direction, in degrees (0 to 359.999)
    heading @4 :Float32;
    # heading standard deviation in degrees
    headingStdDev @5 :Float32;

    # pitch angle in degrees (+-90)
    pitch @6 :Float32;
    # pitch standard deviation in degrees
    pitchStdDev @7 :Float32;
}

struct Gnss {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Frame actual timestamp ns (or closest actual time)
    actualTimeNs @1 :UInt64;

    # Sensor quality
    status @2 :SensorQuality;
    # For status debug
    statusInfo @3 :Text;

    # NMEA-0183
    nmeaGga @4 :Text;
    nmeaRmc @5 :Text;

    # Longitude in degrees, ranging from -180 to 180
    longitude @6 :Float64;
    # Latitude in degrees, ranging from -90 to 90
    latitude @7 :Float64;
    # WGS-84 ellipsoid height in meters
    altitude @8 :Float64;

    # East/north/up in meters
    positionStdDev @9 :StdGeometry.Point;
    # East/north/up in meters per second
    linearVelocity @10 :StdGeometry.Vector3;
    # East/north/up in meters per second
    linearVelocityStdDev @11 :StdGeometry.Vector3;

    # Number of satellites in position solution
    numSats @12 :UInt32;
}

struct Imu {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Frame actual timestamp ns (or closest actual time)
    actualTimeNs @1 :UInt64;

    status @2 :SensorQuality;

    # For status debug
    statusInfo @3 :Text;

    # Linear acceleration of the IMU in the Vehicle reference frame
    # x for Forward, y for Left, z for Up
    # in meters per power second (m/s^2)
    accelX @4 :Float32;
    accelY @5 :Float32;
    accelZ @6 :Float32;

    # Angular velocity of the IMU in the Vehicle reference frame
    # x across Forward axes, y across Left axes, z across Up axes
    # in radians per second (rad/s)
    gyroX @7 :Float32;
    gyroY @8 :Float32;
    gyroZ @9 :Float32;
}

struct Ins {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Frame actual timestamp ns (or closest actual time)
    actualTimeNs @1 :UInt64;

    status @2 :SensorQuality;

    # For status debug
    statusInfo @3 :Text;

    # Longitude in degrees, ranging from -180 to 180
    longitude @4 :Float64;
    # Latitude in degrees, ranging from -90 to 90
    latitude @5 :Float64;
    # WGS-84 ellipsoid height in meters
    altitude @6 :Float64;

    # East/north/up std in meters
    positionStdDev @7 :StdGeometry.Vector3;

    # Right-handed rotation from local level around y‑axis, in radius.
    roll @8 :Float64;
    # Right-handed rotation from local level around x‑axis, in radius.
    pitch @9 :Float64;
    # Left-handed rotation around z-axis clockwise from North, in radius.
    yaw @10 :Float64;

    # roll/pitch/yaw std in radius
    attitudeStdDev @11 :StdGeometry.Vector3;

    # Linear velocity of the IMU in the Vehicle reference frame
    # x for Forward, y for Left, z for Up, in meters per second
    linearVelocity @12 :StdGeometry.Vector3;

    # East/north/up linear velocity std in meters per second
    linearVelocityStdDev @13 :StdGeometry.Vector3;
}

struct RadarConti {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Frame actual timestamp ns (first can receive time)
    actualTimeNs @1 :UInt64;

    # Sensor fault
    busFault @2 :UInt32;
    # For status debug
    statusInfo @3 :Text;

    # Radar cluster or object array
    # Make empty if sensor unsupported
    clusterList @4 :List(RadarContiCluster);
    objectList @5 :List(RadarContiObject);
}

struct RadarContiCluster {
    # Basic CAN frame receive timestamp ns
    recvTimeNs @0 :UInt64;

    # Radar cluster basic info
    trackId @1 :UInt32;
    distanceLong @2 :Float32; # point of the cluster (in meter)
    distanceLat @3 :Float32;
    velocityLong @4 :Float32; # velocity of the cluster (in m/s)
    velocityLat @5 :Float32;
    rcs @6 :Float32; # radar cross section (in dBm^2)
    dynamicPropEnum @7 :UInt32; # dynamic property of the cluster indicating

    # Radar cluster quality info
    qualityVaild @8 :Bool;
    distanceLongRms @9 :Float32; # standard deviation (in meter)
    distanceLatRms @10 :Float32;
    velocityLongRms @11 :Float32; # m/s
    velocityLatRms @12 :Float32;
    clusterPdh0 @13 :Float32; # false alarm probability of cluster (in 0-1)
    ambigStateEnum @14 :UInt32; # state of doppler (radial velocity) ambiguity solution
    invalidStateEnum @15 :UInt32; # state of cluster validity state
}

struct RadarContiObject {
    # Basic CAN frame receive timestamp ns
    recvTimeNs @0 :UInt64;

    # Radar object basic info
    trackId @1 :UInt32;
    distanceLong @2 :Float32; # center point of the object (in meter)
    distanceLat @3 :Float32;
    velocityLong @4 :Float32; # velocity of the object (in m/s)
    velocityLat @5 :Float32;
    rcs @6 :Float32; # radar cross section (in dBm^2)
    dynamicPropEnum @7 :UInt32; # dynamic property of the object indicating

    # Radar object quality info
    qualityVaild @8 :Bool;
    distanceLongRms @9 :Float32; # standard deviation (in meter)
    distanceLatRms @10 :Float32;
    velocityLongRms @11 :Float32; # m/s
    velocityLatRms @12 :Float32;
    accelLongRms @13 :Float32; # m/s^2
    accelLatRms @14 :Float32;
    orientationRms @15 :Float32; # radius
    probOfExist @16 :Float32;   # 0-1
    measurementStateEnum @17 :UInt32;

    # Radar object extend info
    extendVaild @18 :Bool;
    accelLong @19 :Float32; # acceleration of the object (in m/s^2)
    accelLat @20 :Float32;
    orientation @21 :Float32; # yaw of the object orientation angel (in radius)
    length @22 :Float32;
    width @23 :Float32;
    objectTypeEnum @24 :UInt32;
}

struct RadarEsr {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Frame actual timestamp ns (first can receive time)
    actualTimeNs @1 :UInt64;

    # Sensor fault
    busFault @2 :UInt32;
    # For status debug
    statusInfo @3 :Text;

    # Radar object array
    objectList @4 :List(RadarEsrObject);
}

struct RadarEsrObject {
    # CAN frame receive timestamp ns
    recvTimeNs @0 :UInt64;

    # CAN frame lost flag
    objectVaild @1 :Bool;

    # ESR Track Msg
    trackId @2 :UInt32;
    trackLatRate @3 :Float32;
    trackGroupChanged @4 :Bool;
    trackStatus @5 :UInt32;
    trackAngle @6 :Float32;
    trackRange @7 :Float32;
    trackBridgeObject @8 :Bool;
    trackRollingCount @9 :Bool;
    trackWidth @10 :Float32;
    trackRangeAccel @11 :Float32;
    trackMedRangeMode @12 :UInt32;
    trackRangeRate @13 :Float32;

    # ESR Track Power
    movableFast @14 :Bool;
    movableSlow @15 :Bool;
    moving @16 :Bool;
    power @17 :Int32;
}

struct Range {
    # uss sensor install pos
    id @0 :Text;
    status @1 :UInt32;
    # Basic CAN frame receive timestamp ns
    recvTimeNs @2 :UInt64;
    # In Longe Range Unit : 0 : first wave ; 1 : second wave
    # In Short Range Unit : 0 : Direct distance ; 1: Indirect distance
    rangeArray @3 :List(UInt32);
}

struct RangeArray {
    enum Type {
        longRangeUnit @0;
        shortRangeUnit @1;
    }
    header @0 :StdHeader.Header;
    type @1 :Type;
    rangeUnitArray @2 :List(Range);
}

# Huawei sensor data

struct AdsfiImageData {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Img params
    width @1 :UInt32;
    height @2 :UInt32;
    dataSize @3 :UInt32;

    # buffer type
    # HAF_BUFFER_CPU = 0
    # HAF_BUFFER_DVPP = 1
    # HAF_BUFFER_AICORE = 2
    # HAF_BUFFER_MBUF = 3
    bufferType @4 :UInt8;

    # image type
    # HAF_IMAGE_RGB_UINT8 = 0,
    # HAF_IMAGE_BGR_UINT8 = 1,
    # HAF_IMAGE_YUV420SP_NV12_UINT8 = 2,
    # HAF_IMAGE_GRAY_UINT8 = 3,
    # HAF_IMAGE_RGB_FLOAT32 = 4,
    # HAF_IMAGE_BGR_FLOAT32 = 5,
    # HAF_IMAGE_YUV420SP_NV12_FLOAT32 = 6,
    # HAF_IMAGE_GRAY_FLOAT32 = 7,
    # HAF_IMAGE_YUV420P_I420_UINT8 = 8,
    # HAF_IMAGE_YUV420SP_NV21_UINT8 = 9,
    # HAF_IMAGE_YUV422SP_UINT8 = 10,
    # HAF_IMAGE_YVU422SP_UINT8 = 11,
    # HAF_IMAGE_RGBA_UINT8 = 12,
    # HAF_IMAGE_BGRA_UINT8 = 13,
    # HAF_IMAGE_ARGB_UINT8 = 14,
    # HAF_IMAGE_ABGR_UINT8 = 15,
    imageType @5 :UInt8;

    seq @6 :UInt32;

    # buffer address
    rawData @7 :UInt64;
    mbufData @8 :UInt64;
}

struct AdsfiImageDataV2 {
    # Img params
    width @0 :UInt32;
    height @1 :UInt32;
    dataSize @2 :UInt32;

    # buffer type
    # HAF_BUFFER_CPU = 0
    # HAF_BUFFER_DVPP = 1
    # HAF_BUFFER_AICORE = 2
    # HAF_BUFFER_MBUF = 3
    bufferType @3 :UInt8;

    # image type
    # HAF_IMAGE_RGB_UINT8 = 0,
    # HAF_IMAGE_BGR_UINT8 = 1,
    # HAF_IMAGE_YUV420SP_NV12_UINT8 = 2,
    # HAF_IMAGE_GRAY_UINT8 = 3,
    # HAF_IMAGE_RGB_FLOAT32 = 4,
    # HAF_IMAGE_BGR_FLOAT32 = 5,
    # HAF_IMAGE_YUV420SP_NV12_FLOAT32 = 6,
    # HAF_IMAGE_GRAY_FLOAT32 = 7,
    # HAF_IMAGE_YUV420P_I420_UINT8 = 8,
    # HAF_IMAGE_YUV420SP_NV21_UINT8 = 9,
    # HAF_IMAGE_YUV422SP_UINT8 = 10,
    # HAF_IMAGE_YVU422SP_UINT8 = 11,
    # HAF_IMAGE_RGBA_UINT8 = 12,
    # HAF_IMAGE_BGRA_UINT8 = 13,
    # HAF_IMAGE_ARGB_UINT8 = 14,
    # HAF_IMAGE_ABGR_UINT8 = 15,
    imageType @4 :UInt8;

    seq @5 :UInt32;
    rawData @6 :List(UInt8);
}

struct AdsfiImageFrame {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Img
    data @1 :AdsfiImageData;
}

struct AdsfiImageFrameV2 {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # Img
    data @1 :AdsfiImageDataV2;
}

struct AdsfiLidarPointCloud {
    # Header include seq, timestamp(last node pub time), and frame_id(sensor
    # model)
    header @0 :StdHeader.Header;

    # point cloud params
    isBigEndian @1 :UInt32;
    height @2 :UInt32;
    width @3 :UInt32;
    pointStep @4 :UInt32;
    rowStep @5 :UInt32;
    isDense @6 :UInt32;

    # point cloud data
    data @7 :Data;
}
