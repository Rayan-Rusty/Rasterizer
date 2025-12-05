#include "Texture.h"
#include "Vector2.h"
#include <SDL_image.h>
#include <algorithm>

namespace dae
{
	Texture::Texture(SDL_Surface* pSurface) :
		m_pSurface{ pSurface },
		m_pSurfacePixels{ (uint32_t*)pSurface->pixels }
	{}

	Texture::~Texture()
	{
		if (m_pSurface)
		{
			SDL_FreeSurface(m_pSurface);
			m_pSurface = nullptr;
		}
	}

	Texture* Texture::LoadFromFile(const std::string& path)
	{
		//TODO
		//Load SDL_Surface using IMG_LOAD
		//Create & Return a new Texture Object (using SDL_Surface)

		SDL_Surface* pSurface =  IMG_Load(path.c_str());	
		if (!pSurface) {
			SDL_Log("Failed to load texture: %s", IMG_GetError());
			return nullptr;
		}
		else
		{
			SDL_Log("this works");
		}
		SDL_Surface* formattedSurface = SDL_ConvertSurfaceFormat(pSurface, SDL_PIXELFORMAT_RGBA32, 0); //followed an explanation online where in they reccomended SDL_PIXELFORMAT_RGBA32
		SDL_FreeSurface(pSurface);

		if (!formattedSurface)
		{
			SDL_Log("failed to convert surface format: %s", SDL_GetError());
			return nullptr;
		}

		return new Texture(formattedSurface);
	}

	ColorRGB Texture::Sample(const Vector2& uv) const
	{
		//TODO
		//Sample the correct texel for the given uv
		if (!m_pSurface || !m_pSurfacePixels) return {};

		float u = std::clamp(uv.x  , 0.f , 1.f);
		float v = std::clamp(uv.y  , 0.f , 1.f);


		int px = static_cast<int> (u * (m_pSurface->w - 1));
		int py = static_cast<int> (v * (m_pSurface->h - 1));
		
		int index = px + py * m_pSurface->w;
		if (index < 0 || index >= m_pSurface->w * m_pSurface->h)
			return {};
		// Get the pixel value
		Uint32 pixel = m_pSurfacePixels[index];

		// Extract R, G, B using SDL_GetRGB
		Uint8 r, g, b;
		SDL_GetRGB(pixel, m_pSurface->format, &r, &g, &b);

		// Convert to [0,1] range for further calculations
		return ColorRGB{ r / 255.f, g / 255.f, b / 255.f };

	}
}