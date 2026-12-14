# Portal Snake

Snake with a rat to hunt, in two versions: a browser game and a terminal game in C++.

## Play in the browser

Open `index.html` in any modern browser. No install or build step is needed.

- Easy, Medium and Hard levels, each with its own best score
- Portal walls (wrap around) or solid brick walls
- A new block after every 5 rats
- Sound effects, with a mute button
- Works with keyboard, mouse or touch

| Action | Control |
|---|---|
| Steer | Arrow keys, WASD, swipe or on-screen buttons |
| Start / pause | Space, or tap the board |
| Sound on / off | M |

## Play in the terminal

A simpler version with portal walls, obstacles and a speed-up for each fruit.

```
g++ -std=c++17 snake.cpp -o snake
./snake          # Windows: .\snake.exe
```

Controls: W, A, S, D to move and Q to quit.

## Run the tests

The tests cover the browser game's rules and need Node.js.

```
node tests/test.js
```

## Licence

MIT. See `LICENSE`.
