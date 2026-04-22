#pragma once
#include <utility>
#include <functional>
#include <vector>

namespace Game2048
{
	// 滑動方向
	enum class DIRECTION
	{
		UP,
		DOWN,
		LEFT,
		RIGHT
	};

	// 遊戲狀態
	enum class GAME_STATE
	{
		PLAYING,	// 遊戲進行中
		WON,		// 達成 2048（可繼續玩）
		LOST		// 無法移動，遊戲結束
	};

	// 棋盤大小（預設 4x4）
	const int BOARD_SIZE = 4;

	// 勝利目標
	const int WIN_VALUE = 2048;

	typedef std::pair<int, int> CellPosition;

	typedef std::vector<CellPosition> CellPositionVector;

	typedef std::function<void()> Callback;

	typedef std::function<void(DIRECTION)> DirectionCallback;

	// 移動資訊：從哪裡移動到哪裡
	struct MoveInfo
	{
		CellPosition from;
		CellPosition to;
		bool merged;  // 是否為合併動作
	};

	typedef std::vector<MoveInfo> MoveInfoVector;

	// 新方塊生成資訊
	struct SpawnInfo
	{
		CellPosition position;
		int value;  // 2 或 4
	};
}
#pragma once