#pragma once

#include <cctype>
#include <cmath>
#include <iomanip>
#include <map>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace minios::web {

class Json {
public:
    using Array = std::vector<Json>;
    using Object = std::map<std::string, Json>;
    using Value = std::variant<std::nullptr_t, bool, double, std::string, Array, Object>;

    Json() : value_(nullptr) {}
    Json(std::nullptr_t) : value_(nullptr) {}
    Json(bool value) : value_(value) {}
    Json(int value) : value_(static_cast<double>(value)) {}
    Json(std::size_t value) : value_(static_cast<double>(value)) {}
    Json(double value) : value_(value) {}
    Json(const char* value) : value_(std::string(value)) {}
    Json(std::string value) : value_(std::move(value)) {}
    Json(Array value) : value_(std::move(value)) {}
    Json(Object value) : value_(std::move(value)) {}
    Json(std::initializer_list<std::pair<const std::string, Json>> values) : value_(Object(values)) {}

    static Json array() { return Array{}; }
    static Json parse(const std::string& text) { Parser parser(text); Json result = parser.value(); parser.finish(); return result; }

    bool isObject() const { return std::holds_alternative<Object>(value_); }
    bool isArray() const { return std::holds_alternative<Array>(value_); }
    bool isString() const { return std::holds_alternative<std::string>(value_); }
    bool isNumber() const { return std::holds_alternative<double>(value_); }
    bool isBool() const { return std::holds_alternative<bool>(value_); }
    bool contains(const std::string& key) const { return isObject() && object().count(key) != 0; }
    std::size_t size() const { return isArray() ? arrayValue().size() : isObject() ? object().size() : 0; }

    const Json& at(const std::string& key) const {
        if (!isObject()) throw std::invalid_argument("JSON value must be an object");
        const auto found = object().find(key);
        if (found == object().end()) throw std::invalid_argument("Missing JSON field: " + key);
        return found->second;
    }
    Json& operator[](const std::string& key) {
        if (!isObject()) value_ = Object{};
        return std::get<Object>(value_)[key];
    }
    const Array& arrayValue() const {
        if (!isArray()) throw std::invalid_argument("JSON value must be an array");
        return std::get<Array>(value_);
    }
    const Object& object() const {
        if (!isObject()) throw std::invalid_argument("JSON value must be an object");
        return std::get<Object>(value_);
    }
    std::string string() const {
        if (!isString()) throw std::invalid_argument("JSON value must be a string");
        return std::get<std::string>(value_);
    }
    int integer() const {
        if (!isNumber() || !std::isfinite(std::get<double>(value_)) ||
            std::floor(std::get<double>(value_)) != std::get<double>(value_) ||
            std::get<double>(value_) < std::numeric_limits<int>::min() ||
            std::get<double>(value_) > std::numeric_limits<int>::max())
            throw std::invalid_argument("JSON value must be an integer");
        return static_cast<int>(std::get<double>(value_));
    }
    bool boolean() const {
        if (!isBool()) throw std::invalid_argument("JSON value must be a boolean");
        return std::get<bool>(value_);
    }
    std::string stringOr(const std::string& key, const std::string& fallback) const { return contains(key) ? at(key).string() : fallback; }
    int intOr(const std::string& key, int fallback) const { return contains(key) ? at(key).integer() : fallback; }
    bool boolOr(const std::string& key, bool fallback) const { return contains(key) ? at(key).boolean() : fallback; }
    void push(Json value) {
        if (!isArray()) value_ = Array{};
        std::get<Array>(value_).push_back(std::move(value));
    }
    std::string dump() const { std::ostringstream output; write(output, *this); return output.str(); }

private:
    class Parser {
    public:
        explicit Parser(const std::string& text) : text_(text) {}
        Json value() {
            whitespace();
            if (position_ >= text_.size()) throw std::invalid_argument("Empty JSON body");
            const char c = text_[position_];
            if (c == '{') return objectValue();
            if (c == '[') return arrayValue();
            if (c == '"') return stringValue();
            if (c == 't') { literal("true"); return true; }
            if (c == 'f') { literal("false"); return false; }
            if (c == 'n') { literal("null"); return nullptr; }
            return numberValue();
        }
        void finish() { whitespace(); if (position_ != text_.size()) throw std::invalid_argument("Unexpected text after JSON value"); }
    private:
        void whitespace() { while (position_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[position_]))) ++position_; }
        void expect(char value) { whitespace(); if (position_ >= text_.size() || text_[position_] != value) throw std::invalid_argument(std::string("Expected '") + value + "'"); ++position_; }
        void literal(const char* value) { const std::string expected(value); if (text_.substr(position_, expected.size()) != expected) throw std::invalid_argument("Invalid JSON literal"); position_ += expected.size(); }
        Json objectValue() {
            Object result; expect('{'); whitespace();
            if (position_ < text_.size() && text_[position_] == '}') { ++position_; return result; }
            for (;;) {
                whitespace(); if (position_ >= text_.size() || text_[position_] != '"') throw std::invalid_argument("Object keys must be strings");
                const std::string key = stringValue().string(); expect(':'); result[key] = value(); whitespace();
                if (position_ < text_.size() && text_[position_] == '}') { ++position_; break; }
                expect(',');
            }
            return result;
        }
        Json arrayValue() {
            Array result; expect('['); whitespace();
            if (position_ < text_.size() && text_[position_] == ']') { ++position_; return result; }
            for (;;) {
                result.push_back(value()); whitespace();
                if (position_ < text_.size() && text_[position_] == ']') { ++position_; break; }
                expect(',');
            }
            return result;
        }
        Json stringValue() {
            expect('"'); std::string result;
            while (position_ < text_.size()) {
                char c = text_[position_++];
                if (c == '"') return result;
                if (c == '\\') {
                    if (position_ >= text_.size()) throw std::invalid_argument("Invalid string escape");
                    c = text_[position_++];
                    if (c == '"' || c == '\\' || c == '/') result.push_back(c);
                    else if (c == 'b') result.push_back('\b'); else if (c == 'f') result.push_back('\f');
                    else if (c == 'n') result.push_back('\n'); else if (c == 'r') result.push_back('\r'); else if (c == 't') result.push_back('\t');
                    else if (c == 'u') {
                        if (position_ + 4 > text_.size()) throw std::invalid_argument("Invalid Unicode escape");
                        unsigned code = 0;
                        for (int i = 0; i < 4; ++i) { const char h = text_[position_++]; code *= 16; if (h >= '0' && h <= '9') code += h - '0'; else if (h >= 'a' && h <= 'f') code += h - 'a' + 10; else if (h >= 'A' && h <= 'F') code += h - 'A' + 10; else throw std::invalid_argument("Invalid Unicode escape"); }
                        if (code < 0x80) result.push_back(static_cast<char>(code)); else if (code < 0x800) { result.push_back(static_cast<char>(0xC0 | code >> 6)); result.push_back(static_cast<char>(0x80 | code & 0x3F)); } else { result.push_back(static_cast<char>(0xE0 | code >> 12)); result.push_back(static_cast<char>(0x80 | code >> 6 & 0x3F)); result.push_back(static_cast<char>(0x80 | code & 0x3F)); }
                    } else throw std::invalid_argument("Unsupported string escape");
                } else { if (static_cast<unsigned char>(c) < 0x20) throw std::invalid_argument("Control character in string"); result.push_back(c); }
            }
            throw std::invalid_argument("Unterminated JSON string");
        }
        Json numberValue() {
            const std::size_t start = position_;
            if (position_ < text_.size() && text_[position_] == '-') ++position_;
            while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_;
            if (position_ < text_.size() && text_[position_] == '.') { ++position_; while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_; }
            if (position_ < text_.size() && (text_[position_] == 'e' || text_[position_] == 'E')) { ++position_; if (position_ < text_.size() && (text_[position_] == '+' || text_[position_] == '-')) ++position_; while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_; }
            if (start == position_) throw std::invalid_argument("Invalid JSON value");
            try { return std::stod(text_.substr(start, position_ - start)); } catch (...) { throw std::invalid_argument("Invalid JSON number"); }
        }
        const std::string& text_; std::size_t position_{0};
    };

    static void escaped(std::ostream& out, const std::string& value) {
        out << '"';
        for (const unsigned char c : value) {
            switch (c) { case '"': out << "\\\""; break; case '\\': out << "\\\\"; break; case '\b': out << "\\b"; break; case '\f': out << "\\f"; break; case '\n': out << "\\n"; break; case '\r': out << "\\r"; break; case '\t': out << "\\t"; break; default: if (c < 0x20) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec; else out << c; }
        }
        out << '"';
    }
    static void write(std::ostream& out, const Json& json) {
        if (std::holds_alternative<std::nullptr_t>(json.value_)) out << "null";
        else if (const auto* booleanValue = std::get_if<bool>(&json.value_)) out << (*booleanValue ? "true" : "false");
        else if (const auto* numberValue = std::get_if<double>(&json.value_)) { if (std::floor(*numberValue) == *numberValue) out << std::fixed << std::setprecision(0) << *numberValue; else out << std::setprecision(15) << *numberValue; }
        else if (const auto* stringValue = std::get_if<std::string>(&json.value_)) escaped(out, *stringValue);
        else if (const auto* values = std::get_if<Array>(&json.value_)) { out << '['; for (std::size_t i = 0; i < values->size(); ++i) { if (i) out << ','; write(out, (*values)[i]); } out << ']'; }
        else { out << '{'; bool first = true; for (const auto& [key, value] : std::get<Object>(json.value_)) { if (!first) out << ','; first = false; escaped(out, key); out << ':'; write(out, value); } out << '}'; }
    }
    Value value_;
};

} // namespace minios::web
