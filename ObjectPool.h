#pragma once

#include <vector>
#include <cstddef>

template<typename T>
class ObjectPool {
public:
    ObjectPool(size_t capacity) : capacity_(capacity) {
        pool_.resize(capacity);
        for (size_t i = 0; i < capacity; ++i) {
            free_list_.push_back(&pool_[i]);
        }
    }

    T* allocate() {
        if (free_list_.empty()) return nullptr;
        T* obj = free_list_.back();
        free_list_.pop_back();
        return obj;
    }

    void deallocate(T* obj) {
        free_list_.push_back(obj);
    }

private:
    size_t capacity_;
    std::vector<T> pool_;
    std::vector<T*> free_list_;
};
