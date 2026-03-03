#include <iostream>
#include <algorithm>
#include <queue>

#include "3dmaze.hpp"

bool Maze3D::solve() {
    std::vector<std::int32_t> parent(voxel_w * voxel_h * voxel_d, -1);
    distance = std::vector<std::int32_t>(voxel_w * voxel_h * voxel_d, -1);

    const auto start = Node{ 1,1,1 };
    const auto goalIdx = index(voxel_w - 2, voxel_h - 2, voxel_d - 2);

    std::queue<Node> q;
    q.push(start);
    distance[index(start.x, start.y, start.z)] = 0;

    while (!q.empty()) {
        const auto n = q.front(); q.pop();
        const auto currIdx = index(n.x, n.y, n.z);

        if (currIdx == goalIdx) {
            // reconstruct path
            int p = currIdx;
            while (p != -1) {
                grid[p].is_solve_cell = true;
                p = parent[p];
            }
            return true;
        }

        for (const auto& d : directions) {
            const auto nx = n.x + d.dx;
            const auto ny = n.y + d.dy;
            const auto nz = n.z + d.dz;

            if (!inBounds(nx, ny, nz)) 
                continue;

            const auto nextIdx = index(nx, ny, nz);
            if (distance[nextIdx] != -1) 
                continue; // already visited
            if (grid[nextIdx].is_wall) 
                continue;

            distance[nextIdx] = distance[currIdx] + 1;
            q.push({ nx,ny,nz });
        }
    }

    return false;
}

void Maze3D::generateVoxelMaze() {
    std::vector<std::array<std::int32_t, 3>> active;

    auto carve = [&](auto x, auto y, auto z) { grid[index(x, y, z)].is_wall = false; };

    // start at random odd cell
    active.push_back({ 1,1,1 });
    carve(1, 1, 1);

    std::uniform_real_distribution<> prob(0.0, 1.0);

    while (!active.empty()) {
        std::int32_t i;
        if (prob(rng) < mazeData.corridor_randomness)
            i = static_cast<std::int32_t>(active.size()) - 1;  // newest
        else
            i = std::uniform_int_distribution<>(0, static_cast<std::int32_t>(active.size()) - 1)(rng); // random

        auto [x, y, z] = active[i];

        std::vector<std::array<std::int32_t, 3>> neighbors;
        const std::int32_t dirs[6][3] = { {2,0,0},{-2,0,0},{0,2,0},{0,-2,0},{0,0,2},{0,0,-2} };

        for (auto& d : dirs) {
            const auto nx = x + d[0], ny = y + d[1], nz = z + d[2];
            if (nx < 0 || ny < 0 || nz < 0 || nx >= voxel_w || ny >= voxel_h || nz >= voxel_d)
                continue;
            if (grid[index(nx, ny, nz)].is_wall)
                neighbors.push_back({ nx,ny,nz });
        }

        if (!neighbors.empty()) {
            auto [nx, ny, nz] = neighbors[std::uniform_int_distribution<>(0, static_cast<std::int32_t>(neighbors.size()) - 1)(rng)];
            // carve wall between
            carve((x + nx) / 2, (y + ny) / 2, (z + nz) / 2);
            carve(nx, ny, nz);
            active.push_back({ nx,ny,nz });
        }
        else {
            active.erase(active.begin() + i);
        }
    }

    addDeadEnds();
}
void Maze3D::addDeadEnds() {
    for (auto k = 0; k < voxel_w * voxel_h * voxel_d / 50; ++k) {
        const std::int32_t x = 1 + 2 * (rng() % (width));
        const std::int32_t y = 1 + 2 * (rng() % (height));
        const std::int32_t z = 1 + 2 * (rng() % (depth));
        if (!grid[index(x, y, z)].is_wall) {
            // randomly carve a short spur
            std::int32_t dirs[6][3] = { {2,0,0},{-2,0,0},{0,2,0},{0,-2,0},{0,0,2},{0,0,-2} };
            std::shuffle(std::begin(dirs), std::end(dirs), rng);
            for (const auto& d : dirs) {
                const auto nx = x + d[0], ny = y + d[1], nz = z + d[2];
                if (nx < 0 || ny < 0 || nz < 0 || nx >= voxel_w || ny >= voxel_h || nz >= voxel_d) continue;
                if (grid[index(nx, ny, nz)].is_wall) {
                    grid[index((x + nx) / 2, (y + ny) / 2, (z + nz) / 2)].is_wall = false;
                    grid[index(nx, ny, nz)].is_wall = false;
                    break;
                }
            }
        }
    }
}
void Maze3D::computeIntersections() {
    const std::int32_t dirs[6][3] = { {1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} };

    for (auto z = 0; z < voxel_d; ++z) {
        for (auto y = 0; y < voxel_h; ++y) {
            for (auto x = 0; x < voxel_w; ++x) {

                const auto idx = index(x, y, z);
                if (grid[idx].is_wall)
                    continue;

                auto openCount = 0;
                for (const auto& d : dirs) {
                    const auto nx = x + d[0], ny = y + d[1], nz = z + d[2];
                    if (inBounds(nx, ny, nz) && !grid[index(nx, ny, nz)].is_wall)
                        ++openCount;
                }

                grid[idx].is_intersection = (openCount > 1);
                grid[idx].is_deadend = (openCount == 1);

            }
        }
    }
}
std::vector<Box> Maze3D::mergeWalls() {

    const auto MAX_X = voxel_w - 2;
    const auto MAX_Y = voxel_h - 2;
    const auto MAX_Z = voxel_d - 2; // exclude ceiling

    markOuterBoundaryWalls();

    std::vector<Box> result;
    std::vector<bool> used(voxel_w * voxel_h * voxel_d, false);

    for (auto z = MIN_Z; z <= MAX_Z; ++z){
        for (auto y = MIN_Y; y <= MAX_Y; ++y){
            for (auto x = MIN_X; x <= MAX_X; ++x){

                const auto startIdx = index(x, y, z);

                if (used[startIdx] || !grid[startIdx].is_wall)
                    continue;

                auto maxX = x;
                while (maxX + 1 <= MAX_X &&
                    grid[index(maxX + 1, y, z)].is_wall &&
                    !used[index(maxX + 1, y, z)])
                    maxX++;

                auto maxY = y;
                auto expandY = true;
                while (expandY && maxY + 1 <= MAX_Y) {
                    for (auto xi = x; xi <= maxX; ++xi)
                        if (!grid[index(xi, maxY + 1, z)].is_wall ||
                            used[index(xi, maxY + 1, z)]) {
                            expandY = false;
                            break;
                        }
                    if (expandY) maxY++;
                }

                auto maxZ = z;
                auto expandZ = true;
                while (expandZ && maxZ + 1 <= MAX_Z) {
                    for (auto yi = y; yi <= maxY; ++yi)
                        for (auto xi = x; xi <= maxX; ++xi)
                            if (!grid[index(xi, yi, maxZ + 1)].is_wall ||
                                used[index(xi, yi, maxZ + 1)]) {
                                expandZ = false;
                                break;
                            }
                    if (expandZ) maxZ++;
                }

                for (auto zz = z; zz <= maxZ; ++zz)
                    for (auto yy = y; yy <= maxY; ++yy)
                        for (auto xx = x; xx <= maxX; ++xx)
                            used[index(xx, yy, zz)] = true;

                result.push_back({
                    x, y, z,
                    maxX - x + 1,
                    maxY - y + 1,
                    maxZ - z + 1
                });
            }
        }
    }
    return result;
}
std::vector<Box> Maze3D::mergeTallEmptySpaces() {

    const auto MAX_X = voxel_w - 2;
    const auto MAX_Y = voxel_h - 2;
    const auto MAX_Z = voxel_d - 1; // exclude ceiling

    std::vector<Box> result;
    std::vector<bool> used(voxel_w * voxel_h * voxel_d, false);

    for (auto z = MIN_Z; z <= MAX_Z; ++z) {
        for (auto y = MIN_Y; y <= MAX_Y; ++y) {
            for (auto x = MIN_X; x <= MAX_X; ++x) {
                auto startIdx = index(x, y, z);

                if (used[startIdx] || grid[startIdx].is_wall)
                    continue;

                // Expand only upward in Z
                auto maxZ = z;

                while (maxZ + 1 < MAX_Z) {
                    auto nextIdx = index(x, y, maxZ + 1);

                    if (grid[nextIdx].is_wall || used[nextIdx])
                        break;

                    maxZ++;
                }

                const auto _height = maxZ - z + 1;

                if (_height >= 2) {

                    for (auto zz = z; zz <= maxZ; ++zz)
                        used[index(x, y, zz)] = true;

                    result.push_back({
                        x, y, z,
                        1,      // width
                        1,      // depth
                        _height  // vertical size
                    });
                }
            }
        }
    }
    return result;
}
void Maze3D::markOuterBoundaryWalls() {

    // X faces
    for (int z = 0; z < voxel_d; ++z)
        for (int y = 0; y < voxel_h; ++y) {
            grid[index(0, y, z)].is_wall = true;
            grid[index(voxel_w - 1, y, z)].is_wall = true;
        }

    // Y faces
    for (int z = 0; z < voxel_d; ++z)
        for (int x = 0; x < voxel_w; ++x) {
            grid[index(x, 0, z)].is_wall = true;
            grid[index(x, voxel_h - 1, z)].is_wall = true;
        }

    // Z faces (floor + ceiling)
    for (int y = 0; y < voxel_h; ++y)
        for (int x = 0; x < voxel_w; ++x) {
            //grid[index(x, y, 0)].is_wall = true;               // floor
            grid[index(x, y, voxel_d - 1)].is_wall = true;    // ceiling
       }
}