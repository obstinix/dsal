#pragma once

#include <optional>

#include "../trace.hpp"

namespace dsal {

class CircularQueue {
public:
    explicit CircularQueue(int capacity) : slots_(capacity) {}

    bool push(int value, Trace& t) {
        if (count_ == capacity()) {
            t.before(Op::Compare, "The queue is full, " + str(value) + " is rejected", show("compare", front_));
            return false;
        }
        int back = (front_ + count_) % capacity();
        slots_[back] = value;
        count_++;
        t.after(Op::Write, "Store " + str(value) + " in slot " + str(back), show("write", back));
        return true;
    }

    std::optional<int> pop(Trace& t) {
        if (count_ == 0) {
            t.before(Op::Compare, "The queue is empty, nothing to remove", show("compare", front_));
            return std::nullopt;
        }
        int value = slots_[front_];
        front_ = (front_ + 1) % capacity();
        count_--;
        t.after(Op::Write, "Remove " + str(value) + " and advance the front to slot " + str(front_), show("active", front_));
        return value;
    }

    std::vector<int> values() const {
        std::vector<int> out;
        for (int i = 0; i < count_; i++) out.push_back(slots_[(front_ + i) % capacity()]);
        return out;
    }

private:
    int capacity() const { return static_cast<int>(slots_.size()); }

    std::vector<Panel> show(const char* kind, int slot) const {
        std::vector<std::string> cells(slots_.size());
        for (int i = 0; i < count_; i++) cells[(front_ + i) % capacity()] = str(slots_[(front_ + i) % capacity()]);
        return {row("Slots", cells, {{slot, kind}}, {{"front", front_}}), row("Queue, front first", values())};
    }

    std::vector<int> slots_;
    int front_ = 0;
    int count_ = 0;
};

}  // namespace dsal
