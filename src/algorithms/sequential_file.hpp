#pragma once

#include "record_file.hpp"

namespace dsal {

// Records in arrival order. Finding one means reading from the start of the file.
class SequentialFile {
public:
    explicit SequentialFile(std::iostream& file) : file_(file) {
        while (readRecord(file_, count_)) count_++;
    }

    int find(int id, Trace& t) {
        for (int i = 0; i < count_; i++) {
            Record record = *readRecord(file_, i);
            t.after(Op::Compare, "Read record " + str(i) + ": is id " + str(record.id) + " equal to " + str(id) + "?", show(i, "compare"));
            if (record.id == id) return i;
        }
        return -1;
    }

    bool add(const Record& record, Trace& t) {
        if (find(record.id, t) >= 0) return false;
        writeRecord(file_, count_++, record);
        t.after(Op::Write, "Append id " + str(record.id) + " at byte " + str((count_ - 1) * Record::size), show(count_ - 1, "write"));
        return true;
    }

    bool update(const Record& record, Trace& t) {
        int number = find(record.id, t);
        if (number < 0) return false;
        writeRecord(file_, number, record);
        t.after(Op::Write, "Overwrite record " + str(number) + " in place", show(number, "write"));
        return true;
    }

    // Closes the gap by moving every later record one place forward.
    bool remove(int id, Trace& t) {
        int number = find(id, t);
        if (number < 0) return false;
        for (int i = number + 1; i < count_; i++) {
            writeRecord(file_, i - 1, *readRecord(file_, i));
            t.after(Op::Write, "Move record " + str(i) + " to place " + str(i - 1), show(i - 1, "write"));
        }
        count_--;
        t.after(Op::Done, "The file now holds " + str(count_) + " records", show(-1, ""));
        return true;
    }

    std::vector<Record> records() {
        std::vector<Record> out;
        for (int i = 0; i < count_; i++) out.push_back(*readRecord(file_, i));
        return out;
    }

private:
    std::vector<Panel> show(int active, const char* kind) { return {filePanel(file_, count_, active, kind)}; }

    std::iostream& file_;
    int count_ = 0;
};

}  // namespace dsal
