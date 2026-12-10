// =====================================================================
//  Core.cpp  -  small helpers used everywhere (no design pattern here)
//  time, strings, URL encoding, a tiny JSON writer and file storage.
//
//  The project is built as ONE translation unit: main.cpp includes the
//  other .cpp files, and every file includes the files it depends on.
// =====================================================================
#pragma once
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace util {

inline long long nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

inline std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

inline std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
}

inline std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == sep) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

inline std::string join(const std::vector<std::string>& parts, const std::string& sep) {
    std::string out;
    for (size_t i = 0; i < parts.size(); ++i) { if (i) out += sep; out += parts[i]; }
    return out;
}

/** Parses an int; returns `fallback` when the text is not a number. */
inline int toInt(const std::string& s, int fallback = 0) {
    try { return std::stoi(trim(s)); } catch (...) { return fallback; }
}

inline bool isNumber(const std::string& s) {
    std::string t = trim(s);
    if (t.empty()) return false;
    size_t i = (t[0] == '-') ? 1 : 0;
    if (i == t.size()) return false;
    for (; i < t.size(); ++i) if (!std::isdigit((unsigned char)t[i])) return false;
    return true;
}

inline std::string urlEncode(const std::string& s) {
    static const char* hex = "0123456789ABCDEF";
    std::string out;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += (char)c;
        else { out += '%'; out += hex[c >> 4]; out += hex[c & 15]; }
    }
    return out;
}

inline std::string urlDecode(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') out += ' ';
        else if (s[i] == '%' && i + 2 < s.size() && std::isxdigit((unsigned char)s[i + 1]) && std::isxdigit((unsigned char)s[i + 2])) {
            out += (char)std::stoi(s.substr(i + 1, 2), nullptr, 16);
            i += 2;
        } else out += s[i];
    }
    return out;
}

inline std::string fixed(double v, int decimals) {
    std::ostringstream os;
    os.setf(std::ios::fixed);
    os.precision(decimals);
    os << v;
    return os.str();
}

// ------------------------------------------------------------------ JSON writer
inline std::string jsonEscape(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) { char buf[8]; std::snprintf(buf, sizeof buf, "\\u%04x", c); out += buf; }
                else out += (char)c;
        }
    }
    return out;
}

inline std::string quote(const std::string& s) { return "\"" + jsonEscape(s) + "\""; }

inline std::string jsonArray(const std::vector<std::string>& items) { return "[" + join(items, ",") + "]"; }

inline std::string jsonStrings(const std::vector<std::string>& items) {
    std::vector<std::string> q;
    for (const auto& s : items) q.push_back(quote(s));
    return jsonArray(q);
}

/** Builds a JSON object:  JObj().str("name", "Lamp").num("level", 3).str() */
class JObj {
public:
    JObj& str(const std::string& k, const std::string& v) { parts_.push_back(quote(k) + ":" + quote(v)); return *this; }
    JObj& num(const std::string& k, long long v) { parts_.push_back(quote(k) + ":" + std::to_string(v)); return *this; }
    JObj& dbl(const std::string& k, double v, int dec = 3) { parts_.push_back(quote(k) + ":" + fixed(v, dec)); return *this; }
    JObj& boolean(const std::string& k, bool v) { parts_.push_back(quote(k) + ":" + (v ? "true" : "false")); return *this; }
    JObj& raw(const std::string& k, const std::string& json) { parts_.push_back(quote(k) + ":" + json); return *this; }
    std::string str() const { return "{" + join(parts_, ",") + "}"; }
private:
    std::vector<std::string> parts_;
};

} // namespace util

// ------------------------------------------------------------------ file storage
// Plain-text files. Values are URL-encoded so tabs, new lines or '=' in
// names can never break the format.
namespace storage {

inline std::vector<std::string> readLines(const std::string& path) {
    std::vector<std::string> lines;
    std::ifstream in(path, std::ios::binary);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    return lines;
}

inline bool writeLines(const std::string& path, const std::vector<std::string>& lines) {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    const std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        for (const std::string& l : lines) out << l << "\n";
    }
    std::filesystem::rename(tmp, path, ec);   // replace in one step: never half a file
    return !ec;
}

inline bool exists(const std::string& path) { return std::filesystem::exists(path); }

/** key=value per line */
inline std::map<std::string, std::string> loadMap(const std::string& path) {
    std::map<std::string, std::string> out;
    for (const std::string& line : readLines(path)) {
        auto eq = line.find('=');
        if (eq != std::string::npos) out[util::urlDecode(line.substr(0, eq))] = util::urlDecode(line.substr(eq + 1));
    }
    return out;
}

inline bool saveMap(const std::string& path, const std::map<std::string, std::string>& data) {
    std::vector<std::string> lines;
    for (const auto& kv : data) lines.push_back(util::urlEncode(kv.first) + "=" + util::urlEncode(kv.second));
    return writeLines(path, lines);
}

} // namespace storage
