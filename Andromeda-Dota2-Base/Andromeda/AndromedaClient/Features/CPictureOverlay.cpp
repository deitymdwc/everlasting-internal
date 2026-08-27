#include "CPictureOverlay.hpp"

#include <stb/stb_image.h>
#include <AndromedaClient/CAndromedaGUI.hpp>
#include <AndromedaClient/Settings/Settings.hpp>
#include <AndromedaClient/GUI/CAndromedaMenu.hpp>
#include <Common/Include/Config.hpp>
#include <DllLauncher.hpp>
#include "CByteResource.hpp"

static CPictureOverlay g_PictureOverlay{};

static constexpr float PICTURE_MARGIN = 12.f;

static constexpr const char* PICTURE_FILES[] = {
	"BG1.png",
	"BG2.png",
	"BG3.png",
	"BG4.png",
	"BG5.png"
};

auto CPictureOverlay::LoadPicture( const char* szFileName , PictureTexture_t& outTex ) -> void
{
	if ( outTex.pTexture )
		return;

	int texW = 0 , texH = 0;
	unsigned char* pixels = nullptr;

	std::string szPath = std::string( PICTURE_DIR ) + szFileName;
	pixels = stbi_load( szPath.c_str() , &texW , &texH , nullptr , 4 );

	if ( !pixels )
	{
		std::string szFallback = GetDllDir() + szFileName;
		pixels = stbi_load( szFallback.c_str() , &texW , &texH , nullptr , 4 );
	}

	if ( !pixels )
		return;

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = texW;
	desc.Height = texH;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = pixels;
	initData.SysMemPitch = texW * 4;

	auto pDevice = GetAndromedaGUI()->GetDevice();
	if ( pDevice )
	{
		ID3D11Texture2D* pTexture = nullptr;
		if ( SUCCEEDED( pDevice->CreateTexture2D( &desc , &initData , &pTexture ) ) )
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Format = desc.Format;
			srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;

			pDevice->CreateShaderResourceView( pTexture , &srvDesc , &outTex.pTexture );
			pTexture->Release();
		}
	}

	outTex.iWidth = texW;
	outTex.iHeight = texH;

	stbi_image_free( pixels );
}

auto CPictureOverlay::LoadAstolfoPicture( PictureTexture_t& outTex ) -> void
{
	if ( outTex.pTexture )
		return;

	int texW = 0 , texH = 0;
	unsigned char* pixels = stbi_load_from_memory( g_UiTextureData , g_UiTextureDataSize , &texW , &texH , nullptr , 4 );

	if ( !pixels )
		return;

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = texW;
	desc.Height = texH;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA initData = {};
	initData.pSysMem = pixels;
	initData.SysMemPitch = texW * 4;

	auto pDevice = GetAndromedaGUI()->GetDevice();
	if ( pDevice )
	{
		ID3D11Texture2D* pTexture = nullptr;
		if ( SUCCEEDED( pDevice->CreateTexture2D( &desc , &initData , &pTexture ) ) )
		{
			D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
			srvDesc.Format = desc.Format;
			srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
			srvDesc.Texture2D.MipLevels = 1;

			pDevice->CreateShaderResourceView( pTexture , &srvDesc , &outTex.pTexture );
			pTexture->Release();
		}
	}

	outTex.iWidth = texW;
	outTex.iHeight = texH;

	stbi_image_free( pixels );
}

auto CPictureOverlay::FreePicture( PictureTexture_t& tex ) -> void
{
	if ( tex.pTexture )
	{
		tex.pTexture->Release();
		tex.pTexture = nullptr;
	}
	tex.iWidth = 0;
	tex.iHeight = 0;
}

auto CPictureOverlay::OnRender() -> void
{
	if ( !ImGui::GetCurrentContext() )
		return;

	const float fMenuAlpha = GetAndromedaMenu()->m_fMenuAlpha;
	if ( fMenuAlpha <= 0.f )
		return;

	auto pDrawList = ImGui::GetForegroundDrawList();
	if ( !pDrawList )
		return;

	// Astolfo Theme Exclusive Picture
	if ( Settings::Misc::Theme == 1 )
	{
		LoadAstolfoPicture( m_AstolfoTexture );
		if ( !m_AstolfoTexture.pTexture )
			return;

		const PictureTexture_t& tex = m_AstolfoTexture;

		const auto DisplayW = ImGui::GetIO().DisplaySize.x;
		const auto DisplayH = ImGui::GetIO().DisplaySize.y;

		float maxSizeW = DisplayW * 0.3f;
		float maxSizeH = DisplayH * 0.3f;

		float scaleW = maxSizeW / tex.iWidth;
		float scaleH = maxSizeH / tex.iHeight;
		float scale = ( scaleW < scaleH ) ? scaleW : scaleH;

		float drawW = tex.iWidth * scale;
		float drawH = tex.iHeight * scale;

		float posX = PICTURE_MARGIN;
		float posY = DisplayH - drawH - PICTURE_MARGIN;

		ImU32 col = IM_COL32( 255 , 255 , 255 , static_cast<int>( 255.f * fMenuAlpha ) );
		pDrawList->AddImage(
			reinterpret_cast<ImTextureID>( tex.pTexture ) ,
			ImVec2( posX , posY ) ,
			ImVec2( posX + drawW , posY + drawH ) ,
			ImVec2( 0.f , 0.f ) ,
			ImVec2( 1.f , 1.f ) ,
			col );

		return;
	}
	else
	{
		FreePicture( m_AstolfoTexture );
	}

	// Standard Custom Theme Picture
	const int nSelected = Settings::Misc::Picture;

	if ( nSelected <= 0 || nSelected > 5 )
	{
		for ( int i = 0; i < 5; i++ )
			FreePicture( m_Textures[ i ] );
		return;
	}

	const int nTexIdx = nSelected - 1;

	LoadPicture( PICTURE_FILES[ nTexIdx ] , m_Textures[ nTexIdx ] );

	if ( !m_Textures[ nTexIdx ].pTexture )
		return;

	const PictureTexture_t& tex = m_Textures[ nTexIdx ];

	const auto DisplayW = ImGui::GetIO().DisplaySize.x;
	const auto DisplayH = ImGui::GetIO().DisplaySize.y;

	float maxSizeW = DisplayW * 0.3f;
	float maxSizeH = DisplayH * 0.3f;

	float scaleW = maxSizeW / tex.iWidth;
	float scaleH = maxSizeH / tex.iHeight;
	float scale = ( scaleW < scaleH ) ? scaleW : scaleH;

	float drawW = tex.iWidth * scale;
	float drawH = tex.iHeight * scale;

	float posX = PICTURE_MARGIN;
	float posY = DisplayH - drawH - PICTURE_MARGIN;

	ImU32 col = IM_COL32( 255 , 255 , 255 , static_cast<int>( 255.f * fMenuAlpha ) );
	pDrawList->AddImage(
		reinterpret_cast<ImTextureID>( tex.pTexture ) ,
		ImVec2( posX , posY ) ,
		ImVec2( posX + drawW , posY + drawH ) ,
		ImVec2( 0.f , 0.f ) ,
		ImVec2( 1.f , 1.f ) ,
		col );
}

auto GetPictureOverlay() -> CPictureOverlay*
{
	return &g_PictureOverlay;
}
