// SPDX-License-Identifier: GPL-3.0-or-later
// Emit checked scalar fields once for the CSS, C and font checks.
#include "record.hpp"
using namespace records;
static void emit(const string &key, const Value &v) {
    if (v.type == Value::Object) {
        for (const auto &item : v.fields) {
            require(!item.first.empty() && item.first.find_first_not_of(
                "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == string::npos,
                "Invalid design key");
            emit(key+"."+item.first, item.second);
        }
    } else if (v.type == Value::Number || v.type == Value::Text) {
        require(v.scalar.find('\0') == string::npos, "Invalid design field");
        std::cout << key << '\0' << v.scalar << '\0';
    }
}
int main(int argc, char **argv) try {
    require(argc == 2, "Expected the design contract");
    auto design=load(argv[1]);
    for (auto key : {"typography","palette","theme","metrics"})
        emit(string(".")+key,design.at(key));
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
