#include "export.hpp"
#include "3dmaze.hpp"

#include <filesystem>
#include <string>

using namespace std::string_literals;


bool MapExporter::Export(const ExporterData& _flags)
{
	const auto this_path = std::filesystem::current_path();
	const auto filename = "export"s;
	const auto extension = ".map";

	const auto full_path = this_path / (filename + extension);

	ss = std::ofstream(full_path, std::ios_base::out);
	flags = _flags;

	WriteMapRelatedUnnecessaryStuff();

	std::int32_t brushIdx{};

	//optimize geometry by creating max cuboids
	const auto boxes = maze.mergeWalls();

	for (const auto& box : boxes) {
		auto b = CreateBrush(box, flags.blocksize);

		if (flags.useRandomness) {
			//randomly rotate walls
			if (std::uniform_real_distribution<>(0.0, 1.0)(rng) < 0.5) {
				const auto randInt = std::uniform_int_distribution<>(0, 5)(rng);
				b.tex_rotations[randInt] = static_cast<float>(std::uniform_real_distribution<>(0.0, 360.0)(rng));
			}
			RandomlyExtendBrushOutward(b);
		}
		WriteBrush(b, brushIdx++);
	}

	auto emptyBoxes = maze.mergeTallEmptySpaces();

	for (const auto& box : emptyBoxes) {
		auto b = CreateBrush(box, flags.blocksize);
		WriteLadder(brushIdx, b);
	}

	WriteLightGrid(brushIdx++);
	WriteSkybox(brushIdx);
	WriteBarriers(brushIdx);
	WriteEndPlatform(brushIdx++);

	//end brushes
	ss << "}\n";

	WriteEntities(1);

	return true;
}

void MapExporter::RandomlyExtendBrushOutward(brush_t& b) {

	if (std::uniform_real_distribution<>(0.0, 1.0)(rng) > 0.1)
		return;

	const auto idx = std::uniform_int_distribution<>(0, 5)(rng);

	const auto offsetAmount = std::uniform_int_distribution<>(0, (idx == 2 || idx == 5) ? 32 : flags.blocksize / 2)(rng);

	//randomly extend walls a bit
	switch (idx) {
	case 0:
		b.mins[0] -= offsetAmount;
		break;
	case 1:
		b.mins[1] -= offsetAmount;
		break;
	case 2:
		b.mins[2] -= offsetAmount;
		break;
	case 3:
		b.maxs[0] += offsetAmount;
		break;
	case 4:
		b.maxs[1] += offsetAmount;
		break;
	case 5:
		b.maxs[2] += offsetAmount;
		break;
	default:
		break;
	}
	
}

void MapExporter::WriteMapRelatedUnnecessaryStuff()
{

	ss <<"iwmap 4\n";
	ss <<"\"000_Global\" flags  active\n";
	ss <<"\"The Map\" flags\n";
	ss <<"// entity 0\n{\n";
	ss <<"\"contrastGain\" " "\"0.125\"" << '\n';
	ss <<"\"diffusefraction\" " "\"0.5\"" << '\n';
	ss <<"\"_color\" " "\"0.2 0.27 0.3 1\"" << '\n';
	ss <<"\"sunlight\" " "\"1\"" << '\n';
	ss <<"\"sundirection\" " "\"-30 -95 0\"" << '\n';
	ss <<"\"sundiffusecolor\" " "\"0.2 0.27 0.3 1\"" << '\n';
	ss <<"\"suncolor\" " "\"0.2 0.27 0.3 1\"" << '\n';
	ss <<"\"ambient\" " "\".1\"" << '\n';
	ss <<"\"bouncefraction\" " "\".7\"" << '\n';
	ss <<"\"classname\" \"worldspawn\"\n";

}
MapExporter::brush_t MapExporter::CreateBrush(std::int32_t x, std::int32_t y, std::int32_t z, float blocksize) {

	auto& cell = maze.grid.at(maze.index(x, y, z));


	brush_t brush{};

	brush.is_wall = cell.is_wall;
	brush.is_solve_cell = cell.is_solve_cell;

	brush.mins[0] = x * blocksize;
	brush.mins[1] = y * blocksize;
	brush.mins[2] = z * blocksize;

	brush.maxs[0] = (x + 1) * blocksize;
	brush.maxs[1] = (y + 1) * blocksize;
	brush.maxs[2] = (z + 1) * blocksize;

	brush.origin[0] = (brush.mins[0] + brush.maxs[0]) * 0.5f;
	brush.origin[1] = (brush.mins[1] + brush.maxs[1]) * 0.5f;
	brush.origin[2] = (brush.mins[2] + brush.maxs[2]) * 0.5f;

	//if (z < maze.voxel_d - 1) {
	//	if (maze.grid.at(maze.index(x, y, z + 1)).is_solve_cell) {
	//		brush.textures[(int)eTextures::posZ] = "icbm_freightelevator";
	//	}
	//}

	const auto& tex = flags.wallTexture;

	brush.textures[(int)eTextures::posX] = tex;
	brush.textures[(int)eTextures::posY] = tex;
	brush.textures[(int)eTextures::posZ] = tex;
	brush.textures[(int)eTextures::negX] = tex;
	brush.textures[(int)eTextures::negY] = tex;
	brush.textures[(int)eTextures::negZ] = tex;
	

	return brush;
}
MapExporter::brush_t MapExporter::CreateBrush(const Box& box, float blocksize) {

	brush_t brush{};
	brush.is_wall = true;

	brush.mins[0] = box.x * blocksize;
	brush.mins[1] = box.y * blocksize;
	brush.mins[2] = box.z * blocksize;

	brush.maxs[0] = (box.x + box.w) * blocksize;
	brush.maxs[1] = (box.y + box.h) * blocksize;
	brush.maxs[2] = (box.z + box.d) * blocksize;

	brush.origin[0] = (brush.mins[0] + brush.maxs[0]) * 0.5f;
	brush.origin[1] = (brush.mins[1] + brush.maxs[1]) * 0.5f;
	brush.origin[2] = (brush.mins[2] + brush.maxs[2]) * 0.5f;

	const auto& tex = flags.wallTexture;

	brush.textures[(int)eTextures::posX] = tex;
	brush.textures[(int)eTextures::posY] = tex;
	brush.textures[(int)eTextures::posZ] = tex;
	brush.textures[(int)eTextures::negX] = tex;
	brush.textures[(int)eTextures::negY] = tex;
	brush.textures[(int)eTextures::negZ] = tex;
	
	return brush;
}
void MapExporter::WriteLadder(std::int32_t& idx, brush_t& b) {

	const auto amount = static_cast<float>(flags.ladderSize / 2);

	b.mins[0] = b.origin[0] - amount;
	b.mins[1] = b.origin[1] - amount;

	b.maxs[0] = b.origin[0] + amount;
	b.maxs[1] = b.origin[1] + amount;

	WriteBrush(b, idx++, true);

	b.mins[0] -= 8;
	b.mins[1] -= 8;

	b.maxs[0] += 8;
	b.maxs[1] += 8;

	b.textures = { "ladder", "ladder", "ladder", "ladder", "ladder", "ladder" };

	WriteBrush(b, idx++);
}
void MapExporter::WriteBrush(const brush_t& brush, std::int32_t index, bool isNonColliding) {

	ss << "// brush " << index << std::endl;
	ss << "{\n";

	if (isNonColliding)
		ss << "  contents nonColliding;\n";

	WriteBrushContents(brush);

	ss << "}\n";

}
void MapExporter::WriteBrushContents(const brush_t& brush)
{
	const auto& mins = brush.mins;
	const auto& maxs = brush.maxs;

	const auto face = [&](float a[3], float b[3], float c[3], eTextures tex) {
		ss << std::fixed
			<< " ( " << a[0] << " " << a[1] << " " << a[2] << " )"
			<< " ( " << b[0] << " " << b[1] << " " << b[2] << " )"
			<< " ( " << c[0] << " " << c[1] << " " << c[2] << " ) "
			<< brush.textures[static_cast<int>(tex)]
			<< std::format(" 64 64 0 0 {} 0 lightmap_gray 63840 63840 0 0 0 0\n", brush.tex_rotations[static_cast<int>(tex)]);
	};

	float p1[3], p2[3], p3[3];

	// negZ
	p1[0] = maxs[0]; p1[1] = maxs[1]; p1[2] = mins[2];
	p2[0] = mins[0]; p2[1] = maxs[1]; p2[2] = mins[2];
	p3[0] = mins[0]; p3[1] = mins[1]; p3[2] = mins[2];
	face(p1, p2, p3, eTextures::negZ);

	// posZ
	p1[0] = mins[0]; p1[1] = mins[1]; p1[2] = maxs[2];
	p2[0] = mins[0]; p2[1] = maxs[1]; p2[2] = maxs[2];
	p3[0] = maxs[0]; p3[1] = maxs[1]; p3[2] = maxs[2];
	face(p1, p2, p3, eTextures::posZ);

	// posY
	p1[0] = mins[0]; p1[1] = mins[1]; p1[2] = maxs[2];
	p2[0] = maxs[0]; p2[1] = mins[1]; p2[2] = maxs[2];
	p3[0] = maxs[0]; p3[1] = mins[1]; p3[2] = mins[2];
	face(p1, p2, p3, eTextures::posY);

	// negX
	p1[0] = maxs[0]; p1[1] = mins[1]; p1[2] = maxs[2];
	p2[0] = maxs[0]; p2[1] = maxs[1]; p2[2] = maxs[2];
	p3[0] = maxs[0]; p3[1] = maxs[1]; p3[2] = mins[2];
	face(p1, p2, p3, eTextures::negX);

	// negY
	p1[0] = maxs[0]; p1[1] = maxs[1]; p1[2] = maxs[2];
	p2[0] = mins[0]; p2[1] = maxs[1]; p2[2] = maxs[2];
	p3[0] = mins[0]; p3[1] = maxs[1]; p3[2] = mins[2];
	face(p1, p2, p3, eTextures::negY);

	// posX
	p1[0] = mins[0]; p1[1] = maxs[1]; p1[2] = maxs[2];
	p2[0] = mins[0]; p2[1] = mins[1]; p2[2] = maxs[2];
	p3[0] = mins[0]; p3[1] = mins[1]; p3[2] = mins[2];
	face(p1, p2, p3, eTextures::posX);
}
void MapExporter::WriteLightGrid(std::int32_t index)
{
	auto firstBrush = CreateBrush(1, 1, 1, flags.blocksize);
	const auto lastBrush = CreateBrush(maze.voxel_w - 1, maze.voxel_h - 1, maze.voxel_d - 1, flags.blocksize);

	firstBrush.maxs[0] = lastBrush.maxs[0];
	firstBrush.maxs[1] = lastBrush.maxs[1];
	firstBrush.maxs[2] = lastBrush.maxs[2];

	firstBrush.textures[(int)eTextures::posZ] = "lightgrid_sky";
	firstBrush.textures[(int)eTextures::posY] = "lightgrid_sky";
	firstBrush.textures[(int)eTextures::posX] = "lightgrid_sky";
	firstBrush.textures[(int)eTextures::negX] = "lightgrid_sky";
	firstBrush.textures[(int)eTextures::negY] = "lightgrid_sky";
	firstBrush.textures[(int)eTextures::negZ] = "lightgrid_sky";

	WriteBrush(firstBrush, index);
}
void MapExporter::WriteSkybox(std::int32_t& index)
{
	auto firstBrush = CreateBrush(0, 0, 0, flags.blocksize);
	auto lastBrush = CreateBrush(maze.voxel_w - 1, maze.voxel_h - 1, maze.voxel_d - 1, flags.blocksize);

	auto brushsize = flags.blocksize;

	brush_t brush;

	brush.textures[(int)eTextures::posZ] = "sky_armada";
	brush.textures[(int)eTextures::posY] = "sky_armada";
	brush.textures[(int)eTextures::posX] = "sky_armada";
	brush.textures[(int)eTextures::negX] = "sky_armada";
	brush.textures[(int)eTextures::negY] = "sky_armada";
	brush.textures[(int)eTextures::negZ] = "sky_armada";

	//skybox bottom

	brush.mins[0] = firstBrush.mins[0] - brushsize - 16;
	brush.mins[1] = firstBrush.mins[1] - brushsize - 16;
	brush.mins[2] = firstBrush.mins[2] - brushsize - 16;

	brush.maxs[0] = lastBrush.maxs[0] + brushsize + 16;
	brush.maxs[1] = lastBrush.maxs[1] + brushsize + 16;
	brush.maxs[2] = firstBrush.mins[2] - brushsize;

	WriteBrush(brush, index++);

	//skybox top

	brush.mins[0] = firstBrush.mins[0] - brushsize - 16;
	brush.mins[1] = firstBrush.mins[1] - brushsize - 16;
	brush.mins[2] = brushsize + lastBrush.origin[2];

	brush.maxs[0] = lastBrush.maxs[0] + brushsize + 16;
	brush.maxs[1] = lastBrush.maxs[1] + brushsize + 16;
	brush.maxs[2] = brushsize + lastBrush.origin[2] + 16;

	WriteBrush(brush, index++);

	//UH
	brush.mins[0] = firstBrush.mins[0] - brushsize - 16;
	brush.mins[1] = firstBrush.mins[1] - brushsize - 16;
	brush.mins[2] = firstBrush.mins[2] - brushsize - 16;

	brush.maxs[0] = lastBrush.maxs[0] + brushsize + 16;
	brush.maxs[1] = brush.mins[1] + 16;
	brush.maxs[2] = brushsize + lastBrush.origin[2] + 16;

	WriteBrush(brush, index++);

	//UH
	brush.mins[0] = firstBrush.mins[0] - brushsize - 16;
	brush.mins[1] = firstBrush.mins[1] - brushsize - 16;
	brush.mins[2] = firstBrush.mins[2] - brushsize - 16;

	brush.maxs[0] = brush.mins[0] + 16;
	brush.maxs[1] = lastBrush.maxs[1] + brushsize + 16;
	brush.maxs[2] = brushsize + lastBrush.origin[2] + 16;

	WriteBrush(brush, index++);

	//+y, +x

	brush.mins[0] = firstBrush.mins[0] - brushsize;
	brush.mins[1] = lastBrush.maxs[1] + brushsize;
	brush.mins[2] = firstBrush.mins[2] - brushsize - 16;

	brush.maxs[0] = lastBrush.maxs[0] + brushsize + 16;
	brush.maxs[1] = brush.mins[1] + 16;
	brush.maxs[2] = brushsize + lastBrush.origin[2] + 16;

	WriteBrush(brush, index++);

	//+y, +x


	brush.mins[0] = lastBrush.maxs[0] + brushsize;
	brush.mins[1] = firstBrush.mins[1] - brushsize;
	brush.mins[2] = firstBrush.mins[2] - brushsize - 16;

	brush.maxs[0] = brush.mins[0] + 16;
	brush.maxs[1] = lastBrush.maxs[1] + brushsize + 16;
	brush.maxs[2] = brushsize + lastBrush.origin[2] + 16;

	WriteBrush(brush, index++);

}
void MapExporter::WriteBarriers(std::int32_t& index) {
	auto firstBrush = CreateBrush(1, 1, 0, flags.blocksize);
	auto lastBrush = CreateBrush(maze.voxel_w - 2, maze.voxel_h - 2, maze.voxel_d - 1, flags.blocksize);

	auto brushsize = flags.blocksize;

	float size[3];

	size[0] = lastBrush.maxs[0] - firstBrush.mins[0];
	size[1] = lastBrush.maxs[1] - firstBrush.mins[1];
	size[2] = lastBrush.maxs[2] - firstBrush.mins[2];

	brush_t brush;
	brush.textures = { "clip" ,"clip", "clip", "clip", "clip", "clip" };

	//-x, +y

	brush.mins[0] = firstBrush.mins[0] - brushsize;
	brush.mins[1] = firstBrush.mins[1];
	brush.mins[2] = 0;

	brush.maxs[0] = brush.mins[0] + brushsize;
	brush.maxs[1] = brush.mins[1] + size[1];
	brush.maxs[2] = lastBrush.maxs[2];

	WriteBrush(brush, index++);

	//+x, +y

	brush.mins[0] = lastBrush.maxs[0];
	brush.mins[1] = firstBrush.mins[1];

	brush.maxs[0] = brush.mins[0] + brushsize;
	brush.maxs[1] = brush.mins[1] + size[1];

	WriteBrush(brush, index++);

	//+x, -y

	brush.mins[0] = firstBrush.mins[0];
	brush.mins[1] = firstBrush.mins[1] - brushsize;

	brush.maxs[0] = brush.mins[0] + size[0];
	brush.maxs[1] = brush.mins[1] + brushsize;

	WriteBrush(brush, index++);

	//+x, +y

	brush.mins[0] = firstBrush.mins[0];
	brush.mins[1] = lastBrush.maxs[1];

	brush.maxs[0] = brush.mins[0] + size[0];
	brush.maxs[1] = brush.mins[1] + brushsize;

	WriteBrush(brush, index++);

	// sky barrier
	brush.mins[0] = firstBrush.mins[0];
	brush.mins[1] = firstBrush.mins[1];

	brush.maxs[0] = lastBrush.maxs[0];
	brush.maxs[1] = lastBrush.maxs[1];

	brush.mins[2] = lastBrush.maxs[2] - brushsize;
	brush.maxs[2] = lastBrush.maxs[2];

	WriteBrush(brush, index++);

}
void MapExporter::WriteEndPlatform(std::int32_t i) {
	endPlatform = CreateBrush(maze.voxel_w - 2, maze.voxel_h - 2, maze.voxel_d - 2, flags.blocksize);

	const auto platformSize = (flags.blocksize / 4.f) - flags.ladderSize * 2;

	endPlatform.mins[0] = endPlatform.origin[0] + platformSize;
	endPlatform.mins[1] = endPlatform.origin[1] + platformSize;
	endPlatform.mins[2] = endPlatform.mins[2];

	endPlatform.maxs[2] = endPlatform.mins[2] + 16.f;

	const auto& tex = flags.wallTexture;

	endPlatform.textures[(int)eTextures::posX] = tex;
	endPlatform.textures[(int)eTextures::posY] = tex;
	endPlatform.textures[(int)eTextures::posZ] = "icbm_freightelevator";
	endPlatform.textures[(int)eTextures::negX] = tex;
	endPlatform.textures[(int)eTextures::negY] = tex;
	endPlatform.textures[(int)eTextures::negZ] = tex;

	WriteBrush(endPlatform, i);
}
void MapExporter::WriteTriggers(std::int32_t& index) {

	auto firstBrush = CreateBrush(1, 1, 0, flags.blocksize);
	brush_t lastBrush = endPlatform;

	firstBrush.mins[2] = firstBrush.maxs[2];
	firstBrush.maxs[2] = firstBrush.mins[2] + 16;

	char buff[256];
	sprintf_s(buff, 
		"This is an automatically generated 3d maze of size ^2%dx%dx%d^7 where blocksize is ^2%d ^7units"
		" --- The end platform is marked with a black and red texture", 
		maze.voxel_w, maze.voxel_h, maze.voxel_d, flags.blocksize);

	WriteTrigger(index++, firstBrush, buff);

	lastBrush.mins[2] = lastBrush.maxs[2];
	lastBrush.maxs[2] = lastBrush.mins[2] + 16;

	float sub[3];

	sub[0] = lastBrush.origin[0] - firstBrush.origin[0];
	sub[1] = lastBrush.origin[1] - firstBrush.origin[1];
	sub[2] = lastBrush.origin[2] - firstBrush.origin[2];

	sprintf_s(buff, "Congratulations! You travelled approximately ^2%.1f ^7units to get here", 
		sqrt(sub[0] * sub[0] + sub[1] * sub[1] + sub[2] * sub[2]));

	WriteTrigger(index++, lastBrush, buff);


}
void MapExporter::WriteEntities(std::int32_t index)
{
	WriteSpawnPoint(index++);
	WriteTriggers(index);

	auto numLights = 0;
	const auto maxDist = *std::max_element(maze.distance.begin(), maze.distance.end());

	for (auto z = 0; z < maze.voxel_d; ++z) {
		for (auto y = 0; y < maze.voxel_h; ++y) {
			for (auto x = 0; x < maze.voxel_w; ++x) {

				auto b = CreateBrush(x, y, z, flags.blocksize);

				if (flags.showSolution && b.is_solve_cell) {
					WriteEntityModel(index++, b.origin, "character_russian_farmer", 0, 2);
				}

				if (z < 1 || z >= maze.voxel_d - 2)
					continue;

				const auto& cell = maze.grid.at(maze.index(x, y, z));
				const auto& belowCell = maze.grid.at(maze.index(x, y, z - 1));

				if (flags.useRandomness && cell.is_deadend && belowCell.is_wall && std::uniform_real_distribution<>(0.0, 1.0)(rng) < 0.1) {
					b.origin[2] = b.mins[2];
					WriteEntityModel(index++, b.origin, "ch_baby_carriage", 0, std::uniform_real_distribution<float>(2.f, 7.f)(rng));
				}

				if (!cell.is_intersection)
					continue;

				const auto& aboveCell = maze.grid.at(maze.index(x, y, z + 1));

				//don't write lamps when there is no ceiling or in a ladder
				if(belowCell.is_wall && aboveCell.is_wall)
					WriteLight(index, b, maze.index(x, y, z), maxDist, numLights);
			}
		}
	}


}
void MapExporter::WriteLight(std::int32_t& index, brush_t& b, std::int32_t cellIndex, std::int32_t maxDist, std::int32_t& numLights)
{
	const float color[3] = { 1, 1, 1 };
	const auto lampDistribution = std::uniform_real_distribution<>(0.0, 1.0)(rng);
	const auto depthFactor = float(maze.distance[cellIndex]) / float(maxDist);
	const auto intensity = flags.visualCues ? 1.f * (1.f - depthFactor) : 1.f;

	//25% chance to add a light
	if (lampDistribution < 0.75)
		return;

	b.origin[2] = b.maxs[2];
	if (numLights < 2048 && lampDistribution >= 0.875f) {
		WriteEntityModel(index++, b.origin, "ch_industrial_light_01_on", nullptr, 2);
		b.origin[2] -= 80; //distance from lamp root to actual lamp
		WriteEntityLight(index++, b.origin, color, flags.blocksize * 2.f, intensity);
		numLights++;
	} else {
		WriteEntityModel(index++, b.origin, "ch_industrial_light_01_off", nullptr, 2);
	}
}
void MapExporter::WriteSpawnPoint(std::int32_t index)
{
	auto firstBrush = CreateBrush(1, 1, 1, flags.blocksize);

	float origin[3];
	float angles[3];

	origin[0] = firstBrush.origin[0];
	origin[1] = firstBrush.origin[1] + (flags.blocksize / 2.f) / 2.f; //offset a bit to not spawn into a ladder!
	origin[2] = firstBrush.origin[2] + 24;

	angles[0] = 0;
	angles[1] = 0;
	angles[2] = 0;

	WriteEntity(index, origin, "mp_dm_spawn", angles);
	origin[2] += 96;
	WriteEntity(index, origin, "mp_global_intermission");
	origin[2] += 24;
	WriteEntity(index, origin, "reflection_probe");
}
void MapExporter::WriteEntity(std::int32_t index, const float* origin, const std::string_view& classname, float* angles)
{
	ss << "// entity " << index << '\n';
	ss << "{\n";

	ss << "\"origin\" \"" << origin[0] << ' ' << origin[1] << ' ' << origin[2] << "\"\n";
	if (angles)
		ss << "\"angles\" \"" << angles[0] << ' ' << angles[1] << ' ' << angles[2] << "\"\n";

	ss << "\"classname\" \"" << classname << "\"\n";

	ss << "}\n";
}
void MapExporter::WriteEntityModel(std::int32_t index, const float* origin, const std::string_view& classname, float* angles, const float modelscale)
{
	ss << "// entity " << index << '\n';
	ss << "{\n";

	ss << "\"origin\" \"" << origin[0] << ' ' << origin[1] << ' ' << origin[2] << "\"\n";
	if (angles)
		ss << "\"angles\" \"" << angles[0] << ' ' << angles[1] << ' ' << angles[2] << "\"\n";
	
	ss << "\"model\" \"" << classname << "\"\n";
	ss << "\"modelscale\" \"" << modelscale << "\"\n";
	ss << "\"classname\" \"" << "misc_model" << "\"\n";

	ss << "}\n";
}
void MapExporter::WriteEntityLight(std::int32_t index, const float* origin, const float* color, float radius, float intensity) {

	ss <<"// entity " << index << '\n';
	ss <<"{\n";
	ss <<"\"origin\" \"" << origin[0] << ' ' << origin[1] << ' ' << origin[2] << "\"\n";
	ss <<"\"def\" \"light_point_linear" << "" << "\"\n";
	ss <<"\"radius\" \"" << radius << "\"\n";
	ss <<"\"_color\" \"" << color[0] << ' ' << color[1] << ' ' << color[2] << "\"\n";
	ss <<"\"intensity\" \"" << intensity << "\"\n";
	ss <<"\"classname\" \"" << "light" << "\"\n";
	ss <<"}\n";

}
void MapExporter::WriteTrigger(std::int32_t index, brush_t& brush, const std::string_view& hintstring)
{
	ss << "// entity " << index << '\n';
	ss << "{\n";

	ss << "\"hintstring\" \"" << hintstring << "\"\n";

	ss << "\"classname\" \"" << "trigger_use_touch" << "\"\n";
	brush.textures = { "trigger" ,"trigger", "trigger", "trigger", "trigger", "trigger" };
	WriteBrush(brush, 0);

	ss << "}\n";
}