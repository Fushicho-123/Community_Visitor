#pragma once

#include <stdexcept>

namespace cvs {

// C++11 兼容的轻量 Optional。只用于简单值对象（都有默认构造函数），
// 避免为了课程项目引入 Boost 或 C++17 的 std::optional。
template <typename T>
class Optional {
public:
    Optional() : hasValue_(false), value_() {}
    Optional(const T& value) : hasValue_(true), value_(value) {}
    Optional(const Optional& other) : hasValue_(other.hasValue_), value_(other.value_) {}
    Optional& operator=(const Optional& other) {
        if (this != &other) {
            hasValue_ = other.hasValue_;
            value_ = other.value_;
        }
        return *this;
    }
    Optional& operator=(const T& value) {
        value_ = value;
        hasValue_ = true;
        return *this;
    }

    bool hasValue() const { return hasValue_; }
    explicit operator bool() const { return hasValue_; }

    const T& value() const {
        if (!hasValue_) {
            throw std::runtime_error("Optional has no value");
        }
        return value_;
    }
    T& value() {
        if (!hasValue_) {
            throw std::runtime_error("Optional has no value");
        }
        return value_;
    }

    const T& operator*() const { return value(); }
    T& operator*() { return value(); }
    const T* operator->() const { return &value(); }
    T* operator->() { return &value(); }

    void reset() { hasValue_ = false; }

private:
    bool hasValue_;
    T value_;
};

} // namespace cvs
