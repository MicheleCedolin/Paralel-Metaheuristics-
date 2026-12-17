// mini_json.hpp -- small JSON reader (objects, arrays, numbers, strings, true/false/null) for solution files.
#pragma once
#include <cstdlib>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace pm { namespace json {

struct Value {
    enum Type { Null, Bool, Num, Str, Arr, Obj } t = Null;
    bool b = false; double d = 0; std::string s;
    std::vector<Value> a; std::map<std::string, Value> o;
    bool has(const std::string& k) const { return t == Obj && o.count(k); }
    const Value& at(const std::string& k) const {
        auto it = o.find(k); if (t != Obj || it == o.end()) throw std::runtime_error("json: missing key " + k); return it->second;
    }
};

class Parser {
    const std::string& x; size_t p = 0;
    void ws() { while (p < x.size() && (x[p] == ' ' || x[p] == '\n' || x[p] == '\r' || x[p] == '\t')) p++; }
    [[noreturn]] void fail(const char* w) { throw std::runtime_error(std::string("json: ") + w + " at offset " + std::to_string(p)); }
    std::string str() {
        if (x[p] != '"') fail("expected string");
        p++; std::string r;
        while (p < x.size() && x[p] != '"') {
            if (x[p] == '\\') {
                p++; if (p >= x.size()) fail("bad escape");
                char c = x[p];
                if (c == 'n') r += '\n'; else if (c == 't') r += '\t'; else if (c == 'r') r += '\r';
                else if (c == 'b') r += '\b'; else if (c == 'f') r += '\f';
                else if (c == 'u') { if (p + 4 >= x.size()) fail("bad \\u"); r += '?'; p += 4; }
                else r += c;
                p++;
            } else r += x[p++];
        }
        if (p >= x.size()) fail("unterminated string");
        p++; return r;
    }
  public:
    explicit Parser(const std::string& text) : x(text) {}
    Value parse() { Value v = val(); ws(); if (p != x.size()) fail("trailing characters"); return v; }
    Value val() {
        ws(); if (p >= x.size()) fail("unexpected end");
        Value v; char c = x[p];
        if (c == '{') {
            v.t = Value::Obj; p++; ws();
            if (x[p] == '}') { p++; return v; }
            for (;;) { ws(); std::string k = str(); ws(); if (x[p] != ':') fail("expected ':'"); p++; v.o[k] = val(); ws();
                       if (x[p] == ',') { p++; continue; } if (x[p] == '}') { p++; return v; } fail("expected ',' or '}'"); }
        }
        if (c == '[') {
            v.t = Value::Arr; p++; ws();
            if (x[p] == ']') { p++; return v; }
            for (;;) { v.a.push_back(val()); ws(); if (x[p] == ',') { p++; continue; } if (x[p] == ']') { p++; return v; } fail("expected ',' or ']'"); }
        }
        if (c == '"') { v.t = Value::Str; v.s = str(); return v; }
        if (x.compare(p, 4, "true") == 0) { v.t = Value::Bool; v.b = true; p += 4; return v; }
        if (x.compare(p, 5, "false") == 0) { v.t = Value::Bool; p += 5; return v; }
        if (x.compare(p, 4, "null") == 0) { p += 4; return v; }
        const char* s0 = x.c_str() + p; char* e = nullptr; double d = std::strtod(s0, &e);
        if (e == s0) fail("bad value");
        v.t = Value::Num; v.d = d; p += (size_t)(e - s0); return v;
    }
};

inline Value parse(const std::string& text) { return Parser(text).parse(); }

}}  // namespace pm::json
