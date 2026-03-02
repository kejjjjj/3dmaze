#include "3dmaze.hpp"
#include "export.hpp"

#include <iostream>

int main() {

    while (true) {
        Maze3D maze(20, 20, 20);
        maze.generate({.corridor_randomness = 0.5});

        if (maze.solve()) {
            std::cout << "Maze is solvable\n";
            MapExporter exp(maze);

            if (exp.Export({ .wallTexture = "ch_brick_wall_07", .ladderSize = 32, .blocksize = 512, .showSolution = true }))
                std::cout << "exported\n";
            else
                std::cout << "export failure!";

            break;
        }
        else
            std::cout << "Maze is NOT solvable\n";
    }
    return 0;
}