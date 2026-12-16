#pragma once
// Interval tree: AVL tree keyed by (start, id), every node augmented with the
// maximum end point in its subtree (CLRS ch. 14.3). Intervals are half-open
// [start, end), so 100-115 and 115-130 do NOT overlap.
//   insert / erase        : O(log k)
//   findOverlap           : O(log k) (plus the overlaps it has to step over)
#include <algorithm>
#include <climits>
#include <cstddef>
#include <utility>
#include <vector>

namespace ds {

struct Interval {
    int start;
    int end;
    int id;  // owner id (section index)
};

class IntervalSet {
    struct Node {
        Interval iv;
        int maxEnd;
        int height;
        Node* left;
        Node* right;
    };

public:
    IntervalSet() = default;
    IntervalSet(const IntervalSet& other) : root_(clone(other.root_)), size_(other.size_) {}
    IntervalSet(IntervalSet&& other) noexcept : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }
    IntervalSet& operator=(IntervalSet other) noexcept {
        std::swap(root_, other.root_);
        std::swap(size_, other.size_);
        return *this;
    }
    ~IntervalSet() { destroy(root_); }

    static bool overlaps(int s1, int e1, int s2, int e2) { return s1 < e2 && s2 < e1; }

    std::size_t size() const { return size_; }
    bool empty() const { return size_ == 0; }

    void insert(const Interval& iv) {
        root_ = insert(root_, iv);
        ++size_;
    }

    bool erase(int start, int id) {
        bool removed = false;
        root_ = erase(root_, start, id, removed);
        if (removed) --size_;
        return removed;
    }

    // Id of an interval overlapping [s, e) other than `excludeId`, or -1.
    int findOverlap(int s, int e, int excludeId = -1) const { return search(root_, s, e, excludeId); }

    std::vector<Interval> toVector() const {
        std::vector<Interval> out;
        out.reserve(size_);
        inorder(root_, out);
        return out;
    }

    // Structural self-check used by the unit tests.
    bool validate() const {
        int h = 0, mx = INT_MIN;
        const Interval* prev = nullptr;
        return check(root_, h, mx, prev);
    }

private:
    static bool keyLess(int s1, int id1, int s2, int id2) { return s1 < s2 || (s1 == s2 && id1 < id2); }
    static int height(const Node* n) { return n ? n->height : 0; }
    static int maxEnd(const Node* n) { return n ? n->maxEnd : INT_MIN; }

    static void pull(Node* n) {
        n->height = 1 + std::max(height(n->left), height(n->right));
        n->maxEnd = std::max(n->iv.end, std::max(maxEnd(n->left), maxEnd(n->right)));
    }
    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        pull(y);
        pull(x);
        return x;
    }
    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        pull(x);
        pull(y);
        return y;
    }
    static Node* balance(Node* n) {
        pull(n);
        int bf = height(n->left) - height(n->right);
        if (bf > 1) {
            if (height(n->left->left) < height(n->left->right)) n->left = rotateLeft(n->left);
            return rotateRight(n);
        }
        if (bf < -1) {
            if (height(n->right->right) < height(n->right->left)) n->right = rotateRight(n->right);
            return rotateLeft(n);
        }
        return n;
    }

    static Node* insert(Node* n, const Interval& iv) {
        if (!n) return new Node{iv, iv.end, 1, nullptr, nullptr};
        if (keyLess(iv.start, iv.id, n->iv.start, n->iv.id))
            n->left = insert(n->left, iv);
        else
            n->right = insert(n->right, iv);
        return balance(n);
    }

    static Node* erase(Node* n, int start, int id, bool& removed) {
        if (!n) return nullptr;
        if (keyLess(start, id, n->iv.start, n->iv.id)) {
            n->left = erase(n->left, start, id, removed);
        } else if (start == n->iv.start && id == n->iv.id) {
            removed = true;
            if (!n->left || !n->right) {
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            Node* succ = n->right;
            while (succ->left) succ = succ->left;
            n->iv = succ->iv;
            bool ignored = false;
            n->right = erase(n->right, succ->iv.start, succ->iv.id, ignored);
        } else {
            n->right = erase(n->right, start, id, removed);
        }
        return balance(n);
    }

    static int search(const Node* n, int s, int e, int excludeId) {
        if (!n || n->maxEnd <= s) return -1;  // nothing in this subtree ends after s
        int found = search(n->left, s, e, excludeId);
        if (found != -1) return found;
        if (overlaps(n->iv.start, n->iv.end, s, e) && n->iv.id != excludeId) return n->iv.id;
        if (n->iv.start >= e) return -1;  // right subtree starts even later
        return search(n->right, s, e, excludeId);
    }

    static void inorder(const Node* n, std::vector<Interval>& out) {
        if (!n) return;
        inorder(n->left, out);
        out.push_back(n->iv);
        inorder(n->right, out);
    }
    static Node* clone(const Node* n) {
        if (!n) return nullptr;
        return new Node{n->iv, n->maxEnd, n->height, clone(n->left), clone(n->right)};
    }
    static void destroy(Node* n) {
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
    static bool check(const Node* n, int& h, int& mx, const Interval*& prev) {
        if (!n) {
            h = 0;
            mx = INT_MIN;
            return true;
        }
        int hl, hr, ml, mr;
        if (!check(n->left, hl, ml, prev)) return false;
        if (prev && !keyLess(prev->start, prev->id, n->iv.start, n->iv.id)) return false;
        prev = &n->iv;
        if (!check(n->right, hr, mr, prev)) return false;
        h = 1 + std::max(hl, hr);
        mx = std::max(n->iv.end, std::max(ml, mr));
        return h == n->height && mx == n->maxEnd && hl - hr <= 1 && hr - hl <= 1;
    }

    Node* root_ = nullptr;
    std::size_t size_ = 0;
};

}  // namespace ds
