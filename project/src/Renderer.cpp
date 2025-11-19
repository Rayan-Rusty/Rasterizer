//External includes
#include "SDL.h"
#include "SDL_surface.h"

//Project includes
#include "Renderer.h"
#include "Maths.h"
#include "Texture.h"
#include "Utils.h"

using namespace dae;

Renderer::Renderer(SDL_Window* pWindow) :
	m_pWindow(pWindow)
{
	//Initialize
	SDL_GetWindowSize(pWindow, &m_Width, &m_Height);

	//Create Buffers
	m_pFrontBuffer = SDL_GetWindowSurface(pWindow);
	m_pBackBuffer = SDL_CreateRGBSurface(0, m_Width, m_Height, 32, 0, 0, 0, 0);
	m_pBackBufferPixels = (uint32_t*)m_pBackBuffer->pixels;

	//m_pDepthBufferPixels = new float[m_Width * m_Height];

	//Initialize Camera
	m_Camera.Initialize(60.f, { .0f,.0f,-10.f });
}

Renderer::~Renderer()
{
	//delete[] m_pDepthBufferPixels;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);
}




void Renderer::Render()
{
	//triangle hardcoded
	std::vector<Vertex> vertices_nd
	{

		{{0,2,0} ,{1,0,0}},
		{{1.5f, -1.f , 0.f} , {1,0,0}},
		{{-1.5f,-1.f,0.f},{1,0,0}},

		{{0,4,2 }, { 1,0,0}},
		{{3,-2,2}, { 0, 1, 0} },
		{{-3,-2,2} , { 0, 0.f, 1.f }}
	};

	std::vector<float> ZDepths;
	ZDepths.resize(vertices_nd.size());

	std::vector<Vertex> vertices_screen;

	vertices_screen.resize(vertices_nd.size());

	//change them into spacevertex
	VertexTransformationFunction(vertices_nd, vertices_screen);


	for (size_t i = 0; i < ZDepths.size(); i++) ZDepths[i] = FLT_MAX;
	

	//@START
	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);

	//RENDER LOGIC
	for (int px{}; px < m_Width; ++px)
	{
		for (int py{}; py < m_Height; ++py)
		{
			Vector2 pixelCenter{ float(px) + 0.5f, float(py) + 0.5f };

			ColorRGB finalColor{ 0.f, 0.f, 0.f }; // default black
			if (Utils::HitTest_Triangle(pixelCenter, vertices_screen))
			{
				Vector3 weights = Utils::Barycentric(pixelCenter, vertices_screen);
				 finalColor =
					vertices_screen[0].color * weights.x +  // weight for vertex 0
					vertices_screen[1].color * weights.y +  // weight for vertex 1
					vertices_screen[2].color * weights.z;   // weight for vertex 2
			}

			finalColor.MaxToOne();

			m_pBackBufferPixels[px + py * m_Width] = SDL_MapRGB(m_pBackBuffer->format,
				static_cast<uint8_t>(finalColor.r * 255),
				static_cast<uint8_t>(finalColor.g * 255),
				static_cast<uint8_t>(finalColor.b * 255));
		}
	}

	//@END
	//Update SDL Surface
	SDL_UnlockSurface(m_pBackBuffer);
	SDL_BlitSurface(m_pBackBuffer, 0, m_pFrontBuffer, 0);
	SDL_UpdateWindowSurface(m_pWindow);
}

void Renderer::VertexTransformationFunction(const std::vector<Vertex>& vertices_in, std::vector<Vertex>& vertices_out) const
{
	for (size_t i{ 0 }; i < vertices_in.size(); i++)
	{
		//world to view space
		Vector3 WorldToView = m_Camera.viewMatrix.TransformPoint(vertices_in[i].position);

		//view space to projected??	+ fov applied
		const float aspectRatio = static_cast<float>(m_Width) / static_cast<float>(m_Height);
		Vector3 projected;
		projected.x = WorldToView.x / (WorldToView.z * m_Camera.fov * aspectRatio);
		projected.y = WorldToView.y / (WorldToView.z * m_Camera.fov);
		projected.z = WorldToView.z;


		//NDC to Screenspace
		vertices_out[i].position.x = ((projected.x + 1.f) / 2) * m_Width;
		vertices_out[i].position.y = ((1.f - projected.y) / 2) * m_Height;
		vertices_out[i].position.z = projected.z;

		vertices_out[i].color = vertices_in[i].color;
	};
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}
