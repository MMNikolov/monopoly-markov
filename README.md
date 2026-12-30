# Monopoly: 1,000,000 dice rolls vs 50 multiplications

Code for the MathExplains video. Both programs answer the same question: which square do you land on the most?

- `simulation.cpp` rolls the dice a million times and counts.
- `matrix.cpp` never rolls. It puts every possible roll in one table (a Markov chain with 123 states) and multiplies 50 times.

## Run the race yourself

```
g++ -std=c++17 -O2 simulation.cpp -o simulation
g++ -std=c++17 -O2 matrix.cpp -o matrix
./simulation
./matrix
```

On Windows, start them with `.\simulation.exe` and `.\matrix.exe`.

Each program prints its top five squares, how far it is from the exact answer, and its time. Your dice results can differ a little from the video, because compilers turn random numbers into dice in different ways.

## What the model leaves out

- Every card is drawn from a full, freshly shuffled deck.
- Nobody pays $50 or uses a card to leave jail early. If everybody paid at once, jail would drop from about 11.5% to about 6.2%, and it would still be the most visited square.
- No rent, prices, houses or trading. It only tells you where people land.

Monopoly is a trademark of Hasbro. This project is not affiliated with or endorsed by Hasbro.
