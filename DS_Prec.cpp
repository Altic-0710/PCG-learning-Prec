#include <iostream>
#include <vector>
#include <memory>
#include <random>
#include <algorithm>
#include <iomanip>
#include<stdexcept>

using namespace std;

struct Rect {
	int x;
	int y;
	//x,y代表矩形左上角的坐标

	int width;//矩形高度
	int height;//矩形宽度
};

struct BSPNode {
	Rect area;
	//当前分割区域
	int depth;
	//树的深度
	unique_ptr<BSPNode> left;
	unique_ptr<BSPNode> right;
	//左右节点
	bool isLeaf() const {
		return left == nullptr && right == nullptr;
	}
};

struct BSPConfig
{
	// 最小区域宽度
	int minLeafWidth = 12;

	// 最小区域高度
	int minLeafHeight = 10;

	// 最大分割深度
	int maxDepth = 4;

	// 长宽比阈值
	double aspectRatioThreshold = 1.25;
};

enum class SplitDirection
{
	Vertical,
	Horizontal
};

SplitDirection ChooseSplitDirection(const Rect& area, const BSPConfig& config, mt19937& rng) {
	bool canHorizontal = area.height >= config.minLeafHeight * 2;
	bool canVertical = area.width >= config.minLeafWidth * 2;

	//无法再横切或竖切
	if (!canHorizontal && !canVertical) {
		throw runtime_error("Cannot split this area!");
	}

	//可以横切
	if (canHorizontal && !canVertical) {
		return SplitDirection::Horizontal;
	}

	//可以竖切
	if (!canHorizontal && canVertical) {
		return SplitDirection::Vertical;
	}

	//如果既可以横切也可以竖切，那么就通过长宽比来判断怎么切
	double ratio = static_cast<double>(area.width) / area.height;

	//过宽，应该竖切
	if (ratio > config.aspectRatioThreshold) {
		return SplitDirection::Vertical;
	}

	//过高，应该横着切
	if (ratio < 1.0 / config.aspectRatioThreshold) {
		return SplitDirection::Horizontal;
	}

	//如果长宽接近，就通过随机来决定
	uniform_int_distribution<int> dist(0, 1);

	if (dist(rng) == 0) {
		return SplitDirection::Vertical;
	}
	return SplitDirection::Horizontal;
}

void SplitNode(BSPNode& node, const BSPConfig& config, mt19937&  rng) {
	//终止判断，超过最大深度以及无法再进行分割都停止
	if (node.depth >= config.maxDepth) {
		return;
	}
	bool canVetical = node.area.height >= config.minLeafHeight * 2;
	bool canHorizontal = node.area.width >= config.minLeafWidth * 2;
	if (!canHorizontal && !canVetical) {
		return;
	}
	//进行切割
	Rect firstArea;
	Rect secondArea;
	SplitDirection direction = ChooseSplitDirection(node.area, config, rng);//选择切割方向
	if (direction == SplitDirection::Vertical) {
		uniform_int_distribution<int> dist(config.minLeafWidth, node.area.width - config.minLeafWidth);
		int splitPosition = dist(rng);

		firstArea = {
			node.area.x,
			node.area.y,
			splitPosition,
			node.area.height
		};
		secondArea = {
			node.area.x + splitPosition,
			node.area.y,
			node.area.width - splitPosition,
			node.area.height
		};
	}
	else {
		uniform_int_distribution<int> dist(config.minLeafHeight, node.area.height - config.minLeafHeight);
		int splitPosition = dist(rng);

		firstArea = {
			node.area.x,
			node.area.y,
			node.area.width,
			splitPosition
		};
		secondArea = {
			node.area.x,
			node.area.y + splitPosition,
			node.area.width,
			node.area.height - splitPosition
		};
	}

	//切割完后分出左右节点
	node.left = make_unique<BSPNode>();
	node.right = make_unique<BSPNode>();

	node.left->area = firstArea;
	node.right->area = secondArea;
	node.left->depth = node.depth + 1;
	node.right->depth = node.depth + 1;

	//递归调用切分函数，直到不能再切
	SplitNode(*node.left, config, rng);
	SplitNode(*node.right, config, rng);
}

//收集BSP树的叶子节点
void CollectLeaves(const BSPNode& node, vector<Rect>& leaves) {
	if (node.isLeaf()) {
		leaves.push_back(node.area);
		return;
	}
	if (node.left != nullptr) {
		CollectLeaves(*node.left, leaves);
	}
	if (node.right != nullptr) {
		CollectLeaves(*node.right, leaves);
	}
}

struct Room
{
	int id;

	Rect area;
};

struct RoomConfig
{
	int minRoomWidth = 6;
	int maxRoomWidth = 20;

	int minRoomHeight = 6;
	int maxRoomHeight = 15;

	// 房间与 BSP 区域边界之间的最小间距
	int margin = 1;
};

vector<Room> GenerateRooms(const vector<Rect>& leaves, const RoomConfig& config, mt19937& rng) {
	vector<Room> rooms;
	Room room;
	for (const Rect& leaf : leaves) {
		//计算叶子区域内允许的最大房间尺寸
		int maxRoomWidth = min(config.maxRoomWidth, leaf.width - config.margin * 2);
		int maxRoomHeight = min(config.maxRoomHeight, leaf.height - config.margin * 2);

		if (maxRoomHeight < config.minRoomHeight || maxRoomWidth < config.minRoomWidth) {
			continue;//若最大尺寸都小于规定的最小房间尺寸，那么跳过该叶子节点
		}

		uniform_int_distribution<int> widthDist(config.minRoomWidth, maxRoomWidth);
		uniform_int_distribution<int> heightDist(config.minRoomHeight, maxRoomHeight);

		int roomWidth = widthDist(rng);
		int roomHeight = heightDist(rng);

		uniform_int_distribution<int> xDist(leaf.x+config.margin, leaf.x+leaf.width-config.margin-roomWidth);
		uniform_int_distribution<int> yDist(leaf.y+config.margin,leaf.y+leaf.height-config.margin-roomHeight);

		int roomX = xDist(rng);
		int roomY = yDist(rng);

		room.id = static_cast<int>(rooms.size());
		room.area = {
			roomX,
			roomY,
			roomWidth,
			roomHeight
		};
		rooms.push_back(room);
	}
	return rooms;
}

struct Point2D
{
	double x;
	double y;
};

Point2D GetRoomCenter(const Room& room) {
	Point2D center;

	center.x = room.area.x + room.area.width / 2.0;
	center.y = room.area.y + room.area.height / 2.0;

	return center;
}

/*for (const Room& room : rooms)
{
    Point2D center = GetRoomCenter(room);

    cout << "Room " << room.id
         << " Center: "
         << center.x << ", "
         << center.y << endl;
}*/
// ==================================================
// 7. 打印叶子区域信息
// ==================================================

void PrintLeaves(const vector<Rect>& leaves)
{
	cout << "\n========== BSP Leaves ==========\n";

	for (int i = 0; i < leaves.size(); i++)
	{
		const Rect& r = leaves[i];

		cout << "Leaf " << i
			<< " | Position: ("
			<< r.x << ", " << r.y << ")"
			<< " | Size: "
			<< r.width << " x "
			<< r.height << endl;
	}

	cout << "Total Leaves: "
		<< leaves.size() << endl;
}


// ==================================================
// 8. 打印房间信息
// ==================================================

void PrintRooms(const vector<Room>& rooms)
{
	cout << "\n========== Generated Rooms ==========\n";

	for (const Room& room : rooms)
	{
		Point2D center = GetRoomCenter(room);

		cout << "Room " << room.id
			<< " | Position: ("
			<< room.area.x << ", "
			<< room.area.y << ")"
			<< " | Size: "
			<< room.area.width << " x "
			<< room.area.height
			<< " | Center: ("
			<< center.x << ", "
			<< center.y << ")"
			<< endl;
	}

	cout << "Total Rooms: "
		<< rooms.size() << endl;
}


// ==================================================
// 9. 绘制房间地图
// ==================================================

void DrawRooms(
	int mapWidth,
	int mapHeight,
	const vector<Room>& rooms)
{
	vector<vector<char>> canvas(
		mapHeight,
		vector<char>(mapWidth, '+')
	);

	// 将房间绘制到地图上
	for (const Room& room : rooms)
	{
		char symbol =
			'A' + (room.id % 26);

		for (int y = room.area.y;
			y < room.area.y + room.area.height;
			y++)
		{
			for (int x = room.area.x;
				x < room.area.x + room.area.width;
				x++)
			{
				if (x >= 0 && x < mapWidth &&
					y >= 0 && y < mapHeight)
				{
					canvas[y][x] = symbol;
				}
			}
		}
	}

	cout << "\n========== Dungeon Map ==========\n";

	for (int y = 0; y < mapHeight; y++)
	{
		for (int x = 0; x < mapWidth; x++)
		{
			cout << canvas[y][x];
		}

		cout << endl;
	}
}


int main()
{
	// ----------------------------------------------
	// A. 设置地图尺寸
	// ----------------------------------------------

	const int MAP_WIDTH = 60;
	const int MAP_HEIGHT = 30;

	// ----------------------------------------------
	// B. 创建随机数生成器
	// ----------------------------------------------

	// 固定随机种子，方便调试和复现结果
	mt19937 rng(20261120);

	// ----------------------------------------------
	// C. 配置 BSP 参数
	// ----------------------------------------------

	BSPConfig bspConfig;

	bspConfig.minLeafWidth = 12;
	bspConfig.minLeafHeight = 10;

	bspConfig.maxDepth = 4;

	bspConfig.aspectRatioThreshold = 1.25;

	// ----------------------------------------------
	// D. 创建根节点
	// ----------------------------------------------

	auto root = make_unique<BSPNode>();

	root->area =
	{
		0,
		0,
		MAP_WIDTH,
		MAP_HEIGHT
	};

	root->depth = 0;

	// ----------------------------------------------
	// E. 开始 BSP 分割
	// ----------------------------------------------

	SplitNode(*root, bspConfig, rng);

	// ----------------------------------------------
	// F. 收集所有叶子区域
	// ----------------------------------------------

	vector<Rect> leaves;

	CollectLeaves(*root, leaves);

	PrintLeaves(leaves);

	// ----------------------------------------------
	// G. 配置房间生成参数
	// ----------------------------------------------

	RoomConfig roomConfig;

	roomConfig.minRoomWidth = 6;
	roomConfig.maxRoomWidth = 20;

	roomConfig.minRoomHeight = 6;
	roomConfig.maxRoomHeight = 15;

	roomConfig.margin = 1;

	// ----------------------------------------------
	// H. 生成房间
	// ----------------------------------------------

	vector<Room> rooms =
		GenerateRooms(leaves, roomConfig, rng);

	PrintRooms(rooms);

	// ----------------------------------------------
	// I. 绘制房间地图
	// ----------------------------------------------

	DrawRooms(
		MAP_WIDTH,
		MAP_HEIGHT,
		rooms
	);

	return 0;
}