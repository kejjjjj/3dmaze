#pragma once

#include <fstream>
#include <array>
#include <string>
#include <random>

class Maze3D;
struct Box;

struct ExporterData {
	std::string wallTexture{ "ch_brick_wall_07" };
	float ladderSize{ 512.f / 8.f };
	std::uint16_t blocksize{ 512 };
	bool useRandomness{ false };
	bool visualCues{ true };
	bool showSolution{ false };
};

struct MapExporter {
	
	explicit MapExporter(Maze3D& m) : maze(m), rng(std::random_device{}()) {}

	[[nodiscard]] bool Export(const ExporterData& flags);

private:

	enum class eTextures {
		posZ,
		posX,
		posY,
		negX,
		negY,
		negZ,
	};

	struct brush_t {
		float origin[3]{};
		float mins[3]{};
		float maxs[3]{};
		bool is_wall{};
		bool is_solve_cell{};
		std::array<std::string, 6> textures{};
		std::array<float, 6> tex_rotations{0, 0, 0, 0, 0, 0};

	};

	void WriteMapRelatedUnnecessaryStuff();

	void RandomlyExtendBrushOutward(brush_t& brush);
	[[nodiscard]] brush_t CreateBrush(std::int32_t x, std::int32_t y, std::int32_t z, float blocksize);
	[[nodiscard]] brush_t CreateBrush(const Box& box, float blocksize);
	[[nodiscard]] void WriteLadder(std::int32_t& idx, brush_t& brush);

	void WriteBrush(const brush_t& brush, std::int32_t index, bool isNonColliding=false);
	void WriteBrushContents(const brush_t& brush);

	void WriteLightGrid(std::int32_t index);
	void WriteSkybox(std::int32_t& index);
	void WriteBarriers(std::int32_t& index);
	void WriteEndPlatform(std::int32_t);

	void WriteTriggers(std::int32_t& index);


	void WriteEntities(std::int32_t index);
	void WriteSpawnPoint(std::int32_t index);
	void WriteLight(std::int32_t& index, brush_t& brush, std::int32_t cellIndex, std::int32_t maxDist, std::int32_t& numLights);

	void WriteEntity(std::int32_t index, const float* origin, const std::string_view& classname, float* angles={});
	void WriteEntityModel(std::int32_t index, const float* origin, const std::string_view& classname, float* angles = {}, const float modelscale=1);
	void WriteEntityLight(std::int32_t index, const float* origin, const float* color, float radius = 200, float intensity = 1);
	void WriteTrigger(std::int32_t index, brush_t& brush, const std::string_view& hintstring);

	Maze3D& maze;
	std::ofstream ss;
	ExporterData flags;
	brush_t endPlatform;
	std::mt19937 rng;

};