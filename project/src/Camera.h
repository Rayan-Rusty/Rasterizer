#pragma once
#include <cassert>
#include <SDL_keyboard.h>
#include <SDL_mouse.h>

#include "Maths.h"
#include "Timer.h"

namespace dae
{
	struct Camera final
	{
		Camera() = default;
		Camera(const Vector3& _origin, float _fovAngle) :
			origin{ _origin },
			fovAngle{ _fovAngle }
		{
		}

		Vector3 origin{};
		float fovAngle{ 45.f };
		float fov{ tanf((fovAngle * TO_RADIANS) / 2.f) };

		Vector3 forward{ Vector3::UnitZ };
		Vector3 up{ Vector3::UnitY };
		Vector3 right{ Vector3::UnitX };

		float totalPitch{};
		float totalYaw{};

		Matrix invViewMatrix{};
		Matrix viewMatrix{};
		Matrix projectionMatrix{};

		float near{ 1.f };
		float far{ 1000.f };
		int screenWidth{ 640 };
		int screenHeight{ 480 };

		void Initialize(float _fovAngle = 90.f, Vector3 _origin = { 0.f,0.f,0.f }, int _screenWidth = 640, int _screenHeight = 480)
		{
			fovAngle = _fovAngle;
			fov = tanf((fovAngle * TO_RADIANS) / 2.f);

			origin = _origin;
		}

		void CalculateViewMatrix()
		{
			//TODO W1
			//ONB => invViewMatrix
			//Inverse(ONB) => ViewMatrix

			//ViewMatrix => Matrix::CreateLookAtLH(...) [not implemented yet]
			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixlookatlh

			Vector3 forwardNormal{ forward.Normalized() };
			//right = normalize(WorldUp X Forward)
			Vector3 RightNormal{ Vector3::Cross({ 0 , 1 ,0 }, forwardNormal).Normalized() };
			//Up = normalize(Forward X Right)
			Vector3 UpNormal{ Vector3::Cross(forwardNormal, RightNormal).Normalized() };

			invViewMatrix = Matrix{
				RightNormal,
				UpNormal,
				forwardNormal,
				origin
			};

			viewMatrix = invViewMatrix.Inverse();



		}

		void CalculateProjectionMatrix()
		{
			//TODO W3

			//ProjectionMatrix => Matrix::CreatePerspectiveFovLH(...) [not implemented yet]
			//DirectX Implementation => https://learn.microsoft.com/en-us/windows/win32/direct3d9/d3dxmatrixperspectivefovlh
			const float aspectRatio = float(screenWidth) / float(screenHeight);

			float xScale = 1.0f / (aspectRatio * fov);
			float yScale = 1.0f / fov;


			float A{ far / (far - near) };
			float B{ -(far * near) / (far - near) };


			Matrix tempMatrix = Matrix{
				Vector4{xScale , 0 , 0 ,0},
				Vector4{0 , yScale, 0 ,0},
				Vector4{0, 0 , A ,1},
				Vector4{0, 0 , B ,0}
			};


			projectionMatrix = tempMatrix;
		}

		void Update(Timer* pTimer)
		{
			const float deltaTime = pTimer->GetElapsed();

			//Camera Update Logic
			//...

			//Keyboard Input
			const uint8_t* pKeyboardState = SDL_GetKeyboardState(nullptr);
			Vector3 moveDirection{ 0,0,0 };


			const float speed{ 10.f };
			if (pKeyboardState[SDL_SCANCODE_W])
			{
				moveDirection += forward;
			}
			else if (pKeyboardState[SDL_SCANCODE_S])
			{
				moveDirection -= forward;
			}
			else if (pKeyboardState[SDL_SCANCODE_A])
			{
				moveDirection -= right;
			}
			else if (pKeyboardState[SDL_SCANCODE_D])
			{
				moveDirection += right;
			}

			if (moveDirection.SqrMagnitude() > 0)
			{
				moveDirection.Normalize();
				origin += moveDirection * speed * deltaTime;
			}

			//Mouse Input
			int mouseX{}, mouseY{};
			const uint32_t mouseState = SDL_GetRelativeMouseState(&mouseX, &mouseY);



			const float rotationSpeed{ 0.1f };
			//RMB + Mouse Move
			if ((mouseState & SDL_BUTTON_RMASK) == SDL_BUTTON_RMASK)
			{
				totalYaw -= mouseX * rotationSpeed * deltaTime;   
				totalPitch -= mouseY * rotationSpeed * deltaTime;   
			}

			//  Move forward/backward
			if ((mouseState & SDL_BUTTON_LMASK) == SDL_BUTTON_LMASK &&
				!(mouseState & SDL_BUTTON_RMASK))
			{
				origin += forward * (-mouseY * speed * deltaTime); 
			}

			// Move world up/down
			if ((mouseState & SDL_BUTTON_LMASK) && (mouseState & SDL_BUTTON_RMASK))
			{
				origin.y -= mouseY * speed * deltaTime; 
			}

			//Rotate yaw ---
			if ((mouseState & SDL_BUTTON_LMASK) == SDL_BUTTON_LMASK &&
				!(mouseState & SDL_BUTTON_RMASK))
			{
				totalYaw -= mouseX * rotationSpeed * deltaTime;
			}

			const float pitchCos{ cos(totalPitch) };
			const float pitchSin{ sin(totalPitch) };
			const float yawCos{ cos(totalYaw) };
			const float yawSin{ sin(totalYaw) };

			const Matrix rotX{ Vector4{1, 0, 0, 0}, Vector4{0, pitchCos, pitchSin, 0}, Vector4{0, -pitchSin, pitchCos, 0},  Vector4{0, 0, 0, 1} };
			const Matrix rotY{ Vector4{yawCos, 0, -yawSin, 0}, Vector4{0, 1, 0, 0}, Vector4{yawSin, 0, yawCos, 0},  Vector4{0, 0, 0, 1} };

			const Matrix finalRotation{ rotX * rotY };

			forward = finalRotation.TransformVector(Vector3::UnitZ);
			forward.Normalize();
			up = Vector3::Cross(forward, right).Normalized();
			right = Vector3::Cross(Vector3::UnitY, forward).Normalized(); 
			//Update Matrices
			CalculateViewMatrix();
			CalculateProjectionMatrix(); 
		}
	};
}
