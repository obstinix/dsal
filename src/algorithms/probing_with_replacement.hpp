#pragma once

#include "hash_table.hpp"

namespace dsal {

// Linear probing with replacement: a key always gets its home slot if the occupant does not belong there.
inline HashResult probingWithReplacement(const std::vector<int>& keys, int size, Trace& t) {
    HashResult table{Slots(size), {}};
    for (int key : keys) {
        int home = key % size;
        int slot = home;
        int probes = 0;
        while (probes < size && table.slots[slot] && table.slots[slot] != key) {
            t.before(Op::Compare, "Slot " + str(slot) + " holds " + str(*table.slots[slot]) + ", keep looking for a free one", {slotRow(table.slots, {{home, "active"}, {slot, "compare"}})});
            slot = (slot + 1) % size;
            probes++;
        }
        if (probes == size) {
            table.unplaced.push_back(key);
            continue;
        }
        if (table.slots[slot] == key) continue;

        if (slot != home && *table.slots[home] % size != home) {
            table.slots[slot] = table.slots[home];
            table.slots[home] = key;
            t.after(Op::Write, str(*table.slots[slot]) + " does not belong in slot " + str(home) + ": move it to " + str(slot) + " and store " + str(key), {slotRow(table.slots, {{home, "write"}, {slot, "write"}})});
        } else {
            table.slots[slot] = key;
            t.after(Op::Write, "Store " + str(key) + " in slot " + str(slot), {slotRow(table.slots, {{slot, "write"}})});
        }
    }
    return table;
}

}  // namespace dsal
