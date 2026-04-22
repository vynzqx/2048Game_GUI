#pragma once
#include "Game2048Define.h"
#include "IGame2048Context.h"

namespace Game2048
{
	/**
	* Implementations of this interface display the game visually to the player.
	*/
	class IGame2048View
	{
	public:
		/**
		* Initializes the UI.
		*/
		virtual void Initialize() = 0;

		/**
		* Displays the game starting screen.
		* \param context The game data context.
		* \param endCallback Triggered after the animation finishes.
		*/
		virtual void ShowGameStarting(IGame2048Context* context, Callback endCallback) = 0;

		/**
		* Displays the tile moving animation.
		* \param moves All movement information.
		* \param endCallback Triggered after the animation finishes.
		*/
		virtual void ShowTilesMoving(const MoveInfoVector& moves, Callback endCallback) = 0;

		/**
		* Displays the tile merging animation.
		* \param position The position of the merge.
		* \param newValue The new value after merging.
		* \param endCallback Triggered after the animation finishes.
		*/
		virtual void ShowTileMerging(CellPosition position, int newValue, Callback endCallback) = 0;

		/**
		* Displays the new tile spawning animation.
		* \param spawnInfo The spawn information.
		* \param endCallback Triggered after the animation finishes.
		*/
		virtual void ShowTileSpawning(SpawnInfo spawnInfo, Callback endCallback) = 0;

		/**
		* Updates the score display.
		* \param score The current score.
		* \param bestScore The best score.
		*/
		virtual void UpdateScoreDisplay(int score, int bestScore) = 0;

		/**
		* Displays the victory screen for reaching 2048.
		* \param endCallback Triggered after the animation finishes.
		*/
		virtual void ShowWinScreen(Callback endCallback) = 0;

		/**
		* Displays the game over screen.
		* \param isTimeOut True if the game ended because time ran out, False if no moves left.
		* \param finalScore The final score.
		* \param endCallback Triggered after the animation finishes.
		*/
		virtual void ShowGameOver(bool isTimeOut, int finalScore, Callback endCallback) = 0;

		/**
		* Redraws the entire game board.
		* \param context The game data context.
		*/
		virtual void RedrawBoard(IGame2048Context* context) = 0;

		/**
		* Displays visual feedback for high-value merges.
		* \param value The value of the merged tile.
		*/
		virtual void ShowMergeFeedback(int value) = 0;

		/**
		* Toggles the UI theme (Light/Dark mode).
		*/
		virtual void ToggleTheme() = 0;


	};
}