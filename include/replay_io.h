#pragma once
// Standard-library-only CSV helpers, also used by the replay regression test.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace replay
{
    using Row = std::map<std::string, std::string>;
    inline std::string number(double x)
    {
        std::ostringstream s;
        s << std::setprecision(17) << x;
        return s.str();
    }
    inline std::string quote(const std::string &x)
    {
        std::string s = "\"";
        for (char c : x)
        {
            if (c == '"')
                s += '"';
            s += c;
        }
        return s + '"';
    }
    inline std::vector<std::string> split(const std::string &line)
    {
        std::vector<std::string> v;
        std::string cell;
        bool quoted = false;
        for (size_t i = 0; i < line.size(); ++i)
        {
            char c = line[i];
            if (c == '"')
            {
                if (quoted && i + 1 < line.size() && line[i + 1] == '"')
                {
                    cell += '"';
                    ++i;
                }
                else
                    quoted = !quoted;
            }
            else if (c == ',' && !quoted)
            {
                v.push_back(cell);
                cell.clear();
            }
            else if (c != '\r')
                cell += c;
        }
        if (quoted)
            throw std::runtime_error("Unclosed CSV quote");
        v.push_back(cell);
        return v;
    }
    inline std::string trim(const std::string &s)
    {
        const auto a = s.find_first_not_of(" \t\r\n");
        return a == std::string::npos ? "" : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
    }
    inline std::vector<Row> read(const std::filesystem::path &path)
    {
        std::ifstream f(path);
        if (!f)
            throw std::runtime_error("Cannot read " + path.string());
        std::string line;
        if (!std::getline(f, line))
            throw std::runtime_error("Empty CSV: " + path.string());
        if (line.size() >= 3 && line.substr(0, 3) == "\xEF\xBB\xBF")
            line.erase(0, 3);
        auto header = split(line);
        for (auto &key : header)
            key = trim(key);
        std::vector<Row> rows;
        while (std::getline(f, line))
        {
            if (line.empty())
                continue;
            auto values = split(line);
            if (values.size() != header.size())
                throw std::runtime_error("Wrong CSV column count in " + path.string());
            Row r;
            for (size_t i = 0; i < header.size(); ++i)
                r.emplace(header[i], trim(values[i]));
            rows.push_back(std::move(r));
        }
        return rows;
    }
    inline double get(const Row &r, const std::string &key)
    {
        const auto &s = r.at(key);
        size_t n = 0;
        double x = std::stod(s, &n);
        if (n != s.size() || !std::isfinite(x))
            throw std::runtime_error("Invalid numeric field: " + key);
        return x;
    }
    inline bool active(const Row &r)
    {
        auto p = r.at("phase");
        return p == "Fixed" || p == "FoveaFlex" || p == "Not Foveated";
    }
    inline void write(std::ostream &out, const Row &r, bool header)
    {
        bool first = true;
        for (auto &[key, value] : r)
        {
            if (!first)
                out << ',';
            first = false;
            out << quote(header ? key : value);
        }
        out << '\n';
        if (!out)
            throw std::runtime_error("Failed to write replay CSV");
    }
    inline std::string fingerprint(const std::filesystem::path &path)
    {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            throw std::runtime_error("Cannot fingerprint " + path.string());
        uint64_t h = 14695981039346656037ULL;
        char buffer[65536];
        while (f)
        {
            f.read(buffer, sizeof(buffer));
            for (std::streamsize i = 0; i < f.gcount(); ++i)
            {
                h ^= static_cast<unsigned char>(buffer[i]);
                h *= 1099511628211ULL;
            }
        }
        std::ostringstream s;
        s << std::hex << std::setw(16) << std::setfill('0') << h;
        return s.str();
    }
    inline void validate(const std::vector<Row> &rows)
    {
        if (rows.empty())
            throw std::runtime_error("No render states");
        double last = -1, lastId = -1;
        for (auto &r : rows)
        {
            if (get(r, "schema_version") != 2)
                throw std::runtime_error("Expected render_state schema 2");
            double t = get(r, "swap_return_time"), id = get(r, "frame_id");
            if (t <= last || id <= lastId)
                throw std::runtime_error("Replay timestamps/IDs must increase");
            last = t;
            lastId = id;
            for (auto key : {"width", "height", "content_width", "content_height", "quality_medium", "quality_low"})
                if (get(r, key) <= 0)
                    throw std::runtime_error(std::string("Invalid ") + key);
            if (get(r, "width") != get(rows.front(), "width") || get(r, "height") != get(rows.front(), "height"))
                throw std::runtime_error("Replay does not support resizing during a session");
        }
    }
} // namespace replay
