#include <iostream>
#include <string>
#include <vector>
#include "game_data.hpp"
#include "game_state.hpp"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) { std::cerr << "CHECK failed at line " << line << ": " << expr << '\n'; ++g_failures; }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
}

int main() {
    std::vector<std::string> errors;
    GameData data = LoadGameData("data", errors);
    CHECK(errors.empty());
    CHECK(!data.runs.empty());
    if (!data.runs.empty()) {
        GameState state(data, data.runs.front(), 42u);
        CHECK(state.phase == Phase::Ready);
    }
    if (g_failures > 0) { std::cerr << g_failures << " check(s) failed.\n"; return 1; }
    return 0;
}