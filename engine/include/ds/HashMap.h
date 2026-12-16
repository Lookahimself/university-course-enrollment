#pragma once
// Separate-chaining hash map and hash set (hand-written, no std::unordered_*).
// Power-of-two bucket count, load factor kept <= 0.75 by doubling.
//   put / find / erase : O(1) average
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace ds {

// FNV-1a for strings.
inline std::size_t hashKey(const std::string& s) {
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return static_cast<std::size_t>(h);
}

// Fibonacci hashing for ints.
inline std::size_t hashKey(int x) {
    std::uint64_t h = static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) * 0x9E3779B97F4A7C15ull;
    return static_cast<std::size_t>(h ^ (h >> 29));
}

template <typename K, typename V>
class HashMap {
    struct Node {
        K key;
        V value;
        Node* next;
    };

public:
    explicit HashMap(std::size_t initialBuckets = 8) : buckets_(roundUp(initialBuckets), nullptr) {}
    HashMap(const HashMap& other) : buckets_(other.buckets_.size(), nullptr) {
        other.forEach([this](const K& k, const V& v) { put(k, v); });
    }
    HashMap(HashMap&& other) noexcept : buckets_(std::move(other.buckets_)), size_(other.size_) {
        other.buckets_.assign(8, nullptr);
        other.size_ = 0;
    }
    HashMap& operator=(HashMap other) noexcept {  // copy-and-swap
        swap(other);
        return *this;
    }
    ~HashMap() { clear(); }

    void swap(HashMap& other) noexcept {
        buckets_.swap(other.buckets_);
        std::swap(size_, other.size_);
    }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    V* find(const K& key) {
        Node* n = locate(key);
        return n ? &n->value : nullptr;
    }
    const V* find(const K& key) const {
        Node* n = locate(key);
        return n ? &n->value : nullptr;
    }
    bool contains(const K& key) const { return locate(key) != nullptr; }

    // Inserts or overwrites. Returns true when the key was new.
    bool put(const K& key, V value) {
        if (Node* n = locate(key)) {
            n->value = std::move(value);
            return false;
        }
        if ((size_ + 1) * 4 > buckets_.size() * 3) rehash(buckets_.size() * 2);
        std::size_t b = index(key);
        buckets_[b] = new Node{key, std::move(value), buckets_[b]};
        ++size_;
        return true;
    }

    bool erase(const K& key) {
        Node** link = &buckets_[index(key)];
        while (*link) {
            if ((*link)->key == key) {
                Node* dead = *link;
                *link = dead->next;
                delete dead;
                --size_;
                return true;
            }
            link = &(*link)->next;
        }
        return false;
    }

    void clear() {
        for (Node*& head : buckets_) {
            while (head) {
                Node* next = head->next;
                delete head;
                head = next;
            }
        }
        size_ = 0;
    }

    template <typename F>
    void forEach(F f) const {
        for (Node* head : buckets_)
            for (Node* n = head; n; n = n->next) f(n->key, n->value);
    }

    std::vector<K> keys() const {
        std::vector<K> out;
        out.reserve(size_);
        forEach([&out](const K& k, const V&) { out.push_back(k); });
        return out;
    }

private:
    static std::size_t roundUp(std::size_t n) {
        std::size_t p = 8;
        while (p < n) p <<= 1;
        return p;
    }
    std::size_t index(const K& key) const { return hashKey(key) & (buckets_.size() - 1); }
    Node* locate(const K& key) const {
        for (Node* n = buckets_[index(key)]; n; n = n->next)
            if (n->key == key) return n;
        return nullptr;
    }
    void rehash(std::size_t newCount) {
        std::vector<Node*> old(newCount, nullptr);
        old.swap(buckets_);
        for (Node* head : old) {
            while (head) {
                Node* next = head->next;
                std::size_t b = index(head->key);
                head->next = buckets_[b];
                buckets_[b] = head;
                head = next;
            }
        }
    }

    std::vector<Node*> buckets_;
    std::size_t size_ = 0;
};

template <typename K>
class HashSet {
public:
    bool insert(const K& key) { return map_.put(key, 1); }
    bool erase(const K& key) { return map_.erase(key); }
    bool contains(const K& key) const { return map_.contains(key); }
    std::size_t size() const { return map_.size(); }
    bool empty() const { return map_.empty(); }
    void clear() { map_.clear(); }
    template <typename F>
    void forEach(F f) const {
        map_.forEach([&f](const K& k, const char&) { f(k); });
    }
    std::vector<K> keys() const { return map_.keys(); }

private:
    HashMap<K, char> map_;
};

}  // namespace ds
