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

	m_pTexture = Texture::LoadFromFile("resources/tuktuk.png");
	if (!m_pTexture)
	{
		SDL_Log("why the fuck is this not loading mexicans");
	}

	//Initialize Camera
	m_Camera.Initialize(60.f, { .0f,.0f,-10.f }, m_Width, m_Height);
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;
	delete m_pTexture;
	m_pTexture = nullptr;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);
}

void Renderer::Render()
{
	std::vector<Vertex> vehicleVertices;
	std::vector<uint32_t> vehicleIndices;

	bool success = Utils::ParseOBJ("resources/tuktuk.obj", vehicleVertices, vehicleIndices);

	if (!success)
	{
		SDL_Log("Failed to load vehicle.obj");
	}
	Mesh vehicleMesh;
	vehicleMesh.vertices = vehicleVertices;
	vehicleMesh.indices = vehicleIndices;
	vehicleMesh.primitiveTopology = PrimitiveTopology::TriangleList;
	vehicleMesh.vertices_out.resize(vehicleVertices.size()); // output buffer


	std::vector<Mesh> meshes_world
	{
		Mesh
		{
			//{
			//	{.position = {-3,  3, -2}, .uv = {0.f, 0.f} },     // Red
			//	{.position = { 0,  3, -2}, .uv = {0.5f, 0.f} },   // Green
			//	{.position = { 3,  3, -2}, .uv = {1.f, 0.f} },    // Blue

			//	// Middle row
			//	{.position = {-3,  0, -2},.uv = {0.f, 0.5f} },   // Red
			//	{.position = { 0,  0, -2},.uv = {0.5f, 0.5f} },  // Green
			//	{.position = { 3,  0, -2},.uv = {1.f, 0.5f} },   // Blue

			//	// Bottom row
			//	{.position = {-3, -3, -2},.uv = {0.f, 1.f} },    // Red
			//	{.position = { 0, -3, -2},.uv = {0.5f, 1.f} },   // Green
			//	{.position = { 3, -3, -2},.uv = {1.f, 1.f} }     // Blue
			//},
			//{
			//	3,0,4,1,5,2,
			//	2,6,
			//	6,3,7,4,8,5
			//},
			//PrimitiveTopology::TriangleStrip
		}
	};


	meshes_world.push_back(vehicleMesh);
	std::vector<float> depthBuffer;
	depthBuffer.resize(m_Width * m_Height);
	std::vector<Triangle> triangles;
	for (auto& mesh : meshes_world)
	{
		mesh.vertices_out.resize(mesh.vertices.size());

		//change them into spacevertex
		VertexTransformationFunction(mesh.vertices, mesh.vertices_out);

		triangles = Utils::TriangleTopology(mesh);
	}

	for (size_t i = 0; i < m_Width * m_Height; i++) m_pDepthBufferPixels[i] = FLT_MAX;




	//@START
	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);
	uint32_t clearColor = SDL_MapRGB(m_pBackBuffer->format, 100, 100, 100);
	SDL_FillRect(m_pBackBuffer, nullptr, clearColor);

	for (const auto& tri : triangles)
	{
		if (!Utils::FrustumCulling(tri))
			continue; // skip fully outside triangles
		//bounding box variables
		int xMin{ int(std::min({tri.v0.position.x,tri.v1.position.x,tri.v2.position.x})) };
		int xMax{ int(std::max({tri.v0.position.x,tri.v1.position.x,tri.v2.position.x})) };

		int yMin{ int(std::min({tri.v0.position.y,tri.v1.position.y,tri.v2.position.y})) };
		int yMax{ int(std::max({tri.v0.position.y,tri.v1.position.y,tri.v2.position.y})) };

		//clamp it within boundaries 
		xMin = std::max(0, xMin);
		yMin = std::max(0, yMin);

		xMax = std::min(m_Width - 1, xMax);
		yMax = std::min(m_Height - 1, yMax);

		for (int px = xMin; px <= xMax; ++px)
		{
			for (int py = yMin; py <= yMax; ++py)
			{
				Vector2 pixelCenter{ float(px) + 0.5f, float(py) + 0.5f };
				int idx = px + py * m_Width;
				float pixelDepth = m_pDepthBufferPixels[idx];
				ColorRGB finalColor{ 0.f, 0.f, 0.f };
				Vector2 uv;
				if (Utils::HitTest_Triangle(pixelCenter, tri))
				{
					Utils::Barycentric(pixelCenter, tri, finalColor, pixelDepth, uv);

					if (m_pTexture)
					{
						finalColor = m_pTexture->Sample(uv);
					}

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

void Renderer::VertexTransformationFunction(const std::vector<Vertex>& vertices_in, std::vector<Vertex_Out>& vertices_out) const
{
	vertices_out.resize(vertices_in.size());

	Matrix worldMatrix = Matrix::CreateIdentity();
	Matrix WorldViewProjectionMatrix = worldMatrix * m_Camera.viewMatrix * m_Camera.projectionMatrix;

	for (size_t i{ 0 }; i < vertices_in.size(); i++)
	{
		Vector4 clipPos = WorldViewProjectionMatrix.TransformPoint(Vector4{ vertices_in[i].position.x, vertices_in[i].position.y,
																			vertices_in[i].position.z, 1.0f });



		Vector4 ndcPos;


		ndcPos.x = clipPos.x / clipPos.w ;
		ndcPos.y = clipPos.y / clipPos.w;
		ndcPos.z = clipPos.z / clipPos.w;
		ndcPos.w = clipPos.w ;

		vertices_out[i].position = ndcPos;
		vertices_out[i].clipPosition = clipPos;

		//NDC to Screenspace
		vertices_out[i].position.x = ((ndcPos.x + 1.f) / 2) * m_Width;
		vertices_out[i].position.y = ((1.f - ndcPos.y) / 2) * m_Height;
		vertices_out[i].position.z = clipPos.z;
		vertices_out[i].position.w = clipPos.w;

		vertices_out[i].color = vertices_in[i].color;
		vertices_out[i].uv = vertices_in[i].uv;
		vertices_out[i].normal = vertices_in[i].normal;
		vertices_out[i].tangent = vertices_in[i].tangent;
		vertices_out[i].viewDirection = vertices_in[i].viewDirection;


	}
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}