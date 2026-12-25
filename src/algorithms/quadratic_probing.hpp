#pragma once

#include "hash_table.hpp"

namespace dsal {

// Quadratic probing can miss free slots, so a key may stay unplaced even when the table is not full.
inline HashResult quadraticProbing(const std::vector<int>& keys, int size, Trace& t) {
    HashResult table{Slots(size), {}};
    for (int key : keys) {
        int home = key % size;
        bool placed = false;
        for (int i = 0; i < size && !placed; i++) {
            int slot = (home + i * i) % size;
            t.after(Op::Compare, "Key " + str(key) + ": try slot (" + str(home) + " + " + str(i) + "²) mod " + str(size) + " = " + str(slot), {slotRow(table.slots, {{slot, "compare"}})});
            if (table.slots[slot] == key) {
                placed = true;
            } else if (!table.slots[slot]) {
                table.slots[slot] = key;
                t.after(Op::Write, "Slot " + str(slot) + " is free, store " + str(key), {slotRow(table.slots, {{slot, "write"}})});
                placed = true;
            }
        }
        if (!placed) table.unplaced.push_back(key);
    }
    return table;
}

}  // namespace dsal
