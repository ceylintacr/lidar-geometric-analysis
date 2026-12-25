#pragma once
#include <string>
#include <vector>

struct Point {
    double x, y;
    int beam;  // ölçümün taramadaki sırası; açı hep buradan hesaplanır
};

struct Scan {
    double angle_min = 0, angle_increment = 0;
    double range_min = 0, range_max = 0;
    std::vector<double> ranges;
    std::string error;  // boş değilse dosya okunamadı
};

// TOML metnini okur; eksik ya da bozuksa nedenini scan.error içine yazar.
Scan read_scan(const std::string& toml);

// Geçersiz ölçümleri atlar, kalanları robot merkezli (x, y) noktalarına çevirir.
std::vector<Point> to_points(const Scan& scan);
