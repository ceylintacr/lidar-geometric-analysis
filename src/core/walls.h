#pragma once
#include <vector>

#include "scan.h"

struct Settings {
    double tolerance = 0.03;  // bir nokta duvardan en çok bu kadar uzak olabilir (metre)
    double max_gap = 0.5;     // arada bundan büyük boşluk varsa iki ayrı duvardır (metre)
    int min_points = 8;       // bir duvar için gereken en az nokta
    double min_angle = 60;    // köşe sayılan en küçük açı (derece)
};

struct Wall {
    double x1, y1, x2, y2;
    std::vector<int> points;  // to_points sonucundaki sıraları
};

struct Corner {
    double x, y;
    double angle;     // iki duvar arasındaki açı, 0-90 derece
    double distance;  // robota uzaklık
    int wall_a, wall_b;
};

std::vector<Wall> find_walls(const std::vector<Point>& points, const Settings& settings);

// En yakın köşe en başta.
std::vector<Corner> find_corners(const std::vector<Wall>& walls, const Settings& settings);
