#pragma once

#include <utility>

namespace duosound {
// Small COM owner used instead of compiler-/SDK-specific smart-pointer helpers.
template <class T> class ComPtr {
public:
    ComPtr() = default;
    ~ComPtr() { reset(); }
    ComPtr(const ComPtr&) = delete;
    ComPtr& operator=(const ComPtr&) = delete;
    ComPtr(ComPtr&& other) noexcept : ptr_(std::exchange(other.ptr_, nullptr)) {}
    ComPtr& operator=(ComPtr&& other) noexcept { if (this != &other) { reset(); ptr_ = std::exchange(other.ptr_, nullptr); } return *this; }
    T* get() const noexcept { return ptr_; }
    T** put() noexcept { reset(); return &ptr_; }
    T* const* address() const noexcept { return &ptr_; }
    T* operator->() const noexcept { return ptr_; }
    explicit operator bool() const noexcept { return ptr_ != nullptr; }
    void reset(T* value = nullptr) noexcept { if (ptr_) ptr_->Release(); ptr_ = value; }
    T* detach() noexcept { return std::exchange(ptr_, nullptr); }
private:
    T* ptr_ = nullptr;
};
}
