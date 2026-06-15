#ifndef UTM_CONVERTER_H
#define UTM_CONVERTER_H

#include <cmath>
#include <iomanip>
#include <utility> 
using namespace std;

namespace CoordConvert {

const double pi = 3.14159265358979323846;
const double ee = 0.00669342162296594323;  // eccentricity squared
const double a = 6378137.0;                // WGS84 semi-major axis
const double f = 1.0 / 298.257223563;      // WGS84 flattening
const double k0 = 0.9996;                  // UTM scale factor
const double e = std::sqrt(f * (2 - f));   // first eccentricity

inline bool outOfChina(double lat, double lon) {
    return !(lon > 73.66 && lon < 135.05 && lat > 3.86 && lat < 53.55);
}

inline double transformLat(double x, double y) {
    double ret = -100.0 + 2.0 * x + 3.0 * y + 0.2 * y * y
               + 0.1 * x * y + 0.2 * std::sqrt(std::abs(x));
    ret += (20.0 * std::sin(6.0 * x * pi) + 20.0 * std::sin(2.0 * x * pi)) * 2.0 / 3.0;
    ret += (20.0 * std::sin(y * pi) + 40.0 * std::sin(y / 3.0 * pi)) * 2.0 / 3.0;
    ret += (160.0 * std::sin(y / 12.0 * pi) + 320.0 * std::sin(y * pi / 30.0)) * 2.0 / 3.0;
    return ret;
}

inline double transformLon(double x, double y) {
    double ret = 300.0 + x + 2.0 * y + 0.1 * x * x
               + 0.1 * x * y + 0.1 * std::sqrt(std::abs(x));
    ret += (20.0 * std::sin(6.0 * x * pi) + 20.0 * std::sin(2.0 * x * pi)) * 2.0 / 3.0;
    ret += (20.0 * std::sin(x * pi) + 40.0 * std::sin(x / 3.0 * pi)) * 2.0 / 3.0;
    ret += (150.0 * std::sin(x / 12.0 * pi) + 300.0 * std::sin(x / 30.0 * pi)) * 2.0 / 3.0;
    return ret;
}

inline void gcj02_to_wgs84(double gcjLat, double gcjLon, double& wgsLat, double& wgsLon) {
    if (outOfChina(gcjLat, gcjLon)) {
        wgsLat = gcjLat;
        wgsLon = gcjLon;
        return;
    }
    double dLat = transformLat(gcjLon - 105.0, gcjLat - 35.0);
    double dLon = transformLon(gcjLon - 105.0, gcjLat - 35.0);
    double radLat = gcjLat / 180.0 * pi;
    double magic = std::sin(radLat);
    magic = 1 - ee * magic * magic;
    double sqrtMagic = std::sqrt(magic);
    dLat = (dLat * 180.0) / ((a * (1 - ee)) / (magic * sqrtMagic) * pi);
    dLon = (dLon * 180.0) / (a / sqrtMagic * std::cos(radLat) * pi);
    wgsLat = gcjLat - dLat;
    wgsLon = gcjLon - dLon;
}

inline void utm_to_latlon(double easting, double northing, int zone, bool is_northern, double& lat_deg, double& lon_deg) {
    double e1sq = e * e / (1 - e * e);
    double x = easting - 500000.0;
    double y = is_northern ? northing : northing - 10000000.0;

    double lon0 = (zone - 1) * 6 - 180 + 3;
    double M = y / k0;
    double mu = M / (a * (1 - e * e / 4 - 3 * e * e * e * e / 64 - 5 * std::pow(e, 6) / 256));

    double e1 = (1.0 - std::sqrt(1.0 - e * e)) / (1.0 + std::sqrt(1.0 - e * e));
    double J1 = (3.0 * e1 / 2.0 - 27.0 * std::pow(e1, 3) / 32.0);
    double J2 = (21.0 * std::pow(e1, 2) / 16.0 - 55.0 * std::pow(e1, 4) / 32.0);
    double J3 = (151.0 * std::pow(e1, 3) / 96.0);
    double J4 = (1097.0 * std::pow(e1, 4) / 512.0);

    double fp = mu + J1 * std::sin(2 * mu) + J2 * std::sin(4 * mu) + J3 * std::sin(6 * mu) + J4 * std::sin(8 * mu);

    double sin_fp = std::sin(fp);
    double cos_fp = std::cos(fp);
    double tan_fp = std::tan(fp);

    double C1 = e1sq * cos_fp * cos_fp;
    double T1 = tan_fp * tan_fp;
    double R1 = a * (1 - e * e) / std::pow(1 - e * e * sin_fp * sin_fp, 1.5);
    double N1 = a / std::sqrt(1 - e * e * sin_fp * sin_fp);
    double D = x / (N1 * k0);

    double lat_rad = fp - (N1 * tan_fp / R1) * (D * D / 2
        - (5 + 3 * T1 + 10 * C1 - 4 * C1 * C1 - 9 * e1sq) * std::pow(D, 4) / 24
        + (61 + 90 * T1 + 298 * C1 + 45 * T1 * T1 - 252 * e1sq - 3 * C1 * C1) * std::pow(D, 6) / 720);
    lat_deg = lat_rad * 180.0 / pi;

    double lon_rad = D - (1 + 2 * T1 + C1) * std::pow(D, 3) / 6
        + (5 - 2 * C1 + 28 * T1 - 3 * C1 * C1 + 8 * e1sq + 24 * T1 * T1) * std::pow(D, 5) / 120;
    lon_deg = lon0 + lon_rad * 180.0 / pi / cos_fp;
}


inline void utm_to_wgs84(double easting, double northing, int zone, bool is_northern,
                         double& lat_wgs, double& lon_wgs) {
    double lat_gcj, lon_gcj;
    utm_to_latlon(easting, northing, zone, is_northern, lat_gcj, lon_gcj);
    gcj02_to_wgs84(lat_gcj, lon_gcj, lat_wgs, lon_wgs);
}




class CoordTransformer {
private:
    const double pi = 3.1415926535897932384626433832795;
    const double a = 6378245.0;
    const double ee = 0.00669342162296594323;

    double transformLat(double x, double y) const {
        double ret = -100.0 + 2.0 * x + 3.0 * y + 0.2 * y * y + 0.1 * x * y + 0.2 * sqrt(fabs(x));
        ret += (20.0 * sin(6.0 * x * pi) + 20.0 * sin(2.0 * x * pi)) * 2.0 / 3.0;
        ret += (20.0 * sin(y * pi) + 40.0 * sin(y / 3.0 * pi)) * 2.0 / 3.0;
        ret += (160.0 * sin(y / 12.0 * pi) + 320 * sin(y * pi / 30.0)) * 2.0 / 3.0;
        return ret;
    }

    double transformLon(double x, double y) const {
        double ret = 300.0 + x + 2.0 * y + 0.1 * x * x + 0.1 * x * y + 0.1 * sqrt(fabs(x));
        ret += (20.0 * sin(6.0 * x * pi) + 20.0 * sin(2.0 * x * pi)) * 2.0 / 3.0;
        ret += (20.0 * sin(x * pi) + 40.0 * sin(x / 3.0 * pi)) * 2.0 / 3.0;
        ret += (150.0 * sin(x / 12.0 * pi) + 300.0 * sin(x / 30.0 * pi)) * 2.0 / 3.0;
        return ret;
    }

public:
    // GCJ02转WGS84坐标转换（最大3次迭代）
    std::pair<double, double> gcj02ToWgs84(double gcjLat, double gcjLon) const {
        const double threshold = 1e-8; // 厘米级精度阈值
        const int maxIterations = 3;   // 最大迭代3次

        // 初始猜测值优化
        double wgsLat = gcjLat - 0.000010413;
        double wgsLon = gcjLon - 0.000008685;

        // 首次转换获取初始偏移
        auto [convertedLat, convertedLon] = wgs84ToGcj02(wgsLat, wgsLon);
        double dLat = convertedLat - gcjLat;
        double dLon = convertedLon - gcjLon;

        int iteration = 0;
        // 迭代优化
        while ((fabs(dLat) > threshold || fabs(dLon) > threshold) && iteration < maxIterations) {
            const double stepFactor = (iteration == 0) ? 1.1 : 1.0; // 动态步长
            wgsLat -= dLat * stepFactor;
            wgsLon -= dLon * stepFactor;

            // 重新转换验证
            auto [newConvLat, newConvLon] = wgs84ToGcj02(wgsLat, wgsLon);
            dLat = newConvLat - gcjLat;
            dLon = newConvLon - gcjLon;

            iteration++;
        }

        // 四舍五入减少浮点误差
        wgsLat = round(wgsLat * 1e8) / 1e8;
        wgsLon = round(wgsLon * 1e8) / 1e8;

        return {wgsLat, wgsLon};
    }

private:
    // WGS84转GCJ02的正向转换（内部使用）
    std::pair<double, double> wgs84ToGcj02(double lat, double lon) const {
        double dLat = transformLat(lon - 105.0, lat - 35.0);
        double dLon = transformLon(lon - 105.0, lat - 35.0);
        const double radLat = lat / 180.0 * pi;
        double magic = sin(radLat);
        magic = 1 - ee * magic * magic;
        const double sqrtMagic = sqrt(magic);
        dLat = (dLat * 180.0) / ((a * (1 - ee)) / (magic * sqrtMagic) * pi);
        dLon = (dLon * 180.0) / (a / sqrtMagic * cos(radLat) * pi);
        return {lat + dLat, lon + dLon};
    }
};









} // namespace CoordConvert

#endif // UTM_CONVERTER_H
