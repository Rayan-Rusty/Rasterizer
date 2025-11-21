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

	m_pDepthBufferPixels = new float[m_Width * m_Height];

	//Initialize Camera
	m_Camera.Initialize(60.f, { .0f,.0f,-10.f });
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;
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

	std::vector<float> depthBuffer;
	depthBuffer.resize(m_Width * m_Height);

	std::vector<Vertex> vertices_screen;

	vertices_screen.resize(vertices_nd.size());

	//change them into spacevertex
	VertexTransformationFunction(vertices_nd, vertices_screen);
	

	for (size_t i = 0; i < m_Width * m_Height; i++) m_pDepthBufferPixels[i] = FLT_MAX;
	

	//@START
	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);
	uint32_t clearColor = SDL_MapRGB(m_pBackBuffer->format, 100, 100, 100);
	SDL_FillRect(m_pBackBuffer, nullptr, clearColor);
	std::vector<Triangle> triangles;
	//render rasterzier
	for (size_t i = 0; i < vertices_screen.size(); i += 3)
	{
		Triangle tri{ vertices_screen[i], vertices_screen[i + 1], vertices_screen[i + 2] };

		//bounding box variables
		int xMin{ int(std::min({tri.v0.position.x,tri.v1.position.x,tri.v2.position.x})) };
		int xMax{ int(std::max({tri.v0.position.x,tri.v1.position.x,tri.v2.position.x})) };

		int yMin{ int(std::min({tri.v0.position.y,tri.v1.position.y,tri.v2.position.y})) };
		int yMax{ int(std::max({tri.v0.position.y,tri.v1.position.y,tri.v2.position.y}))};


		//clamp it within boundaries 
		xMin = std::max(0, xMin);
		yMin = std::max(0, yMin);

		xMax = std::min(m_Width - 1, xMax);
		yMax = std::min(m_Height - 1, yMax);
		for (int px = xMin; px < xMax; ++px)
		{
			for (int py = yMin; py < yMax; ++py)
			{
				Vector2 pixelCenter{ float(px) + 0.5f, float(py) + 0.5f };
				int idx = px + py * m_Width;
				float pixelDepth = m_pDepthBufferPixels[idx];
				ColorRGB finalColor{ 0.f, 0.f, 0.f };

				if (Utils::HitTest_Triangle(pixelCenter, tri))
				{
					Utils::Barycentric(pixelCenter, tri, finalColor, pixelDepth);


					if (pixelDepth < m_pDepthBufferPixels[idx])
					{
						m_pDepthBufferPixels[idx] = pixelDepth;

						finalColor.MaxToOne();
						m_pBackBufferPixels[idx] = SDL_MapRGB(
							m_pBackBuffer->format,
							static_cast<uint8_t>(finalColor.r * 255),
							static_cast<uint8_t>(finalColor.g * 255),
							static_cast<uint8_t>(finalColor.b * 255)
						);
					}
				}
			}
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
