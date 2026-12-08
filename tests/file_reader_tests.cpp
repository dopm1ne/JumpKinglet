#include "file_reader.hpp"

#include <array>
#include <cstdio>
#include <cstdint>
#include <unistd.h>

#define CHECK(expr) do { if (!(expr)) { \
    std::fprintf(stderr, "line %d: %s\n", __LINE__, #expr); return 1; \
} } while (false)

int main() {
    // A private temporary file; no game assets or user saves are needed.
    FILE* file = std::tmpfile();
    CHECK(file != nullptr);
    const int fd = fileno(file);
    CHECK(fd >= 0);
    int reader = fd;
    std::array<unsigned char, 65539> input{};
    std::array<unsigned char, 65539> output{};
    for (std::size_t i = 0; i < input.size(); ++i)
        input[i] = static_cast<unsigned char>(i % 251);
    CHECK(std::fwrite(input.data(), 1, input.size(), file) == input.size());
    CHECK(std::fflush(file) == 0);

    using file_io::Priority;
    std::atomic<bool> urgent{false};
    file_io::ReadHint hint{Priority::Prefetch,&urgent};
    CHECK(hint.current()==Priority::Prefetch);urgent.store(true);CHECK(hint.current()==Priority::Demand);
    CHECK(file_io::ReadHint(Priority::Audio,&urgent).current()==Priority::Audio);
    resources::PromotableReader promoted{fd,&urgent};
    CHECK(resources::readPromotableAt(&promoted,0,output.data(),output.size()));CHECK(input==output);
    file_io::PriorityGate gate;
    gate.arrive(Priority::Prefetch);CHECK(gate.tryEnter(Priority::Prefetch));gate.depart(Priority::Prefetch);
    gate.arrive(Priority::Demand);gate.arrive(Priority::Audio);CHECK(!gate.tryEnter(Priority::Audio));
    gate.leave();CHECK(!gate.tryEnter(Priority::Demand));CHECK(gate.tryEnter(Priority::Audio));gate.depart(Priority::Audio);gate.leave();
    gate.arrive(Priority::Prefetch);CHECK(!gate.tryEnter(Priority::Prefetch));CHECK(gate.tryEnter(Priority::Demand));gate.depart(Priority::Demand);gate.leave();
    CHECK(gate.tryEnter(Priority::Prefetch));gate.depart(Priority::Prefetch);gate.leave();
    gate.recordContention(Priority::Audio);CHECK(gate.contention(Priority::Audio)==1);
    CHECK(file_io::effectiveChunk(65536,Priority::Prefetch)==32768&&file_io::effectiveChunk(65536,Priority::Demand)==65536);
    CHECK(resources::readPrefetchAt(&reader, 0, output.data(), output.size()));CHECK(input==output);
    CHECK(resources::readExactAt(&reader, 0, output.data(), output.size()));
    CHECK(input == output);
    CHECK(resources::readExactAt(&reader, 32766, output.data(), 9));
    for (unsigned i = 0; i < 9; ++i)
        CHECK(output[i] == input[32766 + i]);

    output.fill(0);
    CHECK(!resources::readExactAt(&reader, input.size() - 2, output.data(), 3));
    CHECK(output[0] == input[input.size() - 2]);
    CHECK(output[1] == input[input.size() - 1]);
    CHECK(output[2] == 0);
    CHECK(resources::readExactAt(&reader, input.size(), nullptr, 0));
    CHECK(!resources::readExactAt(&reader, input.size(), output.data(), 1));
    CHECK(!resources::readExactAt(&reader, 0, nullptr, 1));
    CHECK(!resources::readExactAt(nullptr, 0, output.data(), 1));
    int invalid = -1;
    CHECK(!resources::readExactAt(&invalid, 0, output.data(), 1));
    CHECK(lseek(fd,0,SEEK_SET)==0);
    std::array<unsigned char,23> scratch{};
    file_io::BufferedReader buffered(fd,scratch.data(),scratch.size(),Priority::Demand);
    CHECK(buffered.exact(output.data(),11)&&!buffered.end());
    CHECK(buffered.exact(output.data()+11,output.size()-11)&&buffered.end());
    CHECK(output==input&&buffered.bytesRead()==input.size());
    CHECK(!buffered.exact(output.data(),1));
    CHECK(std::fclose(file) == 0);
    std::puts("File reader: multi-chunk, offset, EOF, invalid arguments passed");
}
