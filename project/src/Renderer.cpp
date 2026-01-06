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

	m_pTexture = Texture::LoadFromFile("resources/vehicle_diffuse.png");


	m_pNormalMap = Texture::LoadFromFile("resources/vehicle_normal.png");
	m_pGlossMap = Texture::LoadFromFile("resources/vehicle_gloss.png");
	m_pSpecularMap = Texture::LoadFromFile("resources/vehicle_specular.png");
	std::vector<Vertex> vehicleVertices;
	std::vector<uint32_t> vehicleIndices;
	bool success = Utils::ParseOBJ("resources/vehicle.obj", vehicleVertices, vehicleIndices);
	if (!success) SDL_Log("Failed to load vehicle.obj");

	m_pMesh = new Mesh(); // allocate
	m_pMesh->vertices = vehicleVertices;
	m_pMesh->indices = vehicleIndices;
	m_pMesh->primitiveTopology = PrimitiveTopology::TriangleList;
	m_pMesh->vertices_out.resize(vehicleVertices.size());

	//Initialize Camera
	m_Camera.Initialize(45.f, { .0f,.5f,-64.f }, m_Width, m_Height);
}

Renderer::~Renderer()
{
	delete[] m_pDepthBufferPixels;
	delete m_pTexture;
	m_pTexture = nullptr;
	delete m_pMesh;
	m_pMesh = nullptr;
}

void Renderer::Update(Timer* pTimer)
{
	m_Camera.Update(pTimer);
	float deltaTime{ pTimer->GetElapsed() };
	m_RotationAngle += m_ToggleRotation ? 1.0f * deltaTime : 0.f * deltaTime; // rotate mesh or not 

}

void Renderer::Render()
{


	std::vector<float> depthBuffer;
	depthBuffer.resize(m_Width * m_Height);
	VertexTransformationFunction(m_pMesh->vertices, m_pMesh->vertices_out); 

	std::vector<Triangle> triangles = Utils::TriangleTopology(*m_pMesh); 
	for (size_t i = 0; i < m_Width * m_Height; i++) m_pDepthBufferPixels[i] = FLT_MAX; // depth setup




	//@START
	//Lock BackBuffer
	SDL_LockSurface(m_pBackBuffer);
	uint32_t clearColor = SDL_MapRGB(m_pBackBuffer->format, 100, 100, 100);
	SDL_FillRect(m_pBackBuffer, nullptr, clearColor);

	for (const auto& tri : triangles)
	{
		if (!Utils::FrustumCulling(tri , m_Width, m_Height))
			continue; // skip fully outside triangles
		Vector2 v0 = { tri.v0.position.x, tri.v0.position.y };
		Vector2 v1 = { tri.v1.position.x, tri.v1.position.y };
		Vector2 v2 = { tri.v2.position.x, tri.v2.position.y };

		float area = Vector2::Cross(v1 - v0, v2 - v0);
		if (area == 0.f) continue; // degenerate triangle

		float invArea = 1.f / area; //setup so its not for every pixel
		int minX = static_cast<int>(std::floor(std::min({ v0.x, v1.x, v2.x })));
		int maxX = static_cast<int>(std::ceil(std::max({ v0.x, v1.x, v2.x })));
		int minY = static_cast<int>(std::floor(std::min({ v0.y, v1.y, v2.y })));
		int maxY = static_cast<int>(std::ceil(std::max({ v0.y, v1.y, v2.y })));

		// Clamp to viewport
		minX = std::max(minX, 0);
		maxX = std::min(maxX, m_Width - 1);
		minY = std::max(minY, 0);
		maxY = std::min(maxY, m_Height - 1);

		for (int px = minX; px <= maxX; ++px)
		{
			for (int py = minY; py <= maxY; ++py)
			{
				Vector2 pixelCenter{ float(px) + 0.5f, float(py) + 0.5f };

				// barycentric weights
				float w0 = Vector2::Cross(v1 - pixelCenter, v2 - pixelCenter) * invArea;
				float w1 = Vector2::Cross(v2 - pixelCenter, v0 - pixelCenter) * invArea;
				float w2 = 1.f - w0 - w1;

				if (w0 < 0 || w1 < 0 || w2 < 0) continue; // outside triangle

				//variables that are necessary for every pixel
				int idx = px + py * m_Width;
				float pixelDepth = m_pDepthBufferPixels[idx];
				ColorRGB Combined{ 0.f, 0.f, 0.f };
				Vertex_Out vertexTri;

				Utils::BarycentricAndDepthAndUvAndNormals(pixelCenter, tri, w0, w1, w2, pixelDepth, vertexTri);
				///call out one function to calculate depth, uvs & normals


				if (pixelDepth < m_pDepthBufferPixels[idx])
				{
					//check if m_pTexture isnt a nullptr, if not then get the color from its UV
					if (m_pTexture)	vertexTri.color = m_pTexture->Sample(vertexTri.uv);

					m_pDepthBufferPixels[idx] = pixelDepth;



					if (m_ToggleNormal) // toggle normal
					{
						Vector3 interpNormal = (tri.v0.normal * w0 + tri.v1.normal * w1 + tri.v2.normal * w2).Normalized();
						Vector3 interpTangent = (tri.v0.tangent * w0 + tri.v1.tangent * w1 + tri.v2.tangent * w2).Normalized();
						Vector3 interpBinormal = Vector3::Cross(interpNormal, interpTangent).Normalized();
						const ColorRGB normalRGB = m_pNormalMap->Sample(vertexTri.uv);
						Vector3 normal = { normalRGB.r, normalRGB.g, normalRGB.b };
						normal = 2.f * normal - Vector3{ 1.f, 1.f, 1.f };

						Matrix tangentSpaceAxis(interpTangent, interpBinormal, interpNormal, Vector3::Zero);
						normal = tangentSpaceAxis.TransformVector(normal); // now in world space

						interpNormal = normal; // final normal to use for shading
						vertexTri.normal = normal;


					}
					else
					{
						
						vertexTri.normal = vertexTri.normal;
					}

					float ks = m_pSpecularMap->Sample(vertexTri.uv).r;
					float gloss = m_pGlossMap->Sample(vertexTri.uv).r ;

					constexpr float shininess = 25.f;
					gloss = shininess * gloss;

					float observedArea{ Utils::ObservedArea(vertexTri) };
					const auto lightColors{ colors::White };
					ColorRGB specular = Utils::Phong(ks, gloss, vertexTri);
					ColorRGB diffuse = Utils::pixelShading(vertexTri) * observedArea;

					const ColorRGB ambient { .25f, .25f, .25f };

					switch (m_CurrentLightingMode)
					{
					case Renderer::LightingMode::ObservedArea:
						Combined = {observedArea, observedArea, observedArea};
						break;
					case Renderer::LightingMode::Diffuse:
						Combined = diffuse;
						break;
					case Renderer::LightingMode::Specular:
						Combined = lightColors * specular * observedArea;
						break;
					case Renderer::LightingMode::Combined:
						Combined = (diffuse + specular + ambient) * observedArea;
						break;
					}
					
					if (m_toggleDepth)
					{
						Combined.MaxToOne();
						m_pBackBufferPixels[idx] = SDL_MapRGB(
							m_pBackBuffer->format,
							static_cast<uint8_t>(Combined.r * 255),
							static_cast<uint8_t>(Combined.g * 255),
							static_cast<uint8_t>(Combined.b * 255)
						);
					}
					else
					{


						float remapped = Utils::Remap(m_pDepthBufferPixels[idx]);


						// Make grayscale color
						ColorRGB gray = ColorRGB{ remapped, remapped, remapped };
						gray.MaxToOne();
						m_pBackBufferPixels[idx] = SDL_MapRGB(
							m_pBackBuffer->format,
							static_cast<uint8_t>(gray.r * 255),
							static_cast<uint8_t>(gray.g * 255),
							static_cast<uint8_t>(gray.b * 255)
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

	//rotate matrix
	Matrix rotation = Matrix::CreateRotationY(m_RotationAngle);
	Matrix worldMatrix = rotation; // rotates the mesh
	Matrix WorldViewProjectionMatrix = worldMatrix * m_Camera.viewMatrix * m_Camera.projectionMatrix; 

	for (size_t i{ 0 }; i < vertices_in.size(); i++)
	{

		// Transform the vertex position from model space to world space
		Vector4 worldPos = worldMatrix.TransformPoint(Vector4{ vertices_in[i].position.x,
													   vertices_in[i].position.y,
													   vertices_in[i].position.z,
													   1.0f });

		// Transform the vertex to clip space (world -> view -> projection)
		Vector4 clipPos = WorldViewProjectionMatrix.TransformPoint(Vector4{ vertices_in[i].position.x, vertices_in[i].position.y,
																			vertices_in[i].position.z, 1.0f });



		// Convert clip space to NDC
		Vector4 ndcPos;
		ndcPos.x = clipPos.x / clipPos.w;
		ndcPos.y = clipPos.y / clipPos.w;
		ndcPos.z = clipPos.z / clipPos.w;
		ndcPos.w = clipPos.w;



		//store everything
		vertices_out[i].position = ndcPos;
		vertices_out[i].clipPosition = clipPos;
		vertices_out[i].position.x = ((ndcPos.x + 1.f) / 2) * m_Width;
		vertices_out[i].position.y = ((1.f - ndcPos.y) / 2) * m_Height;
		vertices_out[i].position.z = clipPos.z;
		vertices_out[i].position.w = clipPos.w;
		vertices_out[i].color = vertices_in[i].color;
		vertices_out[i].uv = vertices_in[i].uv;
		Vector3 worldPos3{ worldPos.x, worldPos.y, worldPos.z };
		vertices_out[i].viewDirection = (worldPos3 - m_Camera.origin);
		vertices_out[i].normal = worldMatrix.TransformVector(vertices_in[i].normal);
		vertices_out[i].tangent = worldMatrix.TransformVector(vertices_in[i].tangent);
		vertices_out[i].binormal = Vector3::Cross(vertices_out[i].normal, vertices_out[i].tangent);
		float ndcZ = clipPos.z / clipPos.w;    // -1 .. 1 in NDC (standard)
		float depth = (ndcZ + 1.f) / 2.f;     // map to 0 .. 1
		vertices_out[i].position.z = depth;    // use this for depth & culling

	}
}

bool Renderer::SaveBufferToImage() const
{
	return SDL_SaveBMP(m_pBackBuffer, "Rasterizer_ColorBuffer.bmp");
}