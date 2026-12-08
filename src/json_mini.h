#pragma once
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <cctype>
#include <cstdlib>

// Tiny self-contained JSON value/parser/serializer (zero external dependencies)
struct JVal {
    enum Type { JNULL, JBOOL, JNUM, JSTR, JARR, JOBJ } type = JNULL;
    bool b = false;
    double n = 0.0;
    std::string s;
    std::vector<JVal> a;
    std::map<std::string, JVal> o;

    JVal() = default;
    JVal(std::nullptr_t) : type(JNULL) {}
    JVal(bool v) : type(JBOOL), b(v) {}
    JVal(int v) : type(JNUM), n((double)v) {}
    JVal(double v) : type(JNUM), n(v) {}
    JVal(const char* v) : type(JSTR), s(v ? v : "") {}
    JVal(std::string v) : type(JSTR), s(std::move(v)) {}

    static JVal arr() { JVal v; v.type = JARR; return v; }
    static JVal obj() { JVal v; v.type = JOBJ; return v; }

    bool isObj() const { return type == JOBJ; }
    bool isArr() const { return type == JARR; }
    bool has(const std::string& k) const { return type == JOBJ && o.count(k) > 0; }

    JVal& operator[](const std::string& k) {
        if (type != JOBJ) { type = JOBJ; o.clear(); }
        return o[k];
    }
    const JVal* get(const std::string& k) const {
        if (type != JOBJ) return nullptr;
        auto it = o.find(k);
        return it == o.end() ? nullptr : &it->second;
    }

    double num(const std::string& k, double def = 0.0) const {
        auto* p = get(k);
        return (p && p->type == JNUM) ? p->n : def;
    }
    int integer(const std::string& k, int def = 0) const {
        auto* p = get(k);
        return (p && p->type == JNUM) ? (int)std::llround(p->n) : def;
    }
    bool boolean(const std::string& k, bool def = false) const {
        auto* p = get(k);
        return (p && p->type == JBOOL) ? p->b : def;
    }
    std::string str(const std::string& k, const std::string& def = "") const {
        auto* p = get(k);
        return (p && p->type == JSTR) ? p->s : def;
    }

    static std::string escape(const std::string& in) {
        std::string out = "\"";
        for (unsigned char c : in) {
            if (c == '"') out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\b') out += "\\b";
            else if (c == '\f') out += "\\f";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else if (c < 0x20) {
                char buf[8]; snprintf(buf, sizeof(buf), "\\u%04x", c); out += buf;
            } else out += (char)c;
        }
        out += "\"";
        return out;
    }

    std::string dump() const {
        switch (type) {
            case JNULL: return "null";
            case JBOOL: return b ? "true" : "false";
            case JNUM: {
                if (!std::isfinite(n)) return "0";
                std::ostringstream os;
                os << std::setprecision(12) << n;
                return os.str();
            }
            case JSTR: return escape(s);
            case JARR: {
                std::string out = "[";
                for (size_t i = 0; i < a.size(); ++i) {
                    if (i) out += ",";
                    out += a[i].dump();
                }
                return out + "]";
            }
            case JOBJ: {
                std::string out = "{";
                bool first = true;
                for (auto& kv : o) {
                    if (!first) out += ",";
                    first = false;
                    out += escape(kv.first) + ":" + kv.second.dump();
                }
                return out + "}";
            }
        }
        return "null";
    }
};

struct JParser {
    const std::string& s;
    size_t i = 0;
    void skip() { while (i < s.size() && std::isspace((unsigned char)s[i])) ++i; }
    bool parse(JVal& out) { skip(); if (!val(out)) return false; skip(); return true; }

    bool val(JVal& out) {
        skip();
        if (i >= s.size()) return false;
        char c = s[i];
        if (c == '{') return obj(out);
        if (c == '[') return arr(out);
        if (c == '"') { out = JVal(); out.type = JVal::JSTR; return str(out.s); }
        if (c == 't' && s.compare(i, 4, "true") == 0) { i += 4; out = JVal(true); return true; }
        if (c == 'f' && s.compare(i, 5, "false") == 0) { i += 5; out = JVal(false); return true; }
        if (c == 'n' && s.compare(i, 4, "null") == 0) { i += 4; out = JVal(nullptr); return true; }
        if (c == '-' || std::isdigit((unsigned char)c)) {
            char* end = nullptr;
            double v = std::strtod(s.c_str() + i, &end);
            if (end == s.c_str() + i) return false;
            i = (size_t)(end - s.c_str());
            out = JVal(v);
            return true;
        }
        return false;
    }

    bool str(std::string& out) {
        if (i >= s.size() || s[i] != '"') return false;
        ++i; out.clear();
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') return true;
            if (c == '\\' && i < s.size()) {
                char e = s[i++];
                if (e == '"' || e == '\\' || e == '/') out += e;
                else if (e == 'b') out += '\b';
                else if (e == 'f') out += '\f';
                else if (e == 'n') out += '\n';
                else if (e == 'r') out += '\r';
                else if (e == 't') out += '\t';
                else if (e == 'u' && i + 4 <= s.size()) {
                    unsigned int cp = (unsigned int)std::strtoul(s.substr(i, 4).c_str(), nullptr, 16);
                    i += 4;
                    if (cp < 0x80) out += (char)cp;
                    else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                    else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                }
            } else out += c;
        }
        return false;
    }

    bool arr(JVal& out) {
        ++i; out = JVal::arr(); skip();
        if (i < s.size() && s[i] == ']') { ++i; return true; }
        while (i < s.size()) {
            JVal v; if (!val(v)) return false;
            out.a.push_back(std::move(v)); skip();
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == ']') { ++i; return true; }
            return false;
        }
        return false;
    }

    bool obj(JVal& out) {
        ++i; out = JVal::obj(); skip();
        if (i < s.size() && s[i] == '}') { ++i; return true; }
        while (i < s.size()) {
            skip(); std::string k; if (!str(k)) return false;
            skip(); if (i >= s.size() || s[i] != ':') return false; ++i;
            JVal v; if (!val(v)) return false;
            out.o[std::move(k)] = std::move(v); skip();
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == '}') { ++i; return true; }
            return false;
        }
        return false;
    }
};

inline bool json_parse(const std::string& text, JVal& out) {
    JParser p{text, 0};
    return p.parse(out);
}
