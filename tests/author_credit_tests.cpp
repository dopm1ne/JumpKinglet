#include "author_credit.hpp"
#include <cstring>
#include <cstdio>

int main() {
    constexpr char expected[] = "Reimplementation by dopm1ne";
    const char* actual = ui202::authorCredit();
    if (std::strcmp(actual, expected) != 0 ||
        std::strlen(actual) != ui202::authorPrefixLength + ui202::authorNameLength ||
        actual != ui202::authorCredit()) {
        std::fprintf(stderr, "Author credit regression\n");
        return 1;
    }
    return 0;
}
