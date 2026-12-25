#include "scan.h"

#include <cmath>
#include <cstdlib>
#include <map>

namespace {

const size_t MAX_BEAMS = 20000;

Scan failed(const std::string& message) {
    Scan scan;
    scan.error = message;
    return scan;
}

std::string at_line(int line, const std::string& message) {
    return "Line " + std::to_string(line) + ": " + message;
}

std::string trim(const std::string& text) {
    const char* blank = " \t\r\n";
    size_t first = text.find_first_not_of(blank);
    if (first == std::string::npos) return "";
    return text.substr(first, text.find_last_not_of(blank) - first + 1);
}

bool to_number(const std::string& text, double& value) {
    char* end = nullptr;
    value = std::strtod(text.c_str(), &end);
    return !text.empty() && *end == '\0';
}

std::string not_a_number(int line, const std::string& text) {
    return at_line(line, "expected a number, found \"" + text.substr(0, 30) + "\"");
}

std::string without_comment(const std::string& line) {
    char quote = 0;
    for (size_t i = 0; i < line.size(); i++) {
        if (quote) {
            if (line[i] == quote) quote = 0;
        } else if (line[i] == '"' || line[i] == '\'') {
            quote = line[i];
        } else if (line[i] == '#') {
            return line.substr(0, i);
        }
    }
    return line;
}

}  // namespace

Scan read_scan(const std::string& toml) {
    std::map<std::string, double> values;
    Scan scan;
    bool has_ranges = false;
    std::string array_key;  // boş değilse birden çok satıra yayılan bir dizinin içindeyiz

    int number = 0;
    for (size_t start = 0; start < toml.size();) {
        size_t end = toml.find('\n', start);
        if (end == std::string::npos) end = toml.size();
        std::string line = trim(without_comment(toml.substr(start, end - start)));
        start = end + 1;
        number++;

        if (array_key.empty()) {
            size_t equals = line.find('=');
            if (equals == std::string::npos) continue;  // boş satır ya da [bölüm] başlığı
            std::string key = trim(line.substr(0, equals));
            line = trim(line.substr(equals + 1));
            if (line.empty() || line[0] != '[') {
                bool needed = key == "angle_min" || key == "angle_increment" || key == "range_min" || key == "range_max";
                if (needed && !to_number(line, values[key])) return failed(not_a_number(number, line));
                continue;
            }
            array_key = key;
            line.erase(0, 1);
            if (key == "ranges") has_ranges = true;
        }

        size_t close = line.find(']');
        if (array_key == "ranges") {
            std::string items = line.substr(0, close);
            for (size_t from = 0; from <= items.size();) {
                size_t comma = items.find(',', from);
                if (comma == std::string::npos) comma = items.size();
                std::string item = trim(items.substr(from, comma - from));
                double range;
                if (!item.empty()) {
                    if (!to_number(item, range)) return failed(not_a_number(number, item));
                    scan.ranges.push_back(range);
                }
                from = comma + 1;
            }
            if (scan.ranges.size() > MAX_BEAMS) return failed(at_line(number, "more than 20000 measurements"));
        }
        if (close != std::string::npos) array_key.clear();
    }

    if (!array_key.empty()) return failed(at_line(number, "the list \"" + array_key + "\" is never closed"));
    for (const char* key : {"angle_min", "angle_increment", "range_min", "range_max"}) {
        if (!values.count(key)) return failed(std::string("\"") + key + "\" is missing");
        if (!std::isfinite(values[key])) return failed(std::string("\"") + key + "\" is not a finite number");
    }
    if (!has_ranges) return failed("\"ranges\" is missing");

    scan.angle_min = values["angle_min"];
    scan.angle_increment = values["angle_increment"];
    scan.range_min = values["range_min"];
    scan.range_max = values["range_max"];
    if (scan.angle_increment == 0) return failed("\"angle_increment\" cannot be zero");
    if (scan.range_min >= scan.range_max) return failed("\"range_min\" must be smaller than \"range_max\"");
    return scan;
}

std::vector<Point> to_points(const Scan& scan) {
    std::vector<Point> points;
    for (size_t i = 0; i < scan.ranges.size(); i++) {
        double range = scan.ranges[i];
        // sensör göremediği yön için -1, nan ya da inf yazar
        if (!std::isfinite(range) || range <= 0 || range < scan.range_min || range > scan.range_max) continue;
        double angle = scan.angle_min + i * scan.angle_increment;
        points.push_back({range * std::cos(angle), range * std::sin(angle), static_cast<int>(i)});
    }
    return points;
}
