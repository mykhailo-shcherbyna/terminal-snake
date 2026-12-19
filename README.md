# Terminal Snake

The classic Snake game in your terminal, written in modern C++ (C++23).
It needs nothing but the C++ standard library and the POSIX terminal interface.

```text
################# Terminal Snake #################
#                                                #
#                                                #
#                                                #
#                                                #
#                                                #
#                   oooo@                        #
#                   o                            #
#                   o                            #
#             ooooooo                            #
#                                                #
#                                                #
#                                                #
#                                                #
#                                *               #
#                                                #
#                                                #
#                                                #
#                                                #
#                                                #
#                                                #
#                                                #
#                                                #
#                                                #
##################################################
```

## How to play

Steer the snake (its head is `@`) to the treats (`*`). Every treat makes it one segment longer.
The round ends when the snake runs into a wall or into itself, and you win when it fills the whole board.

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` | Move up, left, down, right |
| `R` | Play again after a round ends |
| `Q` or `Ctrl+C` | Quit |

## Requirements

- Linux. Keyboard input uses the POSIX `termios` interface, so other Unix-like systems may work too, but only Linux has been tested. Windows is not supported.
- A C++23 compiler that provides `<print>`, such as GCC 14 or newer.
- CMake 3.16 or newer.
- A terminal window at least 50 columns wide and 28 lines tall. The common default of 80×24 is too short.

To check which versions you have, run `g++ --version` and `cmake --version`. On Debian and Ubuntu, `sudo apt install build-essential cmake` installs both. If your GCC is older than 14, see [Troubleshooting](#troubleshooting).

## Build and run

In short, run these commands from the project folder:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/TerminalSnake
```

The rest of this section explains them for anyone new to building C++ programs.

C++ source code has to be compiled into a program before it can run. This project uses CMake for that. CMake reads [`CMakeLists.txt`](CMakeLists.txt), which lists the source files and the settings they need, then finds the compiler on your computer and works out the commands that compile them. You use CMake in two steps, *configure* and *build*, and then start the game with a third command.

Open a terminal in the project folder, the one that contains `CMakeLists.txt`, and run all the commands from there.

### 1. Configure

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

CMake checks your compiler and writes the build instructions into a new folder called `build`. Nothing is compiled yet, and you only need to do this once.

- `-S .` says where the source code is. `.` means the current folder.
- `-B build` says where to build. Everything CMake creates, including the finished program, goes into the `build` folder, and your source files are left untouched. You can delete `build` at any time and start again from this step.
- `-DCMAKE_BUILD_TYPE=Release` sets a CMake option (that's what `-D` does). `Release` makes a fast, optimized program without the `assert` checks. While you work on the code, use `Debug` instead: the program is slower, but it keeps the checks and works with a debugger.

When it succeeds, the last line of the output is `-- Build files have been written to: …`.

### 2. Build

```bash
cmake --build build
```

This compiles the code into the program `build/TerminalSnake`. The output shows two stages: compiling `main.cpp` into machine code, then linking it into the finished program. It may take several seconds, and the last line is `[100%] Built target TerminalSnake`.

Run this command again after every change to the code. If you change `CMakeLists.txt`, it repeats the configure step by itself.

### 3. Run

```bash
./build/TerminalSnake
```

`./` means "starting from the current folder". Linux looks for programs only in a few system folders, so a program that isn't installed has to be started by its path. Make the terminal window big enough first (see [Requirements](#requirements)).

IDEs such as Qt Creator, CLion and Visual Studio Code (with the CMake Tools extension) can open `CMakeLists.txt` and do these steps for you. The game needs a real terminal, though, so set the IDE to run it in a terminal window instead of its output panel.

### Install (optional)

```bash
sudo cmake --install build
```

This copies the program into `/usr/local/bin`, one of the folders where Linux looks for programs, so you can then start the game from any folder by typing `TerminalSnake`. `sudo` runs the command as administrator, which is needed to write to a system folder. To uninstall, delete the copy with `sudo rm /usr/local/bin/TerminalSnake`.

### Troubleshooting

- **The terminal can't find `cmake`, or CMake says `No CMAKE_CXX_COMPILER could be found`:** CMake or the C++ compiler isn't installed. See [Requirements](#requirements).
- **`fatal error: print: No such file or directory`:** the compiler is too old. `<print>` needs GCC 14 or newer. If a newer GCC is installed next to the old one, for example as `g++-14`, delete the `build` folder and configure again with that compiler:

  ```bash
  rm -rf build
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++-14
  ```

  Then continue with step 2.

- **`The source directory … does not appear to contain CMakeLists.txt`:** the terminal isn't in the project folder. Go there with `cd` and try again.
- **`tcgetattr() failed to get terminal attributes`:** the game was started without a terminal, for example in an IDE's output panel. Run it from a terminal window.
- **Anything else:** delete the `build` folder with `rm -rf build` and start again from step 1.

## How it works

- **Keyboard:** the terminal is switched to raw mode with `termios`, so keys arrive immediately, without Enter and without being printed. The original settings are restored on exit, including after `Ctrl+C`.
- **Input thread:** a background thread reads keys into a small queue. The game takes at most one turn per move, so two quick turns are applied on two consecutive moves and the snake can never reverse into itself.
- **Drawing:** each frame is drawn over the previous one with ANSI escape codes instead of clearing the screen, which avoids flicker.
- **Speed:** terminal cells are about twice as tall as they are wide, so vertical moves take twice as long, which keeps the snake equally fast in every direction.

## Project structure

| File | Contents |
| --- | --- |
| `main.cpp` | Starts the game and reports errors |
| `include/Game.h` | Game loop, rules and drawing |
| `include/Terminal.h` | Raw keyboard mode, the key-reading thread and cursor handling |
| `include/Snake.h` | The snake's body and direction |
| `include/Grid.h` | The board's cells and walls |
| `include/Point.h`, `include/Direction.h` | Small helper types |

## License

MIT, see [LICENSE](LICENSE).
