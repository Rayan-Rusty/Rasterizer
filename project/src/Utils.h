#pragma once
#include <cassert>
#include <fstream>
#include "Maths.h"
#include "DataTypes.h"
#include <algorithm>
#include <iostream>
//#define DISABLE_OBJ

namespace dae
{
	namespace Utils
	{
		//Just parses vertices and indices



		void BarycentricAndDepthAndUvAndNormals(const Vector2& pixel, const Triangle& tri, const float& w0, const float& w1, const float& w2,float& outZDepth, Vertex_Out& vertexOut)
		{

			const Vector2 v0{ tri.v0.position.x , tri.v0.position.y };
			const Vector2 v1{ tri.v1.position.x , tri.v1.position.y };
			const Vector2 v2{ tri.v2.position.x , tri.v2.position.y };


			//depth
			float w0OverW = w0 / tri.v0.position.w;
			float w1OverW = w1 / tri.v1.position.w;
			float w2OverW = w2 / tri.v2.position.w;
			float sumDepth = w0OverW + w1OverW + w2OverW;

			outZDepth = 1.f / (sumDepth); // perspective-correct depth

			Vector3 interpNormal {((tri.v0.normal * w0 + tri.v1.normal * w1 + tri.v2.normal * w2)* outZDepth).Normalized()};
			Vector3 interpTangent{ (tri.v0.tangent * w0 + tri.v1.tangent * w1 + tri.v2.tangent * w2).Normalized() };
			Vector3 interpBinormal {Vector3::Cross(interpNormal, interpTangent).Normalized()};
			Vector2 interpUV{ (tri.v0.uv * w0 + tri.v1.uv * w1 + tri.v2.uv * w2) * outZDepth};
			Vector3 interpViewDir{ ((tri.v0.viewDirection * w0 + tri.v1.viewDirection * w1 + tri.v2.viewDirection * w2)).Normalized() };
			ColorRGB interpColor{ tri.v0.color * w0 + tri.v1.color * w1 + tri.v2.color * w2 };
			vertexOut.normal = ((tri.v0.normal * w0OverW + tri.v1.normal * w1OverW + tri.v2.normal * w2OverW) * outZDepth).Normalized();
			vertexOut.binormal = interpBinormal;
			vertexOut.uv = (tri.v0.uv * w0OverW + tri.v1.uv * w1OverW + tri.v2.uv * w2OverW) * outZDepth;
			vertexOut.uv.x = std::clamp(vertexOut.uv.x, 0.f, 1.f);
			vertexOut.uv.y = std::clamp(vertexOut.uv.y, 0.f, 1.f);
			vertexOut.viewDirection = ((tri.v0.viewDirection * w0OverW + tri.v1.viewDirection * w1OverW + tri.v2.viewDirection * w2OverW) * outZDepth).Normalized();
			vertexOut.color = interpColor;

			return; // stop here

		};



		std::vector<Triangle> TriangleTopology(const Mesh& mesh)
		{
			std::vector<Triangle> triangles;

			if (mesh.primitiveTopology == PrimitiveTopology::TriangleStrip)
			{
				for (int i = 2; i < mesh.indices.size(); i++)
				{
					uint32_t i0{ mesh.indices[i - 2] };
					uint32_t i1{ mesh.indices[i - 1] };
					uint32_t i2{ mesh.indices[i] };

					int triIndex{ i - 2 };

					if (i % 2 != 0)
					{
						std::swap(i1, i2); //swapping like said on the powerpoint
					}

					Triangle tri{ mesh.vertices_out[i0] ,mesh.vertices_out[i1] , mesh.vertices_out[i2] };
					triangles.push_back(tri);
				}
			}

			if (mesh.primitiveTopology == PrimitiveTopology::TriangleList)
			{
				for (size_t i = 0; i < mesh.indices.size(); i += 3)
				{
					uint32_t i0 = mesh.indices[i];
					uint32_t i1 = mesh.indices[i + 1];
					uint32_t i2 = mesh.indices[i + 2];

					Triangle tri;
					tri.v0 = mesh.vertices_out[i0];
					tri.v1 = mesh.vertices_out[i1];
					tri.v2 = mesh.vertices_out[i2];

					triangles.push_back(tri);
				}

			}

			return triangles;

		}

		bool FrustumCulling(const Triangle& tri, int width, int height)
		{
			auto out_of_screen = [width, height](const Vector4& v) -> bool
				{
					return v.x < 0.f || v.x >= static_cast<float>(width) ||
						v.y < 0.f || v.y >= static_cast<float>(height) ||
						v.z < 0.f || v.z > 1.f;  // depth 0..1 after perspective divide
				};

			if (out_of_screen(tri.v0.position) ||
				out_of_screen(tri.v1.position) ||
				out_of_screen(tri.v2.position))
				return false;

			return true;
		}

		static ColorRGB Phong(float ks, float exp, const Vertex_Out& v)
		{

			// l = light direction toward surface
			// v = view direction toward camera
			// n = surface normal (world space)
			const Vector3 lightDir{ .577f, -.577f, .577f }; // normalized light
			Vector3 vDir = v.viewDirection.Normalized(); // normalize view direction
			Vector3 n = v.normal.Normalized();  
			const auto lightColors{ colors::White };
			

			// normalize normal
			Vector3 reflect = Vector3::Reflect(-lightDir, n).Normalized(); // normalize reflection
			float angle = std::max(Vector3::Dot(reflect, vDir), 0.f);
			const float phongReflection{ (ks * powf(angle, exp))  };

			return { phongReflection ,phongReflection , phongReflection };
		}

		ColorRGB pixelShading(const Vertex_Out& v)
		{
			const float kd{ 7.f };
			const Vector3 lightDir{ .577f, -.577f, .577f }; 
			Vector3 N = v.normal.Normalized();
			float NdotL = std::max(Vector3::Dot(N, -lightDir), 0.f); // N x L (observed area)

			// Lambert diffuse with texture color included 
			ColorRGB diffuse = v.color * (kd / PI) * NdotL;

			return diffuse;
		}

		float ObservedArea(const Vertex_Out& v)
		{

			const Vector3 lightDir{ .577f, -.577f, .577f }; // normalized light
			Vector3 n = v.normal;
			float NdotL = std::max(Vector3::Dot(n, -lightDir), 0.f); // returns observed area
			return NdotL;
		}

		Vector3 SampleNormal(const Texture* textureMap, const Vector2& uv)
		{
			ColorRGB nMap = textureMap->Sample(uv); // 0-1
			Vector3 n;
			n.x = 2.f * nMap.r - 1.f;
			n.y = 2.f * nMap.g - 1.f;
			n.z = 2.f * nMap.b - 1.f;
			return n; //normalmaps
		}

		ColorRGB GetRadiance(const Light& light)
		{
			// Directional light has constant radiance 
			return light.color * light.intensity;
		}

		float Remap(float value)
		{
			return std::clamp(value, 0.f, 1.f);
		}
#pragma warning(push)
#pragma warning(disable : 4505) //Warning unreferenced local function
		static bool ParseOBJ(const std::string& filename, std::vector<Vertex>& vertices, std::vector<uint32_t>& indices, bool flipAxisAndWinding = true)
		{
#ifdef DISABLE_OBJ

			//TODO: Enable the code below after uncommenting all the vertex attributes of DataTypes::Vertex
			// >> Comment/Remove '#define DISABLE_OBJ'
			assert(false && "OBJ PARSER not enabled! Check the comments in Utils::ParseOBJ");

#else

			std::ifstream file(filename);
			if (!file)
				return false;

			std::vector<Vector3> positions{};
			std::vector<Vector3> normals{};
			std::vector<Vector2> UVs{};

			vertices.clear();
			indices.clear();

			std::string sCommand;
			// start a while iteration ending when the end of file is reached (ios::eof)
			while (!file.eof())
			{
				//read the first word of the string, use the >> operator (istream::operator>>) 
				file >> sCommand;
				//use conditional statements to process the different commands	
				if (sCommand == "#")
				{
					// Ignore Comment
				}
				else if (sCommand == "v")
				{
					//Vertex
					float x, y, z;
					file >> x >> y >> z;

					positions.emplace_back(x, y, z);
				}
				else if (sCommand == "vt")
				{
					// Vertex TexCoord
					float u, v;
					file >> u >> v;
					UVs.emplace_back(u, 1 - v);
				}
				else if (sCommand == "vn")
				{
					// Vertex Normal
					float x, y, z;
					file >> x >> y >> z;

					normals.emplace_back(x, y, z);
				}
				else if (sCommand == "f")
				{
					//if a face is read:
					//construct the 3 vertices, add them to the vertex array
					//add three indices to the index array
					//add the material index as attibute to the attribute array
					//
					// Faces or triangles
					Vertex vertex{};
					size_t iPosition, iTexCoord, iNormal;

					uint32_t tempIndices[3];
					for (size_t iFace = 0; iFace < 3; iFace++)
					{
						// OBJ format uses 1-based arrays
						file >> iPosition;
						vertex.position = positions[iPosition - 1];

						if ('/' == file.peek())//is next in buffer ==  '/' ?
						{
							file.ignore();//read and ignore one element ('/')

							if ('/' != file.peek())
							{
								// Optional texture coordinate
								file >> iTexCoord;
								vertex.uv = UVs[iTexCoord - 1];
							}

							if ('/' == file.peek())
							{
								file.ignore();

								// Optional vertex normal
								file >> iNormal;
								vertex.normal = normals[iNormal - 1];
							}
						}

						vertices.push_back(vertex);
						tempIndices[iFace] = uint32_t(vertices.size()) - 1;
						//indices.push_back(uint32_t(vertices.size()) - 1);
					}

					indices.push_back(tempIndices[0]);
					if (flipAxisAndWinding)
					{
						indices.push_back(tempIndices[2]);
						indices.push_back(tempIndices[1]);
					}
					else
					{
						indices.push_back(tempIndices[1]);
						indices.push_back(tempIndices[2]);
					}
				}
				//read till end of line and ignore all remaining chars
				file.ignore(1000, '\n');
			}

			//Cheap Tangent Calculations
			for (uint32_t i = 0; i < indices.size(); i += 3)
			{
				uint32_t index0 = indices[i];
				uint32_t index1 = indices[size_t(i) + 1];
				uint32_t index2 = indices[size_t(i) + 2];

				const Vector3& p0 = vertices[index0].position;
				const Vector3& p1 = vertices[index1].position;
				const Vector3& p2 = vertices[index2].position;
				const Vector2& uv0 = vertices[index0].uv;
				const Vector2& uv1 = vertices[index1].uv;
				const Vector2& uv2 = vertices[index2].uv;

				const Vector3 edge0 = p1 - p0;
				const Vector3 edge1 = p2 - p0;
				const Vector2 diffX = Vector2(uv1.x - uv0.x, uv2.x - uv0.x);
				const Vector2 diffY = Vector2(uv1.y - uv0.y, uv2.y - uv0.y);
				float r = 1.f / Vector2::Cross(diffX, diffY);

				Vector3 tangent = (edge0 * diffY.y - edge1 * diffY.x) * r;
				vertices[index0].tangent += tangent;
				vertices[index1].tangent += tangent;
				vertices[index2].tangent += tangent;
			}

			//Fix the tangents per vertex now because we accumulated
			for (auto& v : vertices)
			{
				v.tangent = Vector3::Reject(v.tangent, v.normal).Normalized();

				if (flipAxisAndWinding)
				{
					v.position.z *= -1.f;
					v.normal.z *= -1.f;
					v.tangent.z *= -1.f;
				}

			}

			return true;
#endif
		}
#pragma warning(pop)
	}
}