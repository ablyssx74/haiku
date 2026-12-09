// SnakeSceneMap: looks over a wallpaper once for SnakeTracker's animated doodles and says what is where in it.
//     SnakeSceneMap <picture> <map>
// <picture> holds "SNPX", the width and the height (32 bits each), then the pixels as shown on the Desktop (B_RGB32, a row
// after the other). <map> gets "SNM1", the map's width and height (32 bits each), then one byte for each of its cells, the
// whole picture over: what is there (see Kind, which SnakeAnimation.h knows too). It is written whole or not at all.
//
// The recognizing is done by a small neural network that knows the 150 kinds of things of the ADE20K scene collection
// (PP-MobileSeg, from PaddleSeg), run with OpenCV. It takes some hundreds of megabytes while it runs, which is why it is
// a program of its own that ends when it is done, and an optional package of its own.
#include <opencv2/core.hpp>
#include <opencv2/dnn.hpp>

#include <FindDirectory.h>
#include <OS.h>
#include <Path.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

// what a cell of the map holds
enum Kind { kOther, kSky, kMountain, kBuilding, kTree, kGround, kWater, kPerson };

static const int kSide = 512;		// the network's picture
static const int kMapSide = 256;
static const int kKinds = 150;


// which of the map's kinds one of the network's is (its numbers are those of ADE20K's 150)
static Kind
KindOf(int number)
{
	switch (number) {
		case 2:
			return kSky;
		case 16: case 68:							// mountain, hill
		case 34:									// rock
			return kMountain;
		case 0: case 1: case 25: case 48: case 61:	// wall, building, house, skyscraper, bridge
		case 79: case 84:							// hovel, tower
			return kBuilding;
		case 4: case 72:							// tree, palm
			return kTree;
		case 6: case 9: case 11: case 13: case 17: case 29: case 46: case 52: case 66: case 91: case 94:
			// road, grass, sidewalk, earth, plant, field, sand, path, flower, dirt track, land
			return kGround;
		case 21: case 26: case 60: case 113: case 128:	// water, sea, river, waterfall, lake
			return kWater;
		case 12:
			return kPerson;
		default:
			return kOther;
	}
}


// The picture made kSide wide and high: each new pixel a weighted mean of those it covers, with weights that fall off
// evenly to nothing a new pixel's width away (as the network's makers shrink pictures; plainer ways change its answers).
// The result is the network's input: red, green and blue planes, each value set against the usual mean and spread.
static void
Prepare(const std::vector<uint8>& pixels, int width, int height, float* input)
{
	struct Weights {
		std::vector<int> first;
		std::vector<std::vector<float> > weight;
		Weights(int from)
			:
			first(kSide),
			weight(kSide)
		{
			const double scale = (double)from / kSide;
			const double reach = scale > 1 ? scale : 1;
			for (int i = 0; i < kSide; i++) {
				const double middle = (i + 0.5) * scale;
				int start = (int)floor(middle - reach);
				int end = (int)ceil(middle + reach);
				if (start < 0)
					start = 0;
				if (end > from)
					end = from;
				double sum = 0;
				for (int at = start; at < end; at++) {
					const double off = fabs((at + 0.5 - middle) / reach);
					weight[i].push_back(off < 1 ? 1 - off : 0);
					sum += weight[i].back();
				}
				for (size_t k = 0; k < weight[i].size(); k++)
					weight[i][k] /= sum;
				first[i] = start;
			}
		}
	};
	const Weights across(width), down(height);
	std::vector<float> narrow((size_t)kSide * height * 3);
	for (int y = 0; y < height; y++) {
		const uint8* line = &pixels[(size_t)y * width * 4];
		for (int x = 0; x < kSide; x++) {
			float sum[3] = { 0, 0, 0 };
			for (size_t k = 0; k < across.weight[x].size(); k++) {
				const uint8* pixel = line + (across.first[x] + k) * 4;
				for (int c = 0; c < 3; c++)
					sum[c] += across.weight[x][k] * pixel[2 - c];
			}
			for (int c = 0; c < 3; c++)
				narrow[((size_t)y * kSide + x) * 3 + c] = floorf(sum[c] + 0.5f);
		}
	}
	static const float mean[3] = { 0.485f, 0.456f, 0.406f };
	static const float spread[3] = { 0.229f, 0.224f, 0.225f };
	for (int y = 0; y < kSide; y++) {
		for (int x = 0; x < kSide; x++) {
			for (int c = 0; c < 3; c++) {
				float sum = 0;
				for (size_t k = 0; k < down.weight[y].size(); k++)
					sum += down.weight[y][k] * narrow[((size_t)(down.first[y] + k) * kSide + x) * 3 + c];
				// (rounded to whole steps of color, as a picture holds them)
				input[((size_t)c * kSide + y) * kSide + x] = (floorf(sum + 0.5f) / 255 - mean[c]) / spread[c];
			}
		}
	}
}


// patches too small to mean anything take the kind around them
static void
DropSmall(std::vector<uint8>& map)
{
	const int cells = kMapSide * kMapSide;
	const int least = cells / 500;
	std::vector<int> part(cells, -1);
	std::vector<int> members;
	for (int start = 0; start < cells; start++) {
		if (part[start] >= 0)
			continue;
		members.assign(1, start);
		part[start] = start;
		int around[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
		for (size_t i = 0; i < members.size(); i++) {
			const int at = members[i], x = at % kMapSide, y = at / kMapSide;
			const int next[4] = { x > 0 ? at - 1 : -1, x + 1 < kMapSide ? at + 1 : -1, y > 0 ? at - kMapSide : -1,
				y + 1 < kMapSide ? at + kMapSide : -1 };
			for (int n = 0; n < 4; n++) {
				if (next[n] < 0)
					continue;
				if (map[next[n]] != map[start])
					around[map[next[n]]]++;
				else if (part[next[n]] < 0) {
					part[next[n]] = start;
					members.push_back(next[n]);
				}
			}
		}
		if ((int)members.size() >= least)
			continue;
		int most = 0;
		for (int kind = 1; kind < 8; kind++) {
			if (around[kind] > around[most])
				most = kind;
		}
		if (around[most] == 0)
			continue;
		for (size_t i = 0; i < members.size(); i++)
			map[members[i]] = most;
	}
}


int
main(int argc, char** argv)
{
	if (argc != 3 && argc != 4) {
		fprintf(stderr, "usage: %s <picture> <map> [model.onnx]\n", argv[0]);
		return 1;
	}
	// (the Desktop and whatever is running come first)
	set_thread_priority(find_thread(NULL), B_LOW_PRIORITY);

	std::string model;
	if (argc == 4)
		model = argv[3];
	else {
		BPath path;
		if (find_directory(B_SYSTEM_DATA_DIRECTORY, &path) != B_OK || path.Append("SnakeSceneMap/scene.onnx") != B_OK)
			return 1;
		model = path.Path();
	}

	FILE* file = fopen(argv[1], "rb");
	char magic[4];
	int32 size[2];
	if (file == NULL || fread(magic, 1, 4, file) != 4 || memcmp(magic, "SNPX", 4) != 0 || fread(size, 4, 2, file) != 2
		|| size[0] < 64 || size[1] < 64 || size[0] > 16384 || size[1] > 16384) {
		fprintf(stderr, "%s: not a picture\n", argv[1]);
		return 1;
	}
	std::vector<uint8> pixels((size_t)size[0] * size[1] * 4);
	const bool whole = fread(&pixels[0], 1, pixels.size(), file) == pixels.size();
	fclose(file);
	if (!whole) {
		fprintf(stderr, "%s: cut short\n", argv[1]);
		return 1;
	}

	std::vector<uint8> map(kMapSide * kMapSide);
	try {
		// (one thread is the quickest here, and leaves the others to the rest of the system)
		cv::setNumThreads(1);
		cv::dnn::Net net = cv::dnn::readNetFromONNX(model);
		// (OpenCV 4.8's shortcut for convolutions gives wrong answers with this network)
		net.enableWinograd(false);
		const int shape[4] = { 1, 3, kSide, kSide };
		cv::Mat input(4, shape, CV_32F);
		Prepare(pixels, size[0], size[1], input.ptr<float>());
		net.setInput(input);
		const cv::Mat out = net.forward();
		if (out.dims != 4 || out.size[1] != kKinds || out.size[2] != kSide || out.size[3] != kSide) {
			fprintf(stderr, "%s: not the network expected\n", model.c_str());
			return 1;
		}
		// the most likely kind at the middle of each cell
		std::vector<float> most(map.size(), -1e30f);
		std::vector<uint8> number(map.size(), 0);
		for (int kind = 0; kind < kKinds; kind++) {
			for (int y = 0; y < kMapSide; y++) {
				const float* line = out.ptr<float>(0, kind, y * (kSide / kMapSide) + 1);
				for (int x = 0; x < kMapSide; x++) {
					const float value = line[x * (kSide / kMapSide) + 1];
					if (value > most[y * kMapSide + x]) {
						most[y * kMapSide + x] = value;
						number[y * kMapSide + x] = kind;
					}
				}
			}
		}
		for (size_t i = 0; i < map.size(); i++)
			map[i] = KindOf(number[i]);
	} catch (const cv::Exception& error) {
		fprintf(stderr, "%s\n", error.what());
		return 2;
	}
	DropSmall(map);

	const std::string partly = std::string(argv[2]) + ".part";
	file = fopen(partly.c_str(), "wb");
	if (file == NULL)
		return 1;
	const int32 side[2] = { kMapSide, kMapSide };
	const bool written = fwrite("SNM1", 1, 4, file) == 4 && fwrite(side, 4, 2, file) == 2
		&& fwrite(&map[0], 1, map.size(), file) == map.size();
	if (fclose(file) != 0 || !written || rename(partly.c_str(), argv[2]) != 0) {
		remove(partly.c_str());
		return 1;
	}
	return 0;
}
