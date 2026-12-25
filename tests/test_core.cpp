#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>

#include "../src/core/walls.h"

int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { std::printf("%s:%d  %s\n", __FILE__, __LINE__, #condition); failures++; } } while (0)

const char* HEAD = "angle_min = 0.0\nangle_increment = 0.5\nrange_min = 0.1\nrange_max = 10\n";

std::string load(const std::string& name) {
    std::ifstream file(std::string(EXAMPLES) + "/" + name, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

std::string error_of(const std::string& toml) {
    return read_scan(toml).error;
}

std::vector<Corner> corners_of(const std::string& name) {
    return find_corners(find_walls(to_points(read_scan(load(name))), Settings()), Settings());
}

bool has_corner(const std::vector<Corner>& corners, double x, double y) {
    for (const Corner& c : corners)
        if (std::hypot(c.x - x, c.y - y) < 0.05 && std::fabs(c.angle - 90) < 2) return true;
    return false;
}

void reading() {
    Scan scan = read_scan(std::string("[scan] # note\n") + HEAD +
                          "name = \"a # b\"\nintensities = [9,\n 9]\nranges = [1.0, 2, # first\n -1.0, nan, inf,\r\n 3e0]\n");
    CHECK(scan.ranges.size() == 6);
    CHECK(scan.ranges[5] == 3);
    CHECK(read_scan(std::string(HEAD) + "ranges = []").ranges.empty());
    CHECK(error_of(std::string(HEAD) + "ranges = [1, two]") == "Line 5: expected a number, found \"two\"");
    CHECK(error_of(std::string(HEAD) + "ranges = [1, 2").find("never closed") != std::string::npos);
    CHECK(error_of(HEAD) == "\"ranges\" is missing");
    CHECK(error_of("ranges = [1]").find("angle_min") != std::string::npos);
    CHECK(!error_of("").empty());
}

void skipped_beams_keep_their_angle() {
    std::vector<Point> points = to_points(read_scan(std::string(HEAD) + "ranges = [-1, 50, 2]"));
    CHECK(points.size() == 1);
    CHECK(std::fabs(points[0].x - 2 * std::cos(1.0)) < 1e-9);
    CHECK(points[0].beam == 2);
}

std::vector<Point> dots(double x1, double y1, double x2, double y2, int count) {
    std::vector<Point> points;
    for (int i = 0; i < count; i++) {
        double t = i / (count - 1.0);
        points.push_back({x1 + t * (x2 - x1), y1 + t * (y2 - y1), i});
    }
    return points;
}

void walls() {
    std::vector<Wall> vertical = find_walls(dots(2, -1, 2, 1, 30), Settings());
    CHECK(vertical.size() == 1);
    CHECK(std::fabs(vertical[0].x1 - 2) < 1e-9 && std::fabs(std::fabs(vertical[0].y1) - 1) < 1e-9);

    std::vector<Point> doorway = dots(-2, 1, -0.5, 1, 20);  // arada 1 metrelik kapı
    for (const Point& p : dots(0.5, 1, 2, 1, 20)) doorway.push_back(p);
    CHECK(find_walls(doorway, Settings()).size() == 2);

    CHECK(find_walls({}, Settings()).empty());
    CHECK(find_walls(dots(0, 1, 1, 1, 7), Settings()).empty());
    CHECK(find_walls(std::vector<Point>(50, Point{1, 1, 0}), Settings()).empty());
}

void known_rooms() {
    for (const char* name : {"room.toml", "missing-data.toml"}) {
        std::vector<Corner> corners = corners_of(name);
        CHECK(corners.size() == 4);
        CHECK(has_corner(corners, -3, -2) && has_corner(corners, 2.5, -2));
        CHECK(has_corner(corners, 2.5, 1.8) && has_corner(corners, -3, 1.8));
        CHECK(!corners.empty() && std::fabs(corners[0].distance - std::hypot(2.5, 1.8)) < 0.05);
    }
    std::vector<Corner> corners = corners_of("l-shaped.toml");
    CHECK(has_corner(corners, 1.2, 0.8) && has_corner(corners, 1.6, -0.8));
}

int main() {
    reading();
    skipped_beams_keep_their_angle();
    walls();
    known_rooms();
    std::printf(failures ? "%d checks failed\n" : "All tests passed\n", failures);
    return failures != 0;
}
