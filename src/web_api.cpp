// Arayüzün çağırdığı tek fonksiyon: tarama metnini alır, sonucu JSON olarak verir.
#include <cstdio>
#include <cstdlib>
#include <string>

#include "core/walls.h"

namespace {

std::string result;

std::string number(double value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.4f", value);
    return text;
}

std::string quoted(const std::string& text) {
    std::string out = "\"";
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') out += '\\';
        out += c < 32 ? ' ' : static_cast<char>(c);
    }
    return out + "\"";
}

std::string to_json(const Scan& scan, const Settings& settings) {
    std::vector<Point> points = to_points(scan);
    std::vector<Wall> walls = find_walls(points, settings);
    std::vector<Corner> corners = find_corners(walls, settings);

    std::vector<int> owner(points.size(), -1);
    for (size_t w = 0; w < walls.size(); w++)
        for (int i : walls[w].points) owner[i] = static_cast<int>(w);

    std::string json = "{\"measurements\":" + std::to_string(scan.ranges.size()) + ",\"points\":[";
    for (size_t i = 0; i < points.size(); i++)
        json += (i ? ",[" : "[") + number(points[i].x) + "," + number(points[i].y) + "," + std::to_string(owner[i]) + "]";
    json += "],\"walls\":[";
    for (size_t i = 0; i < walls.size(); i++) {
        const Wall& w = walls[i];
        json += (i ? ",[" : "[") + number(w.x1) + "," + number(w.y1) + "," + number(w.x2) + "," + number(w.y2) + "," +
                std::to_string(w.points.size()) + "]";
    }
    json += "],\"corners\":[";
    for (size_t i = 0; i < corners.size(); i++) {
        const Corner& c = corners[i];
        json += (i ? ",[" : "[") + number(c.x) + "," + number(c.y) + "," + number(c.angle) + "," + number(c.distance) +
                "," + std::to_string(c.wall_a) + "," + std::to_string(c.wall_b) + "]";
    }
    return json + "]}";
}

}  // namespace

extern "C" {

const char* analyze(const char* toml, double tolerance, double max_gap, int min_points, double min_angle) {
    Settings settings{tolerance, max_gap, min_points, min_angle};
    Scan scan = read_scan(toml);
    result = scan.error.empty() ? to_json(scan, settings) : "{\"error\":" + quoted(scan.error) + "}";
    return result.c_str();
}

void* allocate(size_t size) { return std::malloc(size); }
void release(void* memory) { std::free(memory); }

}
