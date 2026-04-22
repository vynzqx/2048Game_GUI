#pragma once
#include "Game2048Define.h"
#include <functional>

namespace Game2048
{
	/**
	* \class IGame2048Input
	* \brief Implementations of this interface capture player interactions.
	*/
	class IGame2048Input
	{
	public:
		/**
		* \brief Waits for the player to input a direction (Up, Down, Left, Right).
		* \param callback Triggered when the player presses a direction key.
		* \param tickCallback Triggered every 1 second while waiting for input. Returns true to exit loop.
		*/
		virtual void WaitDirectionInput(DirectionCallback callback, std::function<bool()> tickCallback = nullptr) = 0;

		/**
		* \brief Waits for the player to press the restart key.
		* \param callback Triggered when the player chooses to restart.
		*/
		virtual void WaitRestartInput(Callback callback) = 0;

		/**
		* \brief Waits for the player to press the continue key (after reaching 2048).
		* \param callback Triggered when the player chooses to continue. Passes the pressed key.
		*/
		virtual void WaitContinueInput(std::function<void(char)> callback) = 0;

		/**
		* \brief Waits for cheat or utility input keys.
		* \param callback Triggered with the specific key character pressed.
		*/
		virtual void WaitCheatInput(std::function<void(char)> callback) = 0;

		/**
		* \brief Sets the input lock state to prevent or allow player inputs.
		* \param lockState True to lock inputs, false to unlock.
		*/
		virtual void SetInputLock(bool lockState) = 0;
	};
}