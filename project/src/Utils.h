#pragma once
#include <cassert>
#include <fstream>
#include "Maths.h"
#include "DataTypes.h"

#define DISABLE_OBJ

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

			float cross0 =Vector2::Cross(e0, p0);
			float cross1 = Vector2::Cross(e1 , p1);
			float cross2 = Vector2::Cross(e2,p2);

			float w0 = cross0 / 2 ;
			float w1 = cross1 / 2 ;
			float w2 = cross2 / 2 ;



			bool inside = (cross0 >= 0.f && cross1 >= 0.f && cross2 >= 0.f) ||
				(cross0 <= 0.f && cross1 <= 0.f && cross2 <= 0.f);

			return inside;
		}

		bool HitTest_Triangle(const Vector2& pixelPosition , const std::vector<Vertex>& verts)
		{
			for (size_t i = 0; i < verts.size(); i += 3)
			{
				const Vector2 v0{ verts[i].position.x,     verts[i].position.y };
				const Vector2 v1{ verts[i + 1].position.x, verts[i + 1].position.y };
				const Vector2 v2{ verts[i + 2].position.x, verts[i + 2].position.y };

				if(HitTest_Triangle(pixelPosition, v0, v1, v2)) return true;
			}
			return false;
		};

		bool HitTest_Triangle(const Vector2& pixelPosition, const std::vector<Triangle>& triangles)
		{
			for (const Triangle& tri : triangles)
			{
				const Vector2 v0{ tri.v0.position.x , tri.v0.position.y };
				const Vector2 v1{ tri.v1.position.x , tri.v1.position.y };
				const Vector2 v2{ tri.v2.position.x , tri.v2.position.y };
				if (HitTest_Triangle(pixelPosition, v0, v1, v2))
					return true;
			}
			return false;
		}

		void Barycentric(const Vector2& pixel, const std::vector<Vertex>& verts, ColorRGB& outColor, float& outZDepth )
		{
			for (size_t i = 0; i < verts.size(); i += 3)
			{
				const Vector2 v0{ verts[i].position.x, verts[i].position.y };
				const Vector2 v1{ verts[i + 1].position.x, verts[i + 1].position.y };
				const Vector2 v2{ verts[i + 2].position.x, verts[i + 2].position.y };

				float area = Vector2::Cross(v1 - v0, v2 - v0);
				float w0 = Vector2::Cross(v1 - pixel, v2 - pixel) / area;
				float w1 = Vector2::Cross(v2 - pixel, v0 - pixel) / area;
				float w2 = Vector2::Cross(v0 - pixel, v1 - pixel) / area;

				if (w0 >= 0.f && w1 >= 0.f && w2 >= 0.f)
				{
					//color
					outColor = verts[i].color * w0 +
					verts[i + 1].color * w1 +
					verts[i + 2].color * w2;


					//depth

					outZDepth = verts[i].position.z * w0 +
						verts[i + 1].position.z * w1 +
						verts[i + 2].position.z * w2;
					return; // stop here
				}
			}
		};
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

				if(flipAxisAndWinding)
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