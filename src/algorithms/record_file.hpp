#pragma once

#include <cstdint>
#include <iostream>
#include <optional>

#include "../trace.hpp"

namespace dsal {

// One fixed-length record: a 4-byte little-endian id followed by two zero-padded 16-byte fields.
struct Record {
    static constexpr int textSize = 16;
    static constexpr int size = 4 + 2 * textSize;

    int id;
    std::string name;
    std::string city;
};

// Streams must be opened in binary mode: text mode would alter bytes such as 0x0A on some systems.
inline void writeRecord(std::iostream& file, int number, const Record& record) {
    std::string bytes(Record::size, '\0');
    for (int i = 0; i < 4; i++) bytes[i] = static_cast<char>(static_cast<std::uint32_t>(record.id) >> (8 * i));
    bytes.replace(4, record.name.size(), record.name);
    bytes.replace(4 + Record::textSize, record.city.size(), record.city);
    file.clear();
    file.seekp(static_cast<std::streamoff>(number) * Record::size);
    file.write(bytes.data(), Record::size);
    file.flush();
}

inline std::optional<Record> readRecord(std::iostream& file, int number) {
    std::string bytes(Record::size, '\0');
    file.clear();
    file.seekg(static_cast<std::streamoff>(number) * Record::size);
    if (!file.read(bytes.data(), Record::size)) return std::nullopt;
    std::uint32_t id = 0;
    for (int i = 0; i < 4; i++) id |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[i])) << (8 * i);
    return Record{static_cast<int>(id), bytes.substr(4, Record::textSize).c_str(),
                  bytes.substr(4 + Record::textSize).c_str()};
}

inline Panel filePanel(std::iostream& file, int count, int active, const char* kind) {
    std::vector<std::vector<std::string>> rows;
    for (int i = 0; i < count; i++) {
        std::optional<Record> record = readRecord(file, i);
        if (record) rows.push_back({str(i), str(i * Record::size), str(record->id), record->name, record->city});
    }
    std::vector<CellMark> marks;
    for (int column = 0; column < 5; column++) marks.push_back({active, column, kind});
    return table("File", {"record", "byte", "id", "name", "city"}, rows, marks);
}

}  // namespace dsal
