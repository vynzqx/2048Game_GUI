#include "Game2048Logic.h"
#include "Game2048Define.h"
#include <algorithm>
#include <thread>    
#include <windows.h> 
#include <conio.h>   

namespace Game2048
{
	Game2048Logic::Game2048Logic(IGame2048Context* ctx, IGame2048Input* inp, IGame2048View* vw)
		: context(ctx), input(inp), view(vw), hasWonBefore(false)
	{
	}

	void Game2048Logic::Execute()
	{
		view->Initialize();
		StartGame();
	}

	void Game2048Logic::StartGame()
	{
		hasWonBefore = false;

		bool isLoaded = false;
		for (int r = 0; r < context->GetBoardSize(); ++r) {
			for (int c = 0; c < context->GetBoardSize(); ++c) {
				if (context->GetCellValue(r, c) != 0) isLoaded = true;
			}
		}

		if (isLoaded && context->GetCurrentState() == GAME_STATE::PLAYING) {
			view->UpdateScoreDisplay(context->GetScore(), context->GetBestScore());
			view->RedrawBoard(context);
			WaitForPlayerInput();
			return;
		}

		context->ResetBoard();
		input->SetInputLock(true);

		SpawnInfo first = context->SpawnRandomTile();
		SpawnInfo second = context->SpawnRandomTile();

		view->ShowGameStarting(context, [this, first, second]()
			{
				view->ShowTileSpawning(first, [this, second]()
					{
						view->ShowTileSpawning(second, [this]()
							{
								view->UpdateScoreDisplay(context->GetScore(), context->GetBestScore());
								input->SetInputLock(false);
								WaitForPlayerInput();
							});
					});
			});
	}

	void Game2048Logic::WaitForPlayerInput()
	{
		input->SetInputLock(false);

		input->WaitDirectionInput(
			[this](DIRECTION direction)
			{
				if (ProcessMove(direction))
				{
					input->SetInputLock(true);
					SpawnInfo spawn = context->SpawnRandomTile();

					view->ShowTileSpawning(spawn, [this]() {
						view->UpdateScoreDisplay(context->GetScore(), context->GetBestScore());
						view->RedrawBoard(context);
						CheckGameState();
						});
				}
				else
				{
					WaitForPlayerInput();
				}
			},
			[this]() -> bool
			{
				if (context->GetCurrentState() == GAME_STATE::PLAYING) {
					int currentTime = context->GetTimeRemaining();
					if (currentTime > 0) {
						context->SetTimeRemaining(currentTime - 1);
						view->RedrawBoard(context);
						context->SaveToFile();

						if (currentTime <= 11 && currentTime > 1) {
							std::thread([]() { Beep(800, 50); }).detach();
						}

						if (currentTime - 1 <= 0) {
							context->SetCurrentState(GAME_STATE::LOST);
							context->DeleteSave();

							context->AddToLeaderboard(context->GetScore());

							view->ShowGameOver(true, context->GetScore(), [this]() {
								input->WaitRestartInput([this]() { RestartGame(); });
								});
							return true;
						}
					}
				}
				return false;
			}
			);

		input->WaitCheatInput([this](char key) {
			HandleCheat(key);
			if (context->GetCurrentState() == GAME_STATE::PLAYING) {
				WaitForPlayerInput();
			}
			});
	}

	void Game2048Logic::HandleCheat(char key)
	{
		if (key == 'G' || key == 'g') {
			context->SetCellValue(0, 0, 2048);
			view->RedrawBoard(context);
			CheckGameState();
		}
		else if (key == 'B' || key == 'b') {
			context->SetCurrentState(GAME_STATE::LOST);
			context->DeleteSave();
			bool isTimeOut = (context->GetTimeRemaining() <= 0);
			view->ShowGameOver(isTimeOut, context->GetScore(), [this]() {
				input->WaitRestartInput([this]() { RestartGame(); });
				});
		}
		else if (key == 'U' || key == 'u') {
			if (context->Undo()) {
				view->UpdateScoreDisplay(context->GetScore(), context->GetBestScore());
				view->RedrawBoard(context);
			}
		}
		else if (key == 'R' || key == 'r') {
			RestartGame();
		}
		else if (key == 'T' || key == 't') {
			view->ToggleTheme();
			view->Initialize();
			view->RedrawBoard(context);
		}
	}

	bool Game2048Logic::ProcessMove(DIRECTION direction)
	{
		context->SaveSnapshot();
		int size = context->GetBoardSize();
		std::vector<std::vector<int>> old(size, std::vector<int>(size));

		for (int i = 0; i < size; i++) {
			for (int j = 0; j < size; j++) {
				old[i][j] = context->GetCellValue(i, j);
			}
		}

		ProcessMoveInDirection(direction);

		bool changed = false;
		for (int i = 0; i < size; i++) {
			for (int j = 0; j < size; j++) {
				if (old[i][j] != context->GetCellValue(i, j)) {
					changed = true;
					break;
				}
			}
			if (changed) break;
		}

		if (!changed) context->Undo();
		else context->SaveToFile();

		return changed;
	}

	void Game2048Logic::ProcessMoveInDirection(DIRECTION direction)
	{
		int size = context->GetBoardSize();
		for (int i = 0; i < size; i++)
		{
			std::vector<int> line = GetLine(i, direction);
			int scoreDelta = 0;
			std::vector<int> mergedLine = MergeLine(line, scoreDelta);
			SetLine(i, direction, mergedLine);
			context->AddScore(scoreDelta);
			if (scoreDelta > 0) view->UpdateScoreDisplay(context->GetScore(), context->GetBestScore());
		}
	}

	std::vector<int> Game2048Logic::GetLine(int index, DIRECTION direction)
	{
		std::vector<int> line;
		int size = context->GetBoardSize();
		for (int i = 0; i < size; i++)
		{
			int row = 0, col = 0;
			switch (direction)
			{
			case DIRECTION::LEFT:  row = index; col = i; break;
			case DIRECTION::RIGHT: row = index; col = (size - 1) - i; break;
			case DIRECTION::UP:    row = i; col = index; break;
			case DIRECTION::DOWN:  row = (size - 1) - i; col = index; break;
			}
			line.push_back(context->GetCellValue(row, col));
		}
		return line;
	}

	void Game2048Logic::SetLine(int index, DIRECTION direction, const std::vector<int>& line)
	{
		int size = context->GetBoardSize();
		for (int i = 0; i < size; i++)
		{
			int row = 0, col = 0;
			switch (direction)
			{
			case DIRECTION::LEFT:  row = index; col = i; break;
			case DIRECTION::RIGHT: row = index; col = (size - 1) - i; break;
			case DIRECTION::UP:    row = i; col = index; break;
			case DIRECTION::DOWN:  row = (size - 1) - i; col = index; break;
			}
			context->SetCellValue(row, col, line[i]);
		}
	}

	std::vector<int> Game2048Logic::MergeLine(const std::vector<int>& line, int& scoreDelta)
	{
		scoreDelta = 0;
		std::vector<int> nonZero;
		std::vector<int> merged;
		int size = context->GetBoardSize();

		for (int num : line) if (num != 0) nonZero.push_back(num);

		for (int i = 0; i < (int)nonZero.size(); i++)
		{
			if (i < (int)nonZero.size() - 1 && nonZero[i] == nonZero[i + 1])
			{
				int val = nonZero[i] * 2;
				merged.push_back(val);
				scoreDelta += val;
				view->ShowTileMerging({ 0, 0 }, val, []() {});
				i++;
			}
			else { merged.push_back(nonZero[i]); }
		}

		while ((int)merged.size() < size) merged.push_back(0);
		return merged;
	}

	void Game2048Logic::CheckGameState()
	{
		if (!hasWonBefore && context->HasReachedWinValue())
		{
			hasWonBefore = true;
			context->SetCurrentState(GAME_STATE::WON);
			view->ShowWinScreen([this]()
				{
					input->WaitContinueInput([this](char key) {
						if (key == 'r' || key == 'R') {
							RestartGame();
						}
						else if (key == 27) { // 27 = tombol ESC
							exit(0);
						}
						else {
							context->SetCurrentState(GAME_STATE::PLAYING);
							view->Initialize();

							// --- MAGIC HAPPENS HERE ---
							// Kita kembalikan tombol yang baru ditekan ke dalam memori keyboard.
							// Jadi jika itu W, A, S, D, atau Panah, game akan langsung bereaksi!
							_ungetch(static_cast<unsigned char>(key));

							WaitForPlayerInput();
						}
						});
				});
			return;
		}

		if (!context->HasValidMoves())
		{
			context->SetCurrentState(GAME_STATE::LOST);
			context->UpdateBestScore();
			context->DeleteSave();

			context->AddToLeaderboard(context->GetScore());

			view->ShowGameOver(false, context->GetScore(), [this]() {
				input->WaitRestartInput([this]() { RestartGame(); });
				});
			return;
		}

		if (context->GetCurrentState() == GAME_STATE::PLAYING)
		{
			WaitForPlayerInput();
		}
	}

	void Game2048Logic::RestartGame()
	{
		context->UpdateBestScore();
		context->ResetBoard();
		context->DeleteSave();
		view->Initialize();
		StartGame();
	}
}