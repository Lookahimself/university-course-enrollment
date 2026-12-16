#pragma once
// Binary heap priority queue (hand-written, no std::priority_queue).
// `Before(a, b) == true` means `a` has HIGHER priority and leaves the queue first.
//   push / pop : O(log n)      top : O(1)
#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds {

template <typename T, typename Before>
class PriorityQueue {
public:
    explicit PriorityQueue(Before before = Before()) : before_(before) {}

    bool empty() const { return heap_.empty(); }
    std::size_t size() const { return heap_.size(); }
    void clear() { heap_.clear(); }

    const T& top() const {
        if (heap_.empty()) throw std::out_of_range("PriorityQueue::top on empty queue");
        return heap_.front();
    }

    void push(T value) {
        heap_.push_back(std::move(value));
        siftUp(heap_.size() - 1);
    }

    T pop() {
        if (heap_.empty()) throw std::out_of_range("PriorityQueue::pop on empty queue");
        T out = std::move(heap_.front());
        heap_.front() = std::move(heap_.back());
        heap_.pop_back();
        if (!heap_.empty()) siftDown(0);
        return out;
    }

private:
    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t parent = (i - 1) / 2;
            if (!before_(heap_[i], heap_[parent])) break;
            std::swap(heap_[i], heap_[parent]);
            i = parent;
        }
    }

    void siftDown(std::size_t i) {
        const std::size_t n = heap_.size();
        for (;;) {
            std::size_t left = 2 * i + 1, right = left + 1, best = i;
            if (left < n && before_(heap_[left], heap_[best])) best = left;
            if (right < n && before_(heap_[right], heap_[best])) best = right;
            if (best == i) return;
            std::swap(heap_[i], heap_[best]);
            i = best;
        }
    }

    std::vector<T> heap_;
    Before before_;
};

}  // namespace ds
