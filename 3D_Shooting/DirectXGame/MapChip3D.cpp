#include "MapChip3D.h"
#include <map>
#include <fstream>
#include <sstream>
#include <cassert>

namespace {
	std::map<std::string, MapChipType> mapChipTable = {
		{"0", MapChipType::kBlank},
		{"1", MapChipType::kBlock},
		{"P", MapChipType::kPlayer},
		{"E", MapChipType::kEnemy1},
		{"EU", MapChipType::kEnemyUp},
		{"ED", MapChipType::kEnemyDown},
		{"EL", MapChipType::kEnemyLeft},
		{"ER", MapChipType::kEnemyRight},
		{"X", MapChipType::kKeyGateX},
		{"Z", MapChipType::kKeyGateZ},
		{"K", MapChipType::kKey},
		{"EK", MapChipType::kEnemyKey},
		{"EKU", MapChipType::kEnemyKeyUp},
		{"EKD", MapChipType::kEnemyKeyDown},
		{"EKL", MapChipType::kEnemyKeyLeft},
		{"EKR", MapChipType::kEnemyKeyRight},
		{"J", MapChipType::kJewel},
		{"G", MapChipType::kGoal},
		// Add more as needed
	};
}

MapChip3D::MapChip3D() {}

MapChip3D::~MapChip3D() { }

MapChip3D::Rect MapChip3D::GetRectByIndex(uint32_t xIndex, uint32_t zIndex)
{
	Rect rect = {};
	Vector3 center = GetMapChipPositionByIndex(xIndex, zIndex);

	rect.left = center.x - (kBlockWidth_ / 2.0f);
	rect.right = center.x + (kBlockWidth_ / 2.0f);
	rect.front = center.z - (kBlockDepth_ / 2.0f);
	rect.back = center.z + (kBlockDepth_ / 2.0f);
	//rect.top = center.y + (kBlockHeight_ / 2.0f);
	//rect.bottom = center.y - (kBlockHeight_ / 2.0f);
	return rect;
}

MapChip3D::Rect MapChip3D::GetKeyGateRectByIndex(uint32_t xIndex, uint32_t zIndex)
{
	//3x width on X, normal Z
	Rect rect = GetRectByIndex(xIndex, zIndex);
	MapChipType type = GetMapChipTypeByIndex(xIndex, zIndex);

	if (type == MapChipType::kKeyGateX) {	// HORIZONTAL
		rect.left -= kBlockWidth_;
		rect.right += kBlockWidth_;
	}
	else {									// VERTICAL
		rect.front -= kBlockDepth_;
		rect.back += kBlockDepth_;
	}
	
	return rect;
}

MapChip3D::IndexSet MapChip3D::GetMapChipIndexByPosition(const Vector3& position)
{
	IndexSet indexSet = {};

	indexSet.xIndex = static_cast<int>(std::floor(position.x / kBlockWidth_));

	////if inverting Z axis is needed,
	float invertedZ = (kNumBlockZAxis_ * kBlockDepth_) - position.z;
	indexSet.zIndex = static_cast<int>(std::floor(invertedZ / kBlockDepth_));

	// if not inverting Z axis, use the following line instead:
	//indexSet.zIndex = static_cast<int>(std::floor(position.z + (kBlockDepth_ / 2.0f)) / kBlockDepth_);

	//clamp to valid range to prevent crashes
	indexSet.xIndex = static_cast<uint32_t>(std::clamp(indexSet.xIndex, 0u, kNumBlockXAxis_ - 1));
	indexSet.zIndex = static_cast<uint32_t>(std::clamp(indexSet.zIndex, 0u, kNumBlockZAxis_ - 1));

	return indexSet;
}

Vector3 MapChip3D::GetMapChipPositionByIndex(uint32_t xIndex, uint32_t zIndex)
{
	float x = (static_cast<float>(xIndex) * kBlockWidth_) + (kBlockWidth_ / 2.0f);
	float y = (static_cast<float>(0.0f) * kBlockHeight_) + (kBlockHeight_ / 2.0f); // Assuming y is always 0 for map chips)
	float z = ((kNumBlockZAxis_ - 1 - static_cast<float>(zIndex)) * kBlockDepth_) + (kBlockDepth_ / 2.0f);
	return Vector3{ x, y, z };
}

MapChipType MapChip3D::GetMapChipTypeByIndex(uint32_t xIndex, uint32_t zIndex)
{
	if (xIndex < 0 || kNumBlockXAxis_ - 1 < xIndex) {
		return MapChipType::kBlank;
	}
	if (zIndex < 0 || kNumBlockZAxis_ - 1 < zIndex) {
		return MapChipType::kBlank;
	}
	return mapChipData_.mapData[zIndex][xIndex];
}

bool MapChip3D::GetKeyGateIndexCoveringPosition(const Vector3& position, IndexSet& outIndex)
{
	IndexSet base = GetMapChipIndexByPosition(position);

	for (int dz = -2; dz <= 2; ++dz) {
		for (int dx = -2; dx <= 2; ++dx) {
			const int xi = static_cast<int>(base.xIndex) + dx;
			const int zi = static_cast<int>(base.zIndex) + dz;

			if (xi < 0 || xi >= static_cast<int>(kNumBlockXAxis_)) continue;
			if (zi < 0 || zi >= static_cast<int>(kNumBlockZAxis_)) continue;

			MapChipType type = GetMapChipTypeByIndex(static_cast<uint32_t>(xi), static_cast<uint32_t>(zi));
			if (!IsKeyGateType(type)) continue;

			//if (GetMapChipTypeByIndex(static_cast<uint32_t>(x), base.zIndex) != MapChipType::kKeyGate) {
			//	continue;
			//}

			Rect gateRect = GetKeyGateRectByIndex(static_cast<uint32_t>(xi), static_cast<uint32_t>(zi));
			if (position.x >= gateRect.left && position.x <= gateRect.right &&
				position.z >= gateRect.front && position.z <= gateRect.back) {
				outIndex.xIndex = static_cast<uint32_t>(xi);
				outIndex.zIndex = static_cast<uint32_t>(zi);
				return true;
			}
		}
	}
	return false;
}

void MapChip3D::ResetMapChipData()
{
	MapChip3D::mapChipData_.mapData.clear();
	MapChip3D::mapChipData_.mapData.resize(kNumBlockZAxis_);
	for (std::vector<MapChipType>& mapChipDataLine : mapChipData_.mapData) {
		mapChipDataLine.resize(kNumBlockXAxis_/*, MapChipType::Floor*/); // Default to Floor
	}
}

void MapChip3D::LoadMapChipData(const std::string& filePath)
{
	ResetMapChipData();

	std::ifstream file;
	file.open(filePath);
	assert(file.is_open());

	std::stringstream mapChipCsv;
	mapChipCsv << file.rdbuf();
	file.close();

	for (uint32_t i = 0; i < kNumBlockZAxis_; ++i) {
		std::string line;
		std::getline(mapChipCsv, line);

		std::stringstream lineStream(line);

		for (uint32_t j = 0; j < kNumBlockXAxis_; ++j) {
			std::string word;
			std::getline(lineStream, word, ',');

			if (mapChipTable.contains(word)) {
				mapChipData_.mapData[i][j] = mapChipTable[word];
			}
			//else {
			//	mapChipData_.mapData[i][j] = MapChipType::Floor; // Default to Floor if not found
			//}
		}
	}

}

void MapChip3D::SetMapChipTypeByIndex(uint32_t xIndex, uint32_t zIndex, MapChipType type)
{
	if (xIndex >= kNumBlockXAxis_ || zIndex >= kNumBlockZAxis_) { return; }

	mapChipData_.mapData[zIndex][xIndex] = type;

}
