#pragma once
#include <cassert>
#include <fstream>
#include "Maths.h"
#include "DataTypes.h"

//#define DISABLE_OBJ

namespace dae
{
	namespace Utils
	{
		//Just parses vertices and indices
#pragma region TriangleMesh HitTest

		bool HitTest_Triangle(const Vector2& pixelPosition, const Vector2& v0, const Vector2& v1, const Vector2& v2)
		{
			Vector2 e0 = v1 - v0;
			Vector2 e1 = v2 - v1;
			Vector2 e2 = v0 - v2;

			Vector2 p0{ pixelPosition - v0 };
			Vector2 p1{ pixelPosition - v1 };
			Vector2 p2{ pixelPosition - v2 };

			float cross0 = Vector2::Cross(e0, p0);
			float cross1 = Vector2::Cross(e1, p1);
			float cross2 = Vector2::Cross(e2, p2);

			float w0 = cross0 / 2;
			float w1 = cross1 / 2;
			float w2 = cross2 / 2;


			bool inside = (cross0 >= 0.f && cross1 >= 0.f && cross2 >= 0.f) ||
				(cross0 <= 0.f && cross1 <= 0.f && cross2 <= 0.f);

			return inside;
		}

		bool HitTest_Triangle(const Vector2& pixelPosition, const std::vector<Vertex>& verts)
		{
			for (size_t i = 0; i < verts.size(); i += 3)
			{
				const Vector2 v0{ verts[i].position.x,     verts[i].position.y };
				const Vector2 v1{ verts[i + 1].position.x, verts[i + 1].position.y };
				const Vector2 v2{ verts[i + 2].position.x, verts[i + 2].position.y };

				if (HitTest_Triangle(pixelPosition, v0, v1, v2)) return true;
			}
			return false;
		};

		bool HitTest_Triangle(const Vector2& pixelPosition, const Triangle& tri)
		{

			const Vector2 v0{ tri.v0.position.x , tri.v0.position.y };
			const Vector2 v1{ tri.v1.position.x , tri.v1.position.y };
			const Vector2 v2{ tri.v2.position.x , tri.v2.position.y };
			if (HitTest_Triangle(pixelPosition, v0, v1, v2))
				return true;

			return false;
		}

		Vector2 InterpolateUV(const Vector2& pixel, const Triangle& tri)
		{
			const Vector2 v0{ tri.v0.position.x , tri.v0.position.y };
			const Vector2 v1{ tri.v1.position.x , tri.v1.position.y };
			const Vector2 v2{ tri.v2.position.x , tri.v2.position.y };

			float area = Vector2::Cross(v1 - v0, v2 - v0);
			float w0 = Vector2::Cross(v1 - pixel, v2 - pixel) / area;
			float w1 = Vector2::Cross(v2 - pixel, v0 - pixel) / area;
			float w2 = Vector2::Cross(v0 - pixel, v1 - pixel) / area;



			float invZ0{ 1.f / tri.v0.position.z };
			float invZ1{ 1.f / tri.v1.position.z };
			float invZ2{ 1.f / tri.v2.position.z };



			Vector2 uv00{ tri.v0.uv * invZ0 };
			Vector2 uv01{ tri.v1.uv * invZ1 };
			Vector2 uv02{ tri.v2.uv * invZ2 };

			Vector2 uvInterp = uv00 * w0 + uv01 * w1 + uv02 * w2;
			float invZInterp =
				invZ0 * w0 +
				invZ1 * w1 +
				invZ2 * w2;


			Vector2 finalUV = uvInterp / invZInterp;



			return finalUV;
		}


		void BarycentricAndDepthAndUvAndNormals(const Vector2& pixel, const Triangle& tri, const float& w0, const float& w1, const float& w2, ColorRGB& outColor, float& outZDepth, Vector2& outUV, Vertex_Out& outNormal)
		{

			const Vector2 v0{ tri.v0.position.x , tri.v0.position.y };
			const Vector2 v1{ tri.v1.position.x , tri.v1.position.y };
			const Vector2 v2{ tri.v2.position.x , tri.v2.position.y };

			if (w0 >= 0.f && w1 >= 0.f && w2 >= 0.f)
			{
				//color
				outColor = tri.v0.color * w0 +
					tri.v1.color * w1 +
					tri.v2.color * w2;


				//uv

				float invW0 = 1.f / tri.v0.position.w;
				float invW1 = 1.f / tri.v1.position.w;
				float invW2 = 1.f / tri.v2.position.w;


				float invWInterp =
					invW0 * w0 +
					invW1 * w1 +
					invW2 * w2;

				Vector2 uvInterp{ tri.v0.uv * (invW0 * w0) + tri.v1.uv * (invW1 * w1) + tri.v2.uv * (invW2 * w2) };


				outUV = uvInterp / invWInterp;

				outUV.x = std::clamp(outUV.x, 0.f, 1.f);
				outUV.y = std::clamp(outUV.y, 0.f, 1.f);

				//deptj
				float zOverW0 = tri.v0.position.z / tri.v0.position.w;
				float zOverW1 = tri.v1.position.z / tri.v1.position.w;
				float zOverW2 = tri.v2.position.z / tri.v2.position.w;
				outZDepth = w0 * zOverW0 + w1 * zOverW1 + w2 * zOverW2;


				outNormal.normal = (tri.v0.normal * w0 + tri.v1.normal * w1 + tri.v2.normal * w2).Normalized();
				outNormal.color = tri.v0.color * w0 + tri.v1.color * w1 + tri.v2.color * w2;
				outNormal.uv = tri.v0.uv * w0 + tri.v1.uv * w1 + tri.v2.uv * w2;
				outNormal.position = tri.v0.position * w0 + tri.v1.position * w1 + tri.v2.position * w2;

				return; // stop here
			}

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
						std::swap(i1, i2);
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

		bool FrustumCulling(const Triangle& tri)
		{
			const Vector4& v0 = tri.v0.clipPosition;
			const Vector4& v1 = tri.v1.clipPosition;
			const Vector4& v2 = tri.v2.clipPosition;

			// left/right
			if (v0.x < -v0.w && v1.x < -v1.w && v2.x < -v2.w) return false;
			if (v0.x > v0.w && v1.x > v1.w && v2.x > v2.w) return false;
			// bottom/top
			if (v0.y < -v0.w && v1.y < -v1.w && v2.y < -v2.w) return false;
			if (v0.y > v0.w && v1.y > v1.w && v2.y > v2.w) return false;
			// near/far
			if (v0.z < 0.f && v1.z < 0.f && v2.z < 0.f)  return false;
			if (v0.z > v0.w && v1.z > v1.w && v2.z > v2.w) return false;

			return true;
		}

		static ColorRGB Phong(float ks, float exp, const Vertex_Out& v)
		{

			// l = light direction toward surface
			// v = view direction toward camera
			// n = surface normal (world space)
			Vector3 vDir = v.viewDirection; // toward camera
			const Vector3 lightDir{ .577f, -.577f, .577f }; // normalized light
			const Vector3 n{ v.normal };
			Vector3 reflect{ Vector3::Reflect(-lightDir, n)};
			float angle = std::max(Vector3::Dot(reflect, vDir), 0.f);

			const float  phongReflection{ (ks * powf(angle, exp)) };
			return { phongReflection,phongReflection, phongReflection };
		}

		ColorRGB pixelShading(const Vertex_Out& v)
		{
			const float kd{ 7.f };
			const Vector3 lightDir{ .577f, -.577f, .577f }; 
			Vector3 N = v.normal.Normalized();
			float NdotL = std::max(Vector3::Dot(N, -lightDir), 0.f); // N·L (observed area)

			// Lambert diffuse with texture color included 
			ColorRGB diffuse = v.color * (kd / PI) * NdotL;

			return diffuse;
		}

		float ObservedArea(const Vertex_Out& v)
		{

			const Vector3 lightDir{ .577f, -.577f, .577f }; // normalized light
			Vector3 n = v.normal;
			float NdotL = std::max(Vector3::Dot(n, -lightDir), 0.f);
			return NdotL;
		}

		Vector3 SampleNormal(const Texture* textureMap, const Vector2& uv)
		{
			ColorRGB nMap = textureMap->Sample(uv); // 0-1
			Vector3 n;
			n.x = 2.f * nMap.r - 1.f;
			n.y = 2.f * nMap.g - 1.f;
			n.z = 2.f * nMap.b - 1.f;
			return n;
		}

		ColorRGB GetRadiance(const Light& light)
		{
			// Directional light has constant radiance — no distance falloff
			return light.color * light.intensity;
		}

		float Remap(float value)
		{
			const float min{ 0.985f };
			const float max{ 1.f };
			float t = (value - min) / (max - min);
			return std::clamp(t, min, max);
		}

#pragma endregion
#pragma region NDC to World space
#pragma endregion 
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