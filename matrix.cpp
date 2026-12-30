// MathExplains, video 1: Monopoly
// The same answer as simulation.cpp, with zero dice rolls.
// Same two simplifications: a full deck for every card, and nobody pays to leave jail early.

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <vector>

// A state is everything that decides what can happen next:
//   0 to 119   square + 40 * (doubles in a row: 0, 1 or 2)
//   120 to 122 locked in jail, on the 1st, 2nd or 3rd try
const int STATES = 123, JAIL = 10, LOCKED = 120;

using Matrix = std::vector<std::vector<double>>;
using Row    = std::vector<double>;

// Community Chest: 1 card to Go, 1 card to jail, 14 that don't move us.
void addChest(Row& next, int square, int doubles, double chance) {
    next[40 * doubles]          += chance / 16;
    next[LOCKED]                += chance / 16;
    next[40 * doubles + square] += chance * 14 / 16;
}

// Chance: 10 of the 16 cards move us.
void addChance(Row& next, int square, int doubles, double chance) {
    const int    base    = 40 * doubles;
    const double card    = chance / 16;
    const int    railway = square == 7 ? 15 : square == 22 ? 25 : 5;
    const int    utility = square == 22 ? 28 : 12;
    for (int target : {0, 24, 11, 5, 39}) next[base + target] += card;
    next[LOCKED]         += card;
    next[base + railway] += 2 * card;
    next[base + utility] += card;
    if (square == 36) addChest(next, 33, doubles, card);   // back 3 = Community Chest
    else              next[base + square - 3] += card;
    next[base + square]  += 6 * card;
}

// Where can we end up after stopping on `square`?
void addLanding(Row& next, int square, int doubles, double chance) {
    if      (square == 30)                                next[LOCKED] += chance;
    else if (square == 7 || square == 22 || square == 36) addChance(next, square, doubles, chance);
    else if (square == 2 || square == 17 || square == 33) addChest(next, square, doubles, chance);
    else                                                  next[40 * doubles + square] += chance;
}

// Adds one possible roll (a, b) to the row of `state`.
void addRoll(Row& next, int state, int a, int b, double chance) {
    const bool isDouble = (a == b);
    if (state >= LOCKED) {
        const bool lastTry = (state == LOCKED + 2);
        if (isDouble || lastTry) addLanding(next, JAIL + a + b, 0, chance);
        else                     next[state + 1] += chance;
        return;
    }
    const int doubles = state / 40, square = state % 40;
    if (isDouble && doubles == 2) next[LOCKED] += chance;
    else addLanding(next, (square + a + b) % 40, isDouble ? doubles + 1 : 0, chance);
}

Row multiply(const Row& share, const Matrix& P) {
    Row result(STATES, 0.0);
    for (int from = 0; from < STATES; ++from)
        for (int to = 0; to < STATES; ++to)
            result[to] += share[from] * P[from][to];
    return result;
}

int main() {
    const auto start = std::chrono::steady_clock::now();
    // Every roll that could happen, from every state.
    Matrix P(STATES, Row(STATES, 0.0));
    for (int state = 0; state < STATES; ++state)
        for (int a = 1; a <= 6; ++a)
            for (int b = 1; b <= 6; ++b)
                addRoll(P[state], state, a, b, 1.0 / 36);

    // Pour the sand: 50 multiplications, 0 dice rolls.
    Row share(STATES, 0.0);
    share[0] = 1.0;                       // everyone starts on Go
    for (int step = 0; step < 50; ++step)
        share = multiply(share, P);

    // Add up the states that belong to the same square.
    std::array<double, 40> square{};
    for (int s = 0; s < STATES; ++s)
        square[s >= LOCKED ? JAIL : s % 40] += share[s];
    const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - start;

    // How far off are we? Keep pouring until nothing changes any more, then compare.
    Row settled = share;
    for (int step = 0; step < 2000; ++step) settled = multiply(settled, P);
    std::array<double, 40> exact{};
    for (int s = 0; s < STATES; ++s) exact[s >= LOCKED ? JAIL : s % 40] += settled[s];
    double worst = 0;
    for (int i = 0; i < 40; ++i) worst = std::max(worst, 100 * std::abs(square[i] - exact[i]));

    std::array<int, 40> order{};
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int x, int y) { return square[x] > square[y]; });
    std::cout << "Top 5 squares after 0 rolls\n" << std::fixed << std::setprecision(2);
    for (int i = 0; i < 5; ++i)
        std::cout << "Square " << order[i] << ": " << 100 * square[order[i]] << "%\n";
    std::cout << "Off by up to " << std::setprecision(4) << worst << " percentage points\n"
              << "Time: " << std::setprecision(1) << time.count() << " ms\n";
}
