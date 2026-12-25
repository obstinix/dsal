#pragma once

#include "record_file.hpp"

namespace dsal {

// A hashed index maps an id to its record number, so a lookup reads the file only once.
// Ids that share an index slot are resolved by linear probing.
class DirectAccessFile {
public:
    static constexpr int slots = 10;

    explicit DirectAccessFile(std::iostream& file) : file_(file), index_(slots, Entry{-1, -1}) {}

    // Returns the record number, or -1.
    int find(int id, Trace& t) const {
        for (int i = 0; i < slots; i++) {
            int slot = (id % slots + i) % slots;
            t.after(Op::Compare, "Look for id " + str(id) + " in index slot " + str(slot), show(slot, "compare", -1));
            if (index_[slot].record < 0) return -1;
            if (index_[slot].id == id) return index_[slot].record;
        }
        return -1;
    }

    std::optional<Record> read(int id, Trace& t) const {
        int number = find(id, t);
        if (number < 0) return std::nullopt;
        std::optional<Record> record = readRecord(file_, number);
        t.after(Op::Read, "Jump straight to byte " + str(number * Record::size), show(-1, "", number, "active"));
        return record;
    }

    bool full() const { return count_ == slots; }

    bool add(const Record& record, Trace& t) {
        if (full() || find(record.id, t) >= 0) return false;
        int slot = record.id % slots;
        while (index_[slot].record >= 0) slot = (slot + 1) % slots;
        index_[slot] = Entry{record.id, count_};
        writeRecord(file_, count_++, record);
        t.after(Op::Write, "Append the record and note its number in slot " + str(slot), show(slot, "write", count_ - 1, "write"));
        return true;
    }

    bool update(const Record& record, Trace& t) {
        int number = find(record.id, t);
        if (number < 0) return false;
        writeRecord(file_, number, record);
        t.after(Op::Write, "Overwrite record " + str(number) + " in place", show(-1, "", number, "write"));
        return true;
    }

private:
    struct Entry {
        int id;
        int record;
    };

    std::vector<Panel> show(int slot, const char* kind, int record, const char* recordKind = "") const {
        std::vector<std::string> cells;
        for (const Entry& entry : index_) cells.push_back(entry.record < 0 ? "" : str(entry.id) + " → " + str(entry.record));
        return {row("Index: id → record", cells, {{slot, kind}}), filePanel(file_, count_, record, recordKind)};
    }

    std::iostream& file_;
    std::vector<Entry> index_;
    int count_ = 0;
};

}  // namespace dsal
