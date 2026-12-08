#include "file_io.hpp"
#include "stream_slot_policy.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "line %d: %s\n", __LINE__, #x); std::exit(1); } } while (false)

int main() {
    for (int capacity = 0; capacity <= 3; ++capacity) {
        for (int current = -1; current < capacity; ++current) {
            for (int pending = -1; pending < capacity; ++pending) {
                if (current >= 0 && current == pending) continue;
                const int slot = streaming::demandSlot(capacity, current, pending);
                bool alternate = false;
                for (int i = 0; i < capacity; ++i)
                    if (i != current && i != pending) alternate = true;
                if (slot >= 0) {
                    CHECK(slot < capacity && slot != pending);
                    CHECK(!alternate || slot != current);
                } else CHECK(!alternate && current < 0);
            }
        }
    }
    constexpr std::size_t reserve=4*1024*1024, slot=800000;
    CHECK(!streaming::optionalSlotFits(reserve,slot+64,slot));
    CHECK(!streaming::optionalSlotFits(reserve+slot-1,slot+64,slot));
    CHECK(!streaming::optionalSlotFits(reserve+slot,slot+63,slot));
    CHECK(streaming::optionalSlotFits(reserve+slot,slot+64,slot));
    CHECK(!streaming::optionalSlotFits(0,0,slot));
    CHECK(streaming::demandSlot(-1, 0, -1) == -1);
    CHECK(streaming::demandSlot(4, 0, 1) == -1);
    // A speculative read must never overwrite either live owner.
    CHECK(streaming::roomVictim({8, 9, -1}, 3, 0, 1, 10) == 2);
    CHECK(streaming::roomVictim({8, 9, 10}, 3, 1, -1, 11) == 0);
    CHECK(streaming::roomVictim({8, 9, 10}, 3, 1, -1, 7) == 2);
    CHECK(streaming::roomVictim({8, 9, 10}, 2, 0, 1, 11) == -1);
    CHECK(streaming::roomVictim({8, 9, 10}, 3, 0, 2, 10) == 1);
    CHECK(streaming::roomVictim({8, 9, 10}, 4, -1, -1, 0) == -1);
    CHECK(streaming::roomVictim({8, 9, 10}, 3, -1, -1, 64) == -1);
    CHECK(streaming::demandSlot(2, 0, 1) == 0);
    CHECK(streaming::demandSlot(1, -1, 0) == -1);
    CHECK(streaming::matchingPrediction(1, 14, 14));
    CHECK(!streaming::matchingPrediction(1, 14, 15));
    CHECK(!streaming::matchingPrediction(-1, 14, 14));
    FILE* file = std::tmpfile();
    CHECK(file);
    const int fd = fileno(file);
    static std::array<unsigned char, 65539> input{}, output{};
    for (std::size_t i = 0; i < input.size(); ++i) input[i] = static_cast<unsigned char>(i % 251);
    CHECK(std::fwrite(input.data(), 1, input.size(), file) == input.size());
    CHECK(std::fflush(file) == 0);
    auto rewind = [&] { CHECK(lseek(fd, 0, SEEK_SET) == 0); };
    rewind(); CHECK(file_io::readExact(fd, output.data(), output.size())); CHECK(input == output);
    CHECK(file_io::atEnd(fd));
    rewind(); CHECK(!file_io::atEnd(fd));
    rewind(); std::size_t size = 99;
    CHECK(file_io::readBounded(fd, output.data(), output.size(), size)); CHECK(size == input.size()); CHECK(output == input);
    rewind(); output.fill(0xff);
    CHECK(!file_io::readBounded(fd, output.data(), output.size()-1, size)); CHECK(size == input.size()-1); CHECK(output.back() == 0xff);
    rewind(); CHECK(file_io::readBounded(fd, nullptr, 0, size) == false && size == 0);
    CHECK(lseek(fd, -2, SEEK_END) >= 0); output.fill(0xff);
    CHECK(file_io::readBounded(fd, output.data(), 8, size)); CHECK(size == 2 && output[2] == 0xff);
    CHECK(lseek(fd, -2, SEEK_END) >= 0); CHECK(!file_io::readExact(fd, output.data(), 3));
    CHECK(!file_io::readExact(-1, output.data(), 1)); CHECK(!file_io::readExact(fd, nullptr, 1));
    CHECK(!file_io::readBounded(-1, output.data(), 1, size) && size == 0);
    CHECK(std::fclose(file) == 0);
    std::puts("Streaming slot ownership and bounded I/O regressions passed");
}
