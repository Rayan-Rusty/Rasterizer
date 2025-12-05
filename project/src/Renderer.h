#pragma once
#include <cstdint>
#include <vector>
#include "Camera.h"

struct SDL_Window;
struct SDL_Surface;

namespace dae
{
	class Texture;
	struct Mesh;
	struct Vertex;
	struct Vertex_Out;
	class Timer;
	class Scene;

	class Renderer final
	{
	public:
		Renderer(SDL_Window* pWindow);
		~Renderer();

		Renderer(const Renderer&) = delete;
		Renderer(Renderer&&) noexcept = delete;
		Renderer& operator=(const Renderer&) = delete;
		Renderer& operator=(Renderer&&) noexcept = delete;

		void Update(Timer* pTimer);
		void Render();

		bool SaveBufferToImage() const;

		void VertexTransformationFunction(const std::vector<Vertex>& vertices_in, std::vector<Vertex_Out>& vertices_out) const;

		void ToggleRotation() { m_ToggleRotation = !m_ToggleRotation; }
		void ToggleNormal() { m_ToggleNormal= !m_ToggleNormal; }
		void ToggleDepth() { m_toggleDepth = !m_toggleDepth; }
		void CycleLightingMode()
		{
			switch (m_CurrentLightingMode)
			{
			case LightingMode::ObservedArea:
				m_CurrentLightingMode = LightingMode::Diffuse;
				break;
			case LightingMode::Diffuse:
				m_CurrentLightingMode = LightingMode::Specular;
				break;
			case LightingMode::Specular:
				m_CurrentLightingMode = LightingMode::Combined;
				break;
			case LightingMode::Combined:
				m_CurrentLightingMode = LightingMode::ObservedArea;
				break;
			}

		}
	private:

		enum class LightingMode
		{
			ObservedArea,
			Diffuse,
			Specular,
			Combined

		};

		SDL_Window* m_pWindow{};

		SDL_Surface* m_pFrontBuffer{ nullptr };
		SDL_Surface* m_pBackBuffer{ nullptr };
		uint32_t* m_pBackBufferPixels{};




		LightingMode m_CurrentLightingMode{ LightingMode::Combined };

		Mesh* m_pMesh{ nullptr };
		float* m_pDepthBufferPixels{};
		float m_RotationAngle{ 0.0f };
		Camera m_Camera{};
		bool m_ToggleNormal{ true };
		bool m_ToggleRotation{ false };
		bool m_toggleDepth{ true };
		Texture* m_pTexture{ nullptr };
		Texture* m_pNormalMap{ nullptr };
		Texture* m_pGlossMap{ nullptr };
		Texture* m_pSpecularMap{ nullptr };
		int m_Width{};
		int m_Height{};
	};
}
