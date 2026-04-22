#include <SFML/Graphics.hpp>
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <string>
#include <thread>
#include <chrono>
#include <fstream> 
#include <sstream> 
#include <algorithm>

#include "Game2048Define.h"
#include "IGame2048Context.h"
#include "IGame2048Input.h"
#include "IGame2048View.h"
#include "Game2048Logic.h"

namespace Game2048 {

	struct GameStateSnapshot {
		std::vector<std::vector<int>> board;
		int score;
	};

	// 保留你原本完美的核心資料結構
	class GameContext : public IGame2048Context {
	private:
		std::vector<std::vector<int>> board;
		int boardSize = 4;
		int score = 0;
		int bestScore = 0;
		GAME_STATE currentState = GAME_STATE::PLAYING;
		int timeRemaining = 300;
		std::vector<GameStateSnapshot> history;
		const size_t MAX_UNDO = 10;

	public:
		void SetBoardSize(int size) override {
			boardSize = size;
			board.assign(size, std::vector<int>(size, 0));
			history.clear();
			if (size == 3) timeRemaining = 180;
			else if (size == 6) timeRemaining = 900;
			else timeRemaining = 300;
		}
		int GetBoardSize() override { return boardSize; }
		int GetTimeRemaining() override { return timeRemaining; }
		void SetTimeRemaining(int t) override { timeRemaining = t; }

		GameContext() { ResetBoard(); }

		void ResetBoard() override {
			score = 0;
			currentState = GAME_STATE::PLAYING;
			board.assign(boardSize, std::vector<int>(boardSize, 0));
			history.clear();
			if (boardSize == 3) timeRemaining = 180;
			else if (boardSize == 6) timeRemaining = 900;
			else timeRemaining = 300;
		}

		int GetCellValue(int row, int col) override { return board[row][col]; }
		void SetCellValue(int row, int col, int value) override { board[row][col] = value; }

		CellPositionVector GetEmptyCells() override {
			CellPositionVector empty;
			for (int r = 0; r < boardSize; ++r)
				for (int c = 0; c < boardSize; ++c)
					if (board[r][c] == 0) empty.push_back({ r, c });
			return empty;
		}

		SpawnInfo SpawnRandomTile() override {
			CellPositionVector empty = GetEmptyCells();
			SpawnInfo info;
			if (!empty.empty()) {
				int idx = rand() % empty.size();
				int val = (rand() % 10 < 9) ? 2 : 4;
				board[empty[idx].first][empty[idx].second] = val;
				info.position = empty[idx];
				info.value = val;
			}
			return info;
		}

		void AddScore(int points) override {
			score += points;
			UpdateBestScore();
		}
		int GetScore() override { return score; }
		int GetBestScore() override { return bestScore; }
		void SetScore(int s) override { score = s; }
		void SetBestScore(int s) override { if (s > bestScore) bestScore = s; }
		void UpdateBestScore() override { if (score > bestScore) bestScore = score; }

		bool HasReachedWinValue() override {
			for (int r = 0; r < boardSize; ++r)
				for (int c = 0; c < boardSize; ++c)
					if (board[r][c] >= WIN_VALUE) return true;
			return false;
		}

		bool HasValidMoves() override {
			if (!GetEmptyCells().empty()) return true;
			for (int r = 0; r < boardSize; ++r) {
				for (int c = 0; c < boardSize; ++c) {
					if (c < boardSize - 1 && board[r][c] == board[r][c + 1]) return true;
					if (r < boardSize - 1 && board[r][c] == board[r + 1][c]) return true;
				}
			}
			return false;
		}

		void SetCurrentState(GAME_STATE state) override { currentState = state; }
		GAME_STATE GetCurrentState() override { return currentState; }

		void SaveSnapshot() override {
			GameStateSnapshot snap;
			snap.board = board;
			snap.score = score;
			history.push_back(snap);
			if (history.size() > MAX_UNDO) history.erase(history.begin());
		}

		bool Undo() override {
			if (history.empty()) return false;
			GameStateSnapshot lastState = history.back();
			board = lastState.board;
			score = lastState.score;
			history.pop_back();
			return true;
		}

		void SaveToFile() override {
			std::ofstream outFile("savegame.txt");
			if (outFile.is_open()) {
				outFile << boardSize << " " << score << " " << bestScore << " " << (int)currentState << " " << timeRemaining << "\n";
				for (int r = 0; r < boardSize; ++r) {
					for (int c = 0; c < boardSize; ++c) outFile << board[r][c] << " ";
					outFile << "\n";
				}
				outFile.close();
			}
		}

		bool LoadFromFile() override {
			std::ifstream inFile("savegame.txt");
			if (inFile.is_open()) {
				std::string firstLine;
				std::getline(inFile, firstLine);
				std::stringstream ss(firstLine);
				int savedSize = 4, savedScore = 0, savedBest = 0, savedState = 0, savedTime = 0;
				if (ss >> savedSize >> savedScore >> savedBest >> savedState) {
					if (ss >> savedTime) timeRemaining = savedTime;
					else timeRemaining = (savedSize == 3) ? 180 : (savedSize == 6 ? 900 : 300);

					SetBoardSize(savedSize);
					if (savedTime > 0) timeRemaining = savedTime;

					score = savedScore;
					bestScore = savedBest;
					currentState = (GAME_STATE)savedState;
					for (int r = 0; r < boardSize; ++r)
						for (int c = 0; c < boardSize; ++c) inFile >> board[r][c];
					inFile.close();
					return true;
				}
			}
			return false;
		}

		void DeleteSave() override { std::remove("savegame.txt"); }

		void AddToLeaderboard(int finalScore) override {
			std::vector<int> scores;
			int s;
			std::ifstream inFile("leaderboard.txt");
			if (inFile.is_open()) {
				while (inFile >> s) scores.push_back(s);
				inFile.close();
			}
			scores.push_back(finalScore);
			std::sort(scores.rbegin(), scores.rend());
			std::ofstream outFile("leaderboard.txt");
			if (outFile.is_open()) {
				for (size_t i = 0; i < scores.size() && i < 5; ++i) outFile << scores[i] << "\n";
				outFile.close();
			}
		}
	};

	// --- 全新的 SFML 輸入捕捉系統 ---
	class SFMLInput : public IGame2048Input {
	private:
		sf::RenderWindow& window;
		char pendingCheatKey = 0;
		std::chrono::steady_clock::time_point lastTick;

	public:
		SFMLInput(sf::RenderWindow& win) : window(win) {
			lastTick = std::chrono::steady_clock::now();
		}

		void SetInputLock(bool locked) override {}

		void WaitDirectionInput(DirectionCallback callback, std::function<bool()> tickCallback = nullptr) override {
			while (window.isOpen()) {
				auto now = std::chrono::steady_clock::now();
				if (std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTick).count() >= 1000) {
					lastTick = now;
					if (tickCallback && tickCallback()) return;
				}

				sf::Event event;
				while (window.pollEvent(event)) {
					if (event.type == sf::Event::Closed) {
						window.close();
						exit(0);
					}
					if (event.type == sf::Event::KeyPressed) {
						auto code = event.key.code;
						if (code == sf::Keyboard::W || code == sf::Keyboard::Up) { callback(DIRECTION::UP); return; }
						if (code == sf::Keyboard::S || code == sf::Keyboard::Down) { callback(DIRECTION::DOWN); return; }
						if (code == sf::Keyboard::A || code == sf::Keyboard::Left) { callback(DIRECTION::LEFT); return; }
						if (code == sf::Keyboard::D || code == sf::Keyboard::Right) { callback(DIRECTION::RIGHT); return; }

						// 捕捉作弊按鍵與功能鍵
						if (code == sf::Keyboard::U) { pendingCheatKey = 'U'; return; }
						if (code == sf::Keyboard::R) { pendingCheatKey = 'R'; return; }
						if (code == sf::Keyboard::G) { pendingCheatKey = 'G'; return; }
						if (code == sf::Keyboard::B) { pendingCheatKey = 'B'; return; }
						if (code == sf::Keyboard::T) { pendingCheatKey = 'T'; return; }
					}
				}
				std::this_thread::sleep_for(std::chrono::milliseconds(15));
			}
		}

		void WaitContinueInput(std::function<void(char)> callback) override {
			while (window.isOpen()) {
				sf::Event event;
				while (window.pollEvent(event)) {
					if (event.type == sf::Event::Closed) exit(0);
					if (event.type == sf::Event::KeyPressed) {
						if (event.key.code == sf::Keyboard::R) callback('r');
						else if (event.key.code == sf::Keyboard::Escape) exit(0);
						else callback('c');
						return;
					}
				}
			}
		}

		void WaitRestartInput(Callback callback) override {
			while (window.isOpen()) {
				sf::Event event;
				while (window.pollEvent(event)) {
					if (event.type == sf::Event::Closed) exit(0);
					if (event.type == sf::Event::KeyPressed) {
						if (event.key.code == sf::Keyboard::R) { callback(); return; }
						if (event.key.code == sf::Keyboard::Escape) exit(0);
					}
				}
			}
		}

		void WaitCheatInput(std::function<void(char)> callback) override {
			if (pendingCheatKey != 0) {
				char key = pendingCheatKey;
				pendingCheatKey = 0;
				callback(key);
			}
		}
	};

	// --- 全新的 SFML 圖形介面 ---
	class SFMLView : public IGame2048View {
	private:
		sf::RenderWindow& window;
		sf::Font font;
		bool isLightMode = true;
		bool isGameOver = false;
		bool isWin = false;
		std::string overlayMsg = "";
		std::string feedbackMsg = "";
		IGame2048Context* lastCtx = nullptr;

		sf::Color GetTileColor(int v) {
			switch (v) {
			case 2: return sf::Color(238, 228, 218);
			case 4: return sf::Color(237, 224, 200);
			case 8: return sf::Color(242, 177, 121);
			case 16: return sf::Color(245, 149, 99);
			case 32: return sf::Color(246, 124, 95);
			case 64: return sf::Color(246, 94, 59);
			case 128: return sf::Color(237, 207, 114);
			case 256: return sf::Color(237, 204, 97);
			case 512: return sf::Color(237, 200, 80);
			case 1024: return sf::Color(237, 197, 63);
			case 2048: return sf::Color(237, 194, 46);
			default: return sf::Color(60, 58, 50);
			}
		}

		sf::Color GetTextColor(int v) {
			return (v <= 4) ? sf::Color(119, 110, 101) : sf::Color::White;
		}

	public:
		SFMLView(sf::RenderWindow& win) : window(win) {
			if (!font.loadFromFile("arial.ttf")) {
				std::cout << "[Warning] arial.ttf not found!\n";
			}
		}

		void ToggleTheme() override { isLightMode = !isLightMode; }

		void Initialize() override {
			isGameOver = false;
			isWin = false;
			overlayMsg = "";
			feedbackMsg = "";
		}

		void RedrawBoard(IGame2048Context* ctx) override {
			lastCtx = ctx;
			window.clear(isLightMode ? sf::Color(250, 248, 239) : sf::Color(30, 30, 30));

			sf::Text titleText("2048", font, 48);
			titleText.setFillColor(isLightMode ? sf::Color(119, 110, 101) : sf::Color::White);
			titleText.setStyle(sf::Text::Bold);
			titleText.setPosition(20, 20);
			window.draw(titleText);

			sf::Text scoreText("Score: " + std::to_string(ctx->GetScore()) + "  Best: " + std::to_string(ctx->GetBestScore()), font, 20);
			scoreText.setFillColor(titleText.getFillColor());
			scoreText.setPosition(20, 85);
			window.draw(scoreText);

			sf::Text timeText("Time: " + std::to_string(ctx->GetTimeRemaining()) + "s", font, 20);
			timeText.setFillColor(sf::Color(246, 94, 59));
			timeText.setPosition(20, 115);
			window.draw(timeText);

			int size = ctx->GetBoardSize();
			float padding = 12.f;
			float totalSize = 400.f;
			float tileSize = (totalSize - padding * (size + 1)) / size;
			float startX = 20.f;
			float startY = 150.f;

			// 畫棋盤背景
			sf::RectangleShape boardBg(sf::Vector2f(totalSize, totalSize));
			// 根據 isLightMode 切換棋盤底色 (淺色模式維持原本顏色，深色模式改成深灰色)
			boardBg.setFillColor(isLightMode ? sf::Color(187, 173, 160) : sf::Color(60, 60, 60));
			boardBg.setPosition(startX, startY);
			window.draw(boardBg);

			// 畫出所有方塊
			for (int r = 0; r < size; ++r) {
				for (int c = 0; c < size; ++c) {
					int val = ctx->GetCellValue(r, c);
					sf::RectangleShape tile(sf::Vector2f(tileSize, tileSize));
					tile.setPosition(startX + padding + c * (tileSize + padding), startY + padding + r * (tileSize + padding));

					// 根據 isLightMode 切換「空格子」的顏色
					if (val == 0) {
						tile.setFillColor(isLightMode ? sf::Color(205, 193, 180) : sf::Color(85, 85, 85));
					}
					else {
						tile.setFillColor(GetTileColor(val));
					}
					window.draw(tile);

					if (val > 0) {
						sf::Text valText(std::to_string(val), font, 32);
						valText.setFillColor(GetTextColor(val));
						sf::FloatRect textRect = valText.getLocalBounds();
						valText.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
						valText.setPosition(tile.getPosition().x + tileSize / 2.0f, tile.getPosition().y + tileSize / 2.0f);
						window.draw(valText);
					}
				}
			}

			sf::Text hintText("WASD: Move | U: Undo | R: Restart | T: Theme\nG: Instant Win | B: Instant Lose", font, 14);
			hintText.setFillColor(sf::Color(119, 110, 101));
			hintText.setPosition(20, 555);
			window.draw(hintText);

			if (feedbackMsg != "") {
				sf::Text fbText(feedbackMsg, font, 18);
				fbText.setFillColor(sf::Color(246, 94, 59));
				fbText.setPosition(20, 545);
				window.draw(fbText);
			}

			if (isGameOver || isWin) {
				sf::RectangleShape overlay(sf::Vector2f(window.getSize().x, window.getSize().y));
				overlay.setFillColor(sf::Color(237, 224, 200, 180));
				window.draw(overlay);

				sf::Text msg(overlayMsg, font, 50);
				msg.setFillColor(sf::Color(119, 110, 101));
				msg.setStyle(sf::Text::Bold);
				sf::FloatRect textRect = msg.getLocalBounds();
				msg.setOrigin(textRect.left + textRect.width / 2.0f, textRect.top + textRect.height / 2.0f);
				msg.setPosition(window.getSize().x / 2.0f, window.getSize().y / 2.0f - 50);
				window.draw(msg);
			}

			window.display();
		}

		void ShowGameStarting(IGame2048Context* ctx, Callback cb) override { RedrawBoard(ctx); cb(); }
		void ShowTileSpawning(SpawnInfo info, Callback cb) override { cb(); }
		void UpdateScoreDisplay(int s, int b) override {}

		void ShowWinScreen(Callback cb) override {
			isWin = true;
			overlayMsg = "You Win!";
			if (lastCtx) RedrawBoard(lastCtx);
			cb();
		}

		void ShowGameOver(bool isTimeOut, int finalScore, Callback cb) override {
			isGameOver = true;
			overlayMsg = isTimeOut ? "Time's Up!" : "Game Over!";
			if (lastCtx) RedrawBoard(lastCtx);
			cb();
		}

		void ShowTilesMoving(const MoveInfoVector& m, Callback cb) override { cb(); }
		void ShowTileMerging(CellPosition p, int v, Callback cb) override { cb(); }

		void ShowMergeFeedback(int v) override {
			if (v >= 8) {
				feedbackMsg = "Good Job! Created " + std::to_string(v) + "!";
			}
		}
	};
}

int main() {
	srand(static_cast<unsigned>(time(0)));

	Game2048::GameContext ctx;
	bool loaded = false;

	// 先在背後的黑框框裡做簡單的問答
	std::cout << "================================\n      WELCOME TO 2048 GUI      \n================================\n";
	std::ifstream checkFile("savegame.txt");
	if (checkFile.good()) {
		std::cout << "\nFound a save file! Continue? [Y/N]: ";
		char choice; std::cin >> choice;
		if (choice == 'y' || choice == 'Y') loaded = ctx.LoadFromFile();
	}
	checkFile.close();

	if (!loaded) {
		std::cout << "\nSelect Board Size:\n1. Small  (3x3)\n2. Normal (4x4)\n3. Big    (6x6)\nChoice (1-3): ";
		int choice;
		if (!(std::cin >> choice)) { std::cin.clear(); std::cin.ignore(1000, '\n'); choice = 2; }
		ctx.SetBoardSize((choice == 1) ? 3 : (choice == 3 ? 6 : 4));
	}

	// 問完問題後，正式開啟 SFML 華麗視窗！
	sf::RenderWindow window(sf::VideoMode(440, 600), "2048 GUI Version", sf::Style::Titlebar | sf::Style::Close);
	window.setFramerateLimit(60);

	Game2048::SFMLInput input(window);
	Game2048::SFMLView view(window);
	Game2048::Game2048Logic brain(&ctx, &input, &view);

	// 啟動遊戲大腦！
	brain.Execute();

	return 0;
}