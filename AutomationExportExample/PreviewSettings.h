#pragma once

#include <string>

#include "nlohmann/json.hpp"
using json = nlohmann::ordered_json;

struct PreviewSettings {
	unsigned int Width = 500;
	unsigned int Height = 281;
	float FOV = 17.0f;
	float CameraDistanceMultiplier = 3.5f;
	float CameraHeightMultiplier = 0.5f;

	static PreviewSettings LoadFromFile();
	static bool TryWriteToFile(const PreviewSettings& settings);
};
