// MathExplains, video 1: Monopoly
// The dice program: one token, two dice, "Go to Jail", doubles, jail turns and both card decks.
//
// Two simplifications, the same in both programs:
//   1. Every card comes from a full, freshly shuffled deck. Real decks remember which cards are gone.
//   2. Nobody pays $50 or uses a card to leave jail early. You wait for a double or the third try.

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <initializer_list>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>

// Names of the squares, so our results are readable. Index = square number.
const std::array<std::string, 40> NAMES = {
    "Go", "Mediterranean Avenue", "Community Chest 1", "Baltic Avenue", "Income Tax",
    "Reading Railroad", "Oriental Avenue", "Chance 1", "Vermont Avenue", "Connecticut Avenue",
    "Jail", "St. Charles Place", "Electric Company", "States Avenue", "Virginia Avenue",
    "Pennsylvania Railroad", "St. James Place", "Community Chest 2", "Tennessee Avenue", "New York Avenue",
    "Free Parking", "Kentucky Avenue", "Chance 2", "Indiana Avenue", "Illinois Avenue",
    "B&O Railroad", "Atlantic Avenue", "Ventnor Avenue", "Water Works", "Marvin Gardens",
    "Go To Jail", "Pacific Avenue", "North Carolina Avenue", "Community Chest 3", "Pennsylvania Avenue",
    "Short Line", "Chance 3", "Park Place", "Luxury Tax", "Boardwalk"};

const int SQUARES    = 40;
const int JAIL       = 10;
const int GO_TO_JAIL = 30;

// Everything we must remember between two rolls. The square alone is not enough:
// what happens next also depends on earlier doubles and on being locked in jail.
struct Token {
    int  position    = 0;      // the square we stand on
    int  doubles     = 0;      // doubles rolled in a row during this turn (0, 1 or 2)
    bool inJail      = false;  // locked up, not just visiting
    int  failedTries = 0;      // failed attempts to roll a double in jail (0, 1 or 2)
};

void sendToJail(Token& token) {
    token.position    = JAIL;
    token.doubles     = 0;
    token.inJail      = true;
    token.failedTries = 0;
}

// The first square in `targets` that we reach when walking forward from `from`.
int nextOf(int from, std::initializer_list<int> targets) {
    int square = from;
    do {
        square = (square + 1) % SQUARES;
    } while (std::find(targets.begin(), targets.end(), square) == targets.end());
    return square;
}

// Community Chest: 16 cards, but only 2 of them move us.
void drawCommunityChest(Token& token, int card) {
    if (card == 0) token.position = 0;      // Advance to Go
    if (card == 1) sendToJail(token);       // Go to Jail
    // cards 2 to 15 are about money, so we stay where we are
}

// Chance: 16 cards, and 10 of them move us.
// `chestCard` is only used if "go back 3" drops us on Community Chest.
void drawChance(Token& token, int card, int chestCard) {
    switch (card) {
        case 0: token.position = 0;  break;                                     // Go
        case 1: token.position = 24; break;                                     // Illinois Avenue
        case 2: token.position = 11; break;                                     // St. Charles Place
        case 3: token.position = 5;  break;                                     // Reading Railroad
        case 4: token.position = 39; break;                                     // Boardwalk
        case 5: sendToJail(token);   break;                                     // Go to Jail
        case 6: token.position = nextOf(token.position, {12, 28}); break;       // next utility
        case 7:                                                                 // next railroad:
        case 8: token.position = nextOf(token.position, {5, 15, 25, 35}); break; // two of these
        case 9:                                                                 // go back 3 squares
            token.position -= 3;
            if (token.position == 33) drawCommunityChest(token, chestCard);
            break;
        default: break;                     // cards 10 to 15 are about money
    }
}

// Plays one roll of the two dice and updates the token.
void playRoll(Token& token, int dieA, int dieB, int chanceCard, int chestCard) {
    const bool isDouble = (dieA == dieB);

    if (token.inJail) {
        // We get out with a double, or on the third try whatever we roll.
        const bool lastTry = (token.failedTries == 2);
        if (!isDouble && !lastTry) {
            ++token.failedTries;
            return;             // still locked up, so we don't move
        }
        token.inJail      = false;
        token.failedTries = 0;
        token.doubles     = 0;  // a double that frees us does not give an extra roll
    } else if (isDouble) {
        ++token.doubles;
        if (token.doubles == 3) {
            sendToJail(token);  // three doubles in a row counts as speeding
            return;
        }
    } else {
        token.doubles = 0;      // no double, so the turn ends and the count restarts
    }

    token.position = (token.position + dieA + dieB) % SQUARES;

    switch (token.position) {
        case GO_TO_JAIL:          sendToJail(token);                        break;
        case 7: case 22: case 36: drawChance(token, chanceCard, chestCard); break;
        case 2: case 17: case 33: drawCommunityChest(token, chestCard);     break;
        default: break;
    }
}

// The exact answer in percent, from matrix.cpp. Only used at the end, to measure how far off we are.
const std::array<double, SQUARES> EXACT = {
    2.918262, 2.010029, 1.777508, 2.039764, 2.196594, 2.804960, 2.134574, 0.816363,
    2.190343, 2.171177, 11.527745, 2.559552, 2.615483, 2.176000, 2.425270, 2.636573,
    2.678919, 2.295131, 2.819684, 2.811562, 2.824797, 2.614214, 1.044953, 2.567279,
    2.995492, 2.892847, 2.540084, 2.519201, 2.654752, 2.438722, 0.000000, 2.524915,
    2.476921, 2.229190, 2.357636, 2.292475, 0.817445, 2.061619, 2.055841, 2.486120};

int main() {
    const long ROLLS = 1'000'000;

    std::mt19937 generator(42);                     // fixed seed: same result every run
    std::uniform_int_distribution<int> die(1, 6);
    std::uniform_int_distribution<int> card(0, 15); // each deck has 16 cards

    std::array<long, SQUARES> visits{};             // rolls that ended on each square
    Token token;

    const auto start = std::chrono::steady_clock::now();
    for (long roll = 0; roll < ROLLS; ++roll) {
        const int dieA = die(generator);
        const int dieB = die(generator);
        const int chanceCard = card(generator);     // only used on a card square
        const int chestCard  = card(generator);
        playRoll(token, dieA, dieB, chanceCard, chestCard);
        ++visits[token.position];
    }
    const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - start;

    // Sort the square numbers from most visited to least visited.
    std::array<int, SQUARES> order{};
    std::iota(order.begin(), order.end(), 0);       // fills it with 0, 1, 2, ..., 39
    std::sort(order.begin(), order.end(),
              [&](int a, int b) { return visits[a] > visits[b]; });

    std::cout << "Top 5 squares after " << ROLLS << " rolls\n";
    for (int i = 0; i < 5; ++i) {
        const int    square  = order[i];
        const double percent = 100.0 * visits[square] / ROLLS;
        std::cout << i + 1 << ". " << std::left << std::setw(24) << NAMES[square]
                  << std::fixed << std::setprecision(2) << percent << "%\n";
    }

    double worst = 0;                               // the square that is furthest from the exact answer
    for (int i = 0; i < SQUARES; ++i)
        worst = std::max(worst, std::abs(100.0 * visits[i] / ROLLS - EXACT[i]));
    std::cout << "Off by up to " << std::setprecision(4) << worst << " percentage points\n"
              << "Time: " << std::setprecision(1) << time.count() << " ms\n";
}
