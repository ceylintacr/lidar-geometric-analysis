// Kullanım: lidar tarama.toml
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>

#include "core/walls.h"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: lidar scan.toml\n";
        return 2;
    }
    std::ifstream file(argv[1], std::ios::binary);
    if (!file) {
        std::cerr << "Cannot open " << argv[1] << "\n";
        return 1;
    }
    std::stringstream text;
    text << file.rdbuf();

    Settings settings;
    Scan scan = read_scan(text.str());
    if (!scan.error.empty()) {
        std::cerr << argv[1] << ": " << scan.error << "\n";
        return 1;
    }
    std::vector<Point> points = to_points(scan);
    std::vector<Wall> walls = find_walls(points, settings);
    std::vector<Corner> corners = find_corners(walls, settings);

    std::printf("%zu of %zu measurements are valid\n\n", points.size(), scan.ranges.size());
    for (size_t i = 0; i < walls.size(); i++) {
        const Wall& w = walls[i];
        std::printf("Wall %-2zu  (%6.2f, %6.2f) to (%6.2f, %6.2f)  %zu points\n",
                    i + 1, w.x1, w.y1, w.x2, w.y2, w.points.size());
    }
    std::printf("\n");
    for (const Corner& c : corners)
        std::printf("Corner   (%6.2f, %6.2f)  walls %d and %d, %.1f degrees, %.2f m away\n",
                    c.x, c.y, c.wall_a + 1, c.wall_b + 1, c.angle, c.distance);
    if (corners.empty()) std::printf("No corners found\n");
}
