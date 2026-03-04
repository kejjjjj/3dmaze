#include <string>
#include <iostream>
#include <cstdlib>
#include <limits>

#include "3dmaze.hpp"
#include "export.hpp"

struct Preferences {
    std::string wallTexture{ "ch_brick_wall_07" };
    double corridor_randomness{ 0.5 };
    float ladderSize{ 32.f };
    std::int32_t inputSize{ 41 };
    std::uint16_t blocksize{ 512 };
    bool useRandomness{ false };
    bool visualCues{ true };
    bool showSolution{ false };
};

static void PrintHelp()
{
    std::cout <<
        R"(Maze Generator

Options:
  --size=N            Input size (even, >= 6)
  --blocksize=N       Block size (> 0)
  --ladder=N          Ladder size (> 0)
  --randomness=F      Corridor randomness [0.0 - 1.0]
  --texture=NAME      Wall texture name
  --showSolution      Highlight solution path
  --useRandomness     Randomly extrude and rotate walls
  --visualCues        Light intensity decreases as you walk along the correct path
  --help              Show this help
)";
}

static bool Validate(const Preferences& p)
{
    if (p.inputSize < 3 || p.inputSize % 2 == 0) {
        std::cerr << "Invalid size (must be odd and >= 3)\n";
        return false;
    }

    if (p.blocksize == 0) {
        std::cerr << "Blocksize must be > 0\n";
        return false;
    }

    if (p.ladderSize <= 0.f) {
        std::cerr << "Ladder size must be > 0\n";
        return false;
    }

    if (p.corridor_randomness < 0.0 || p.corridor_randomness > 1.0) {
        std::cerr << "Randomness must be between 0.0 and 1.0\n";
        return false;
    }

    return true;
}

static bool ParseArgs(int argc, char** argv, Preferences& prefs)
{
    for (int i = 1; i < argc; ++i) {

        std::string arg = argv[i];

        const auto value = [&](const std::string& key) {
            return arg.substr(key.size());
        };

        if (arg == "--help") {
            PrintHelp();
            return false;
        }
        else if (arg.starts_with("--size="))
            prefs.inputSize = std::stoi(value("--size="));

        else if (arg.starts_with("--blocksize="))
            prefs.blocksize =
            static_cast<std::uint16_t>(std::stoi(value("--blocksize=")));

        else if (arg.starts_with("--ladder="))
            prefs.ladderSize = std::stof(value("--ladder="));

        else if (arg.starts_with("--randomness="))
            prefs.corridor_randomness =
            std::stod(value("--randomness="));

        else if (arg.starts_with("--texture="))
            prefs.wallTexture = value("--texture=");

        else if (arg == "--showSolution")
            prefs.showSolution = true;

        else if (arg == "--useRandomness")
            prefs.useRandomness = true;

        else if (arg == "--visualCues")
            prefs.visualCues = true;

        else {
            std::cerr << "Unknown argument: " << arg << "\n";
            return false;
        }
    }

    return Validate(prefs);
}

int main(int argc, char** argv)
{
    Preferences prefs;

    if (!ParseArgs(argc, argv, prefs))
        return 0;

    while (true) {

        Maze3D maze(prefs.inputSize, prefs.inputSize, prefs.inputSize);

        maze.generate({ .corridor_randomness = prefs.corridor_randomness });

        if (!maze.solve()) {
            std::cout << "Maze is NOT solvable\n";
            continue;
        }

        std::cout << "Maze is solvable\n";

        MapExporter exporter(maze);

        if (exporter.Export({
                .wallTexture = prefs.wallTexture,
                .ladderSize = prefs.ladderSize,
                .blocksize = prefs.blocksize,
                .useRandomness = prefs.useRandomness,
                .visualCues = prefs.visualCues,
                .showSolution = prefs.showSolution
            }))
            std::cout << "exported\n";
        else
            std::cout << "export failure!\n";

        break;
    }

    return 0;
}