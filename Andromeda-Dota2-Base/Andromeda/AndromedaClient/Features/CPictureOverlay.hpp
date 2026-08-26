#pragma once

#include <Common/Common.hpp>
#include <d3d11.h>
#include <ImGui/imgui.h>

class CPictureOverlay final
{
public:
	auto OnRender() -> void;

private:
	struct PictureTexture_t
	{
		ID3D11ShaderResourceView* pTexture = nullptr;
		int iWidth = 0;
		int iHeight = 0;
	};

	auto LoadPicture( const char* szFileName , PictureTexture_t& outTex ) -> void;
	auto FreePicture( PictureTexture_t& tex ) -> void;

	PictureTexture_t m_Textures[ 5 ]{};
};

auto GetPictureOverlay() -> CPictureOverlay*;
