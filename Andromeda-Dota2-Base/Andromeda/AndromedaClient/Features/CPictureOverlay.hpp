#pragma once

#include <Common/Common.hpp>
#include <d3d11.h>

class CPictureOverlay final
{
public:
	struct PictureTexture_t
	{
		ID3D11ShaderResourceView* pTexture = nullptr;
		int iWidth = 0;
		int iHeight = 0;
	};

public:
	auto LoadPicture( const char* szFileName , PictureTexture_t& outTex ) -> void;
	auto LoadAstolfoPicture( PictureTexture_t& outTex ) -> void;
	auto FreePicture( PictureTexture_t& tex ) -> void;

public:
	auto OnRender() -> void;

private:
	PictureTexture_t m_Textures[ 5 ]{};
	PictureTexture_t m_AstolfoTexture{};
};

auto GetPictureOverlay() -> CPictureOverlay*;
