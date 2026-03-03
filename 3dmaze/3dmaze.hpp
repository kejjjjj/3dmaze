#pragma once

#include <vector>
#include <array>
#include <random>
#include <vector>

constexpr auto MIN_X = 1;
constexpr auto MIN_Y = 1;
constexpr auto MIN_Z = 0;

struct Cell {
    bool is_wall = true;
    bool is_solve_cell = false;
    bool is_deadend = false;
    bool is_intersection = false;
};

struct Box {
    std::int32_t x, y, z;
    std::int32_t w, h, d;
};

struct MazeData {
    double corridor_randomness{ 0.5 };
};

class Maze3D {
    friend struct MapExporter;
public:
    Maze3D(std::int32_t vw, std::int32_t vh, std::int32_t vd)
        : voxel_w(vw), voxel_h(vh), voxel_d(vd),
        width((vw - 1) / 2), height((vh - 1) / 2), depth((vd - 1) / 2),
        grid(vw* vh* vd), rng(std::random_device{}()) {}

    inline void generate(const MazeData& data) {
        mazeData = data;
        generateVoxelMaze();
        computeIntersections();
    }
    void generateVoxelMaze();
    void addDeadEnds();
    [[nodiscard]] std::vector<Box> mergeWalls();
    [[nodiscard]] std::vector<Box> mergeTallEmptySpaces();

    [[nodiscard]] bool solve();

private:
    std::int32_t width{}, height{}, depth{};
    std::int32_t voxel_w{}, voxel_h{}, voxel_d{};
    std::vector<Cell> grid;
    std::vector<std::int32_t> distance;
    std::mt19937 rng;
    MazeData mazeData;

    struct Node {
        std::int32_t x, y, z;
    };

    [[nodiscard]] inline auto index(std::int32_t x, std::int32_t y, std::int32_t z) const {
        return x + y * voxel_w + z * voxel_w * voxel_h;
    }

    [[nodiscard]] inline auto inBounds(std::int32_t x, std::int32_t y, std::int32_t z) const {
        return x >= 0 && y >= 0 && z >= 0 && x < voxel_w && y < voxel_h && z < voxel_d;
    }

    void computeIntersections();
    void markOuterBoundaryWalls();

    struct Dir {
        std::int32_t dx, dy, dz;
    };

    const std::array<Dir, 6> directions{ {
        { 1,  0,  0},
        {-1,  0,  0},
        { 0,  1,  0},
        { 0, -1,  0},
        { 0,  0,  1},
        { 0,  0, -1}
    } };

};