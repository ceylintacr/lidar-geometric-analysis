#include "walls.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <random>

namespace {

const int TRIES = 400;          // her duvar için denenen rastgele çift sayısı
const int NEIGHBOURS = 40;      // çiftin ikinci noktası bu kadar yakından seçilir
const double CORNER_REACH = 0.2;  // duvarlar köşede en çok bu kadar uzatılır (metre)
const double RADIANS_TO_DEGREES = 57.29577951308232;

// Bir nokta ve birim yön. y = mx + b'nin aksine dik duvarları da ifade eder.
struct Line {
    double x, y, dx, dy;
    double along(const Point& p) const { return (p.x - x) * dx + (p.y - y) * dy; }
    double distance(const Point& p) const { return std::fabs((p.y - y) * dx - (p.x - x) * dy); }
};

// En küçük kareler: noktalara dik uzaklıkların toplamını en aza indiren doğru.
Line fit(const std::vector<Point>& points, const std::vector<int>& chosen) {
    double mx = 0, my = 0;
    for (int i : chosen) mx += points[i].x, my += points[i].y;
    mx /= chosen.size(), my /= chosen.size();
    double xx = 0, xy = 0, yy = 0;
    for (int i : chosen) {
        double x = points[i].x - mx, y = points[i].y - my;
        xx += x * x, xy += x * y, yy += y * y;
    }
    double angle = 0.5 * std::atan2(2 * xy, xx - yy);
    return {mx, my, std::cos(angle), std::sin(angle)};
}

// Doğruya yakın noktaların, arasında büyük boşluk olmayan en kalabalık parçası.
std::vector<int> densest_part(const std::vector<Point>& points, const std::vector<int>& free,
                              const Line& line, const Settings& settings) {
    std::vector<std::pair<double, int>> near;
    for (int i : free)
        if (line.distance(points[i]) <= settings.tolerance) near.push_back({line.along(points[i]), i});
    std::sort(near.begin(), near.end());

    size_t best_start = 0, best_size = 0, start = 0;
    for (size_t i = 1; i <= near.size(); i++) {
        if (i < near.size() && near[i].first - near[i - 1].first <= settings.max_gap) continue;
        if (i - start > best_size) best_size = i - start, best_start = start;
        start = i;
    }
    std::vector<int> part;
    for (size_t i = 0; i < best_size; i++) part.push_back(near[best_start + i].second);
    return part;
}

double outside(const Wall& wall, double x, double y) {
    double length = std::hypot(wall.x2 - wall.x1, wall.y2 - wall.y1);
    double along = ((x - wall.x1) * (wall.x2 - wall.x1) + (y - wall.y1) * (wall.y2 - wall.y1)) / length;
    return std::max({0.0, -along, along - length});
}

}  // namespace

std::vector<Wall> find_walls(const std::vector<Point>& points, const Settings& settings) {
    std::vector<Wall> walls;
    std::vector<int> free(points.size());
    for (size_t i = 0; i < free.size(); i++) free[i] = static_cast<int>(i);

    std::mt19937 random(1);  // sabit tohum: aynı tarama hep aynı sonucu verir
    const size_t needed = std::max(settings.min_points, 3);

    // RANSAC: en kalabalık duvarı bul, noktalarını çıkar, kalanlarla tekrarla
    while (free.size() >= needed) {
        std::vector<int> best;
        for (int attempt = 0; attempt < TRIES; attempt++) {
            size_t first = random() % free.size();
            size_t second = (first + 1 + random() % NEIGHBOURS) % free.size();
            const Point &a = points[free[first]], &b = points[free[second]];
            double length = std::hypot(b.x - a.x, b.y - a.y);
            if (length < 1e-9) continue;
            Line line{a.x, a.y, (b.x - a.x) / length, (b.y - a.y) / length};
            std::vector<int> part = densest_part(points, free, line, settings);
            if (part.size() > best.size()) best = std::move(part);
        }
        if (best.size() < needed) break;

        std::vector<int> refined = densest_part(points, free, fit(points, best), settings);
        if (refined.size() >= best.size()) best = std::move(refined);
        Line line = fit(points, best);

        double from = line.along(points[best[0]]), to = from;
        for (int i : best) {
            from = std::min(from, line.along(points[i]));
            to = std::max(to, line.along(points[i]));
        }
        std::sort(best.begin(), best.end());
        std::vector<int> rest;
        std::set_difference(free.begin(), free.end(), best.begin(), best.end(), std::back_inserter(rest));
        free = std::move(rest);
        if (to - from < 4 * settings.tolerance) continue;  // duvar değil, küçük bir küme
        walls.push_back({line.x + from * line.dx, line.y + from * line.dy,
                         line.x + to * line.dx, line.y + to * line.dy, best});
    }
    return walls;
}

std::vector<Corner> find_corners(const std::vector<Wall>& walls, const Settings& settings) {
    std::vector<Corner> corners;
    for (size_t i = 0; i < walls.size(); i++) {
        for (size_t j = i + 1; j < walls.size(); j++) {
            const Wall &a = walls[i], &b = walls[j];
            double ax = a.x2 - a.x1, ay = a.y2 - a.y1, bx = b.x2 - b.x1, by = b.y2 - b.y1;
            double cross = ax * by - ay * bx, dot = ax * bx + ay * by;
            double angle = std::atan2(std::fabs(cross), std::fabs(dot)) * RADIANS_TO_DEGREES;
            if (cross == 0 || angle < settings.min_angle) continue;

            double t = ((b.x1 - a.x1) * by - (b.y1 - a.y1) * bx) / cross;
            double x = a.x1 + t * ax, y = a.y1 + t * ay;
            if (outside(a, x, y) > CORNER_REACH || outside(b, x, y) > CORNER_REACH) continue;
            corners.push_back({x, y, angle, std::hypot(x, y), static_cast<int>(i), static_cast<int>(j)});
        }
    }
    std::sort(corners.begin(), corners.end(),
              [](const Corner& a, const Corner& b) { return a.distance < b.distance; });
    return corners;
}
