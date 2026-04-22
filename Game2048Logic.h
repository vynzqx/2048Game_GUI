#pragma once
#include "IGame2048Context.h"
#include "IGame2048Input.h"
#include "IGame2048View.h"
#include <vector>

namespace Game2048
{
	/**
	* \class Game2048Logic
	* \brief Represents the core game logic for 2048.
	* Mengatur alur permainan, pergerakan tile, dan integrasi Undo/Cheat.
	*/
	class Game2048Logic
	{
	private:
		IGame2048Context* context;
		IGame2048Input* input;
		IGame2048View* view;

		MoveInfoVector moveBuffer;

		/** \brief Untuk mengecek apakah layar kemenangan sudah pernah muncul */
		bool hasWonBefore;

		/** \brief Memulai permainan baru atau melanjutkan yang ada */
		void StartGame();

		/** \brief Menunggu input WASD, Panah, atau tombol fungsi (U, G, B, R, T) */
		void WaitForPlayerInput();

		/** * \brief Memanggil SaveSnapshot lalu memproses gerakan
		* \param direction Arah pergerakan
		* \return true jika ada perubahan pada board, false jika tidak ada
		*/
		bool ProcessMove(DIRECTION direction);

		/** \brief Memproses pergerakan ke arah tertentu */
		void ProcessMoveInDirection(DIRECTION direction);

		/** \brief Mengecek apakah menang (2048) atau kalah (stuck) */
		void CheckGameState();

		/** \brief Merestart permainan dari awal */
		void RestartGame();

		/** \brief Memanggil context->Undo() */
		void HandleUndo();

		/** * \brief Memproses tombol fungsi dan cheat
		* \param key Tombol yang ditekan
		*/
		void HandleCheat(char key);

		/** \brief Mengambil satu baris/kolom dari board berdasarkan arah */
		std::vector<int> GetLine(int index, DIRECTION direction);

		/** \brief Menulis ulang satu baris/kolom ke board setelah digerakkan/merge */
		void SetLine(int index, DIRECTION direction, const std::vector<int>& line);

		/** * \brief Menggabungkan tile yang sama dalam satu baris
		* \param line Baris yang akan digabungkan
		* \param scoreDelta Variabel referensi untuk menampung tambahan skor dari hasil merge
		* \return Baris baru setelah digabung
		*/
		std::vector<int> MergeLine(const std::vector<int>& line, int& scoreDelta);

	public:
		/**
		* \brief Constructor untuk Game2048Logic
		* \param ctx Pointer ke context game
		* \param inp Pointer ke input handler
		* \param vw Pointer ke view/UI handler
		*/
		Game2048Logic(IGame2048Context* ctx, IGame2048Input* inp, IGame2048View* vw);

		/** \brief Loop utama yang menjalankan permainan */
		void Execute();
	};
}