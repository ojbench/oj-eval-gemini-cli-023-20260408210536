#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include "exceptions.hpp"
#include <cstddef>

namespace sjtu {

template <class T> class deque {
private:
    static const int C = 500;
    struct Block {
        T* data;
        int head;
        int sz;
        Block* prev;
        Block* next;

        Block() : head(0), sz(0), prev(nullptr), next(nullptr) {
            data = reinterpret_cast<T*>(operator new(sizeof(T) * C));
        }
        ~Block() {
            for (int i = 0; i < sz; ++i) {
                data[(head + i) % C].~T();
            }
            operator delete(data);
        }

        void push_back(const T& val) {
            new (data + (head + sz) % C) T(val);
            sz++;
        }

        void push_front(const T& val) {
            head = (head - 1 + C) % C;
            new (data + head) T(val);
            sz++;
        }

        void pop_back() {
            data[(head + sz - 1) % C].~T();
            sz--;
        }

        void pop_front() {
            data[head].~T();
            head = (head + 1) % C;
            sz--;
        }

        T& at(int idx) {
            return data[(head + idx) % C];
        }

        void insert(int idx, const T& val) {
            if (idx == 0) {
                push_front(val);
                return;
            }
            if (idx == sz) {
                push_back(val);
                return;
            }
            if (idx < sz / 2) {
                head = (head - 1 + C) % C;
                new (data + head) T(data[(head + 1) % C]);
                for (int i = 1; i < idx; ++i) {
                    data[(head + i) % C] = data[(head + i + 1) % C];
                }
                data[(head + idx) % C] = val;
            } else {
                new (data + (head + sz) % C) T(data[(head + sz - 1) % C]);
                for (int i = sz - 1; i > idx; --i) {
                    data[(head + i) % C] = data[(head + i - 1) % C];
                }
                data[(head + idx) % C] = val;
            }
            sz++;
        }

        void erase(int idx) {
            if (idx == 0) {
                pop_front();
                return;
            }
            if (idx == sz - 1) {
                pop_back();
                return;
            }
            if (idx < sz / 2) {
                for (int i = idx; i > 0; --i) {
                    data[(head + i) % C] = data[(head + i - 1) % C];
                }
                pop_front();
            } else {
                for (int i = idx; i < sz - 1; ++i) {
                    data[(head + i) % C] = data[(head + i + 1) % C];
                }
                pop_back();
            }
        }
    };

    Block* head_block;
    Block* tail_block;
    int total_size;

    void split(Block* b) {
        Block* new_b = new Block();
        int half = b->sz / 2;
        for (int i = half; i < b->sz; ++i) {
            new_b->push_back(b->at(i));
        }
        int remove_cnt = b->sz - half;
        for (int i = 0; i < remove_cnt; ++i) {
            b->pop_back();
        }
        new_b->next = b->next;
        new_b->prev = b;
        if (b->next) b->next->prev = new_b;
        else tail_block = new_b;
        b->next = new_b;
    }

    void merge(Block* b) {
        Block* next_b = b->next;
        for (int i = 0; i < next_b->sz; ++i) {
            b->push_back(next_b->at(i));
        }
        b->next = next_b->next;
        if (next_b->next) next_b->next->prev = b;
        else tail_block = b;
        delete next_b;
    }

public:
    int get_global_idx(Block* b, int idx) const {
        if (!b) return total_size;
        int res = idx;
        Block* curr = b->prev;
        while (curr) {
            res += curr->sz;
            curr = curr->prev;
        }
        return res;
    }

    class const_iterator;
    class iterator {
    public:
        const deque* dq;
        Block* b;
        int idx;

        iterator(const deque* dq = nullptr, Block* b = nullptr, int idx = 0) : dq(dq), b(b), idx(idx) {}

        iterator operator+(const int &n) const {
            if (n < 0) return *this - (-n);
            iterator res = *this;
            res.idx += n;
            while (res.b && res.idx >= res.b->sz) {
                if (res.b->next) {
                    res.idx -= res.b->sz;
                    res.b = res.b->next;
                } else {
                    if (res.idx > res.b->sz) throw invalid_iterator();
                    break;
                }
            }
            return res;
        }
        iterator operator-(const int &n) const {
            if (n < 0) return *this + (-n);
            iterator res = *this;
            res.idx -= n;
            while (res.b && res.idx < 0) {
                if (res.b->prev) {
                    res.b = res.b->prev;
                    res.idx += res.b->sz;
                } else {
                    throw invalid_iterator();
                }
            }
            return res;
        }

        int operator-(const iterator &rhs) const {
            if (dq != rhs.dq) throw invalid_iterator();
            return dq->get_global_idx(b, idx) - dq->get_global_idx(rhs.b, rhs.idx);
        }
        iterator &operator+=(const int &n) {
            *this = *this + n;
            return *this;
        }
        iterator &operator-=(const int &n) {
            *this = *this - n;
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        iterator &operator++() {
            if (!b) throw invalid_iterator();
            idx++;
            if (idx == b->sz && b->next) {
                b = b->next;
                idx = 0;
            }
            return *this;
        }
        iterator operator--(int) {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }
        iterator &operator--() {
            if (!b) throw invalid_iterator();
            if (idx == 0) {
                if (!b->prev) throw invalid_iterator();
                b = b->prev;
                idx = b->sz - 1;
            } else {
                idx--;
            }
            return *this;
        }

        T &operator*() const {
            if (!b || idx < 0 || idx >= b->sz) throw invalid_iterator();
            return b->at(idx);
        }
        T *operator->() const noexcept {
            return &b->at(idx);
        }

        bool operator==(const iterator &rhs) const {
            return dq == rhs.dq && b == rhs.b && idx == rhs.idx;
        }
        bool operator==(const const_iterator &rhs) const {
            return dq == rhs.dq && b == rhs.b && idx == rhs.idx;
        }
        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }
    };

    class const_iterator {
    public:
        const deque* dq;
        Block* b;
        int idx;

        const_iterator(const deque* dq = nullptr, Block* b = nullptr, int idx = 0) : dq(dq), b(b), idx(idx) {}
        const_iterator(const iterator& other) : dq(other.dq), b(other.b), idx(other.idx) {}

        const_iterator operator+(const int &n) const {
            if (n < 0) return *this - (-n);
            const_iterator res = *this;
            res.idx += n;
            while (res.b && res.idx >= res.b->sz) {
                if (res.b->next) {
                    res.idx -= res.b->sz;
                    res.b = res.b->next;
                } else {
                    if (res.idx > res.b->sz) throw invalid_iterator();
                    break;
                }
            }
            return res;
        }
        const_iterator operator-(const int &n) const {
            if (n < 0) return *this + (-n);
            const_iterator res = *this;
            res.idx -= n;
            while (res.b && res.idx < 0) {
                if (res.b->prev) {
                    res.b = res.b->prev;
                    res.idx += res.b->sz;
                } else {
                    throw invalid_iterator();
                }
            }
            return res;
        }

        int operator-(const const_iterator &rhs) const {
            if (dq != rhs.dq) throw invalid_iterator();
            return dq->get_global_idx(b, idx) - dq->get_global_idx(rhs.b, rhs.idx);
        }
        const_iterator &operator+=(const int &n) {
            *this = *this + n;
            return *this;
        }
        const_iterator &operator-=(const int &n) {
            *this = *this - n;
            return *this;
        }

        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        const_iterator &operator++() {
            if (!b) throw invalid_iterator();
            idx++;
            if (idx == b->sz && b->next) {
                b = b->next;
                idx = 0;
            }
            return *this;
        }
        const_iterator operator--(int) {
            const_iterator tmp = *this;
            --(*this);
            return tmp;
        }
        const_iterator &operator--() {
            if (!b) throw invalid_iterator();
            if (idx == 0) {
                if (!b->prev) throw invalid_iterator();
                b = b->prev;
                idx = b->sz - 1;
            } else {
                idx--;
            }
            return *this;
        }

        const T &operator*() const {
            if (!b || idx < 0 || idx >= b->sz) throw invalid_iterator();
            return b->at(idx);
        }
        const T *operator->() const noexcept {
            return &b->at(idx);
        }

        bool operator==(const iterator &rhs) const {
            return dq == rhs.dq && b == rhs.b && idx == rhs.idx;
        }
        bool operator==(const const_iterator &rhs) const {
            return dq == rhs.dq && b == rhs.b && idx == rhs.idx;
        }
        bool operator!=(const iterator &rhs) const {
            return !(*this == rhs);
        }
        bool operator!=(const const_iterator &rhs) const {
            return !(*this == rhs);
        }
    };

    deque() : head_block(nullptr), tail_block(nullptr), total_size(0) {}
    
    deque(const deque &other) : head_block(nullptr), tail_block(nullptr), total_size(other.total_size) {
        Block* b = other.head_block;
        while (b) {
            Block* new_b = new Block();
            for (int i = 0; i < b->sz; ++i) {
                new_b->push_back(b->at(i));
            }
            if (!head_block) {
                head_block = tail_block = new_b;
            } else {
                tail_block->next = new_b;
                new_b->prev = tail_block;
                tail_block = new_b;
            }
            b = b->next;
        }
    }

    ~deque() {
        clear();
    }

    deque &operator=(const deque &other) {
        if (this == &other) return *this;
        clear();
        total_size = other.total_size;
        Block* b = other.head_block;
        while (b) {
            Block* new_b = new Block();
            for (int i = 0; i < b->sz; ++i) {
                new_b->push_back(b->at(i));
            }
            if (!head_block) {
                head_block = tail_block = new_b;
            } else {
                tail_block->next = new_b;
                new_b->prev = tail_block;
                tail_block = new_b;
            }
            b = b->next;
        }
        return *this;
    }

    T &at(const size_t &pos) {
        if (pos >= total_size) throw index_out_of_bound();
        Block* b = head_block;
        size_t p = pos;
        while (b && p >= b->sz) {
            p -= b->sz;
            b = b->next;
        }
        return b->at(p);
    }
    const T &at(const size_t &pos) const {
        if (pos >= total_size) throw index_out_of_bound();
        Block* b = head_block;
        size_t p = pos;
        while (b && p >= b->sz) {
            p -= b->sz;
            b = b->next;
        }
        return b->at(p);
    }
    T &operator[](const size_t &pos) {
        return at(pos);
    }
    const T &operator[](const size_t &pos) const {
        return at(pos);
    }

    const T &front() const {
        if (total_size == 0) throw container_is_empty();
        return head_block->at(0);
    }
    const T &back() const {
        if (total_size == 0) throw container_is_empty();
        return tail_block->at(tail_block->sz - 1);
    }

    iterator begin() {
        return iterator(this, head_block, 0);
    }
    const_iterator cbegin() const {
        return const_iterator(this, head_block, 0);
    }

    iterator end() {
        if (!tail_block) return iterator(this, nullptr, 0);
        return iterator(this, tail_block, tail_block->sz);
    }
    const_iterator cend() const {
        if (!tail_block) return const_iterator(this, nullptr, 0);
        return const_iterator(this, tail_block, tail_block->sz);
    }

    bool empty() const {
        return total_size == 0;
    }

    size_t size() const {
        return total_size;
    }

    void clear() {
        Block* b = head_block;
        while (b) {
            Block* next = b->next;
            delete b;
            b = next;
        }
        head_block = tail_block = nullptr;
        total_size = 0;
    }

    iterator insert(iterator pos, const T &value) {
        if (pos.dq != this) throw invalid_iterator();
        if (pos.b == nullptr) {
            if (total_size != 0) throw invalid_iterator();
            push_back(value);
            return begin();
        }
        
        Block* b = pos.b;
        int idx = pos.idx;
        
        if (b == tail_block && idx == b->sz) {
            push_back(value);
            return iterator(this, tail_block, tail_block->sz - 1);
        }
        
        if (b->sz == C) {
            split(b);
            if (idx > b->sz) {
                idx -= b->sz;
                b = b->next;
            } else if (idx == b->sz) {
                b = b->next;
                idx = 0;
            }
        }
        
        b->insert(idx, value);
        total_size++;
        return iterator(this, b, idx);
    }

    iterator erase(iterator pos) {
        if (pos.dq != this || pos.b == nullptr || (pos.b == tail_block && pos.idx == pos.b->sz)) {
            throw invalid_iterator();
        }
        
        Block* b = pos.b;
        int idx = pos.idx;
        
        b->erase(idx);
        total_size--;
        
        iterator ret;
        if (idx < b->sz) {
            ret = iterator(this, b, idx);
        } else {
            if (b->next) ret = iterator(this, b->next, 0);
            else ret = iterator(this, b, b->sz);
        }
        
        if (b->sz == 0) {
            Block* next_b = b->next;
            Block* prev_b = b->prev;
            if (prev_b) prev_b->next = next_b;
            else head_block = next_b;
            if (next_b) next_b->prev = prev_b;
            else tail_block = prev_b;
            
            if (ret.b == b) {
                if (next_b) ret = iterator(this, next_b, 0);
                else if (prev_b) ret = iterator(this, prev_b, prev_b->sz);
                else ret = iterator(this, nullptr, 0);
            }
            delete b;
        } else if (b->next && b->sz + b->next->sz <= C * 3 / 4) {
            int old_sz = b->sz;
            bool ret_in_next = (ret.b == b->next);
            int ret_idx = ret.idx;
            merge(b);
            if (ret_in_next) {
                ret = iterator(this, b, old_sz + ret_idx);
            }
        } else if (b->prev && b->prev->sz + b->sz <= C * 3 / 4) {
            int prev_sz = b->prev->sz;
            bool ret_in_b = (ret.b == b);
            int ret_idx = ret.idx;
            Block* prev = b->prev;
            merge(b->prev);
            if (ret_in_b) {
                ret = iterator(this, prev, prev_sz + ret_idx);
            }
        }
        
        return ret;
    }

    void push_back(const T &value) {
        if (total_size == 0) {
            head_block = tail_block = new Block();
            head_block->push_back(value);
            total_size = 1;
            return;
        }
        if (tail_block->sz == C) {
            split(tail_block);
        }
        tail_block->push_back(value);
        total_size++;
    }

    void pop_back() {
        if (total_size == 0) throw container_is_empty();
        tail_block->pop_back();
        total_size--;
        if (tail_block->sz == 0) {
            Block* b = tail_block;
            tail_block = tail_block->prev;
            if (tail_block) tail_block->next = nullptr;
            else head_block = nullptr;
            delete b;
        } else if (tail_block->prev && tail_block->prev->sz + tail_block->sz <= C * 3 / 4) {
            merge(tail_block->prev);
        }
    }

    void push_front(const T &value) {
        if (total_size == 0) {
            head_block = tail_block = new Block();
            head_block->push_front(value);
            total_size = 1;
            return;
        }
        if (head_block->sz == C) {
            split(head_block);
        }
        head_block->push_front(value);
        total_size++;
    }

    void pop_front() {
        if (total_size == 0) throw container_is_empty();
        head_block->pop_front();
        total_size--;
        if (head_block->sz == 0) {
            Block* b = head_block;
            head_block = head_block->next;
            if (head_block) head_block->prev = nullptr;
            else tail_block = nullptr;
            delete b;
        } else if (head_block->next && head_block->sz + head_block->next->sz <= C * 3 / 4) {
            merge(head_block);
        }
    }
};

} // namespace sjtu

#endif