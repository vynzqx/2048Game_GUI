#pragma once
#include "Game2048Define.h"
#include <vector>

namespace Game2048
{
	/**
	* Implementations of this interface manage the game data, including board state and score.
	*/
	class IGame2048Context
	{
	public:
		/**
		* Gets the value at the specified position (0 represents an empty cell).
		*/
		virtual int GetCellValue(int row, int column) = 0;

		/**
		* Sets the value at the specified position.
		*/
		virtual void SetCellValue(int row, int column, int value) = 0;

		/**
		* Gets the current game state.
		*/
		virtual GAME_STATE GetCurrentState() = 0;

		/**
		* Sets the game state.
		*/
		virtual void SetCurrentState(GAME_STATE state) = 0;

		/**
		* Gets the current score.
		*/
		virtual int GetScore() = 0;

		/**
		* Adds points to the score.
		*/
		virtual void AddScore(int points) = 0;

		/**
		* Gets the best score.
		*/
		virtual int GetBestScore() = 0;

		/**
		* Updates the best score (if the current score is higher).
		*/
		virtual void UpdateBestScore() = 0;

		/**
		* Gets all empty cell positions.
		*/
		virtual CellPositionVector GetEmptyCells() = 0;

		/**
		* Initializes or resets the board.
		*/
		virtual void ResetBoard() = 0;

		/**
		* Spawns a new tile in a random empty cell (90% chance for 2, 10% chance for 4).
		* \return The spawn information (position and value).
		*/
		virtual SpawnInfo SpawnRandomTile() = 0;

		/**
		* Checks if there are any valid moves left.
		*/
		virtual bool HasValidMoves() = 0;

		/**
		* Checks if the 2048 win value has been reached.
		*/
		virtual bool HasReachedWinValue() = 0;

		/**
		* Sets the board size.
		*/
		virtual void SetBoardSize(int size) = 0;

		/**
		* Gets the board's edge size.
		*/
		virtual int GetBoardSize() = 0;

		/**
		* Manually sets the score.
		*/
		virtual void SetScore(int s) = 0;

		/**
		* Manually sets the best score.
		*/
		virtual void SetBestScore(int s) = 0;

		/**
		* Saves a snapshot of the current state for Undo functionality.
		*/
		virtual void SaveSnapshot() = 0;

		/**
		* Reverts the board to the previous snapshot.
		* \return True if successful, false if there is no history.
		*/
		virtual bool Undo() = 0;

		/**
		* Saves the current game state to a local text file.
		*/
		virtual void SaveToFile() = 0;

		/**
		* Loads the game state from a local text file.
		* \return True if successfully loaded, false otherwise.
		*/
		virtual bool LoadFromFile() = 0;

		/**
		* Deletes the save file so a Game Over state isn't loaded later.
		*/
		virtual void DeleteSave() = 0;

		/**
		* Gets the remaining time in seconds.
		*/
		virtual int GetTimeRemaining() = 0;

		/**
		* Sets the remaining time in seconds.
		*/
		virtual void SetTimeRemaining(int t) = 0;


		virtual void AddToLeaderboard(int score) = 0;
	};
}