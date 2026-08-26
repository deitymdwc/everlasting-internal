#pragma once
#include "../Config.h"
#ifdef COMPILER_MSVC

#include "../Include/Winheaders.h"

#include <map>

#if _MSC_VER >= 1920
    #include <string>
#endif

#pragma warning(push)
#pragma warning(disable : 4091)

#ifdef BLACKBONE_NO_NET

namespace blackbone
{

/// <summary>
/// Stub for the .NET metadata parser.
/// Requires no .NET Framework SDK headers (no cor.h), keeps the original class layout.
/// </summary>
class ImageNET
{
public:
    using mapMethodRVA = std::map<std::pair<std::wstring, std::wstring>, uintptr_t>;

public:
    ImageNET(void) {}
    ~ImageNET(void) {}

    bool Init( const std::wstring& ) { return false; }
    bool Parse( mapMethodRVA* methods = nullptr ) { return false; }

    static std::wstring GetImageRuntimeVer( const wchar_t* ) { return L"n/a"; }

private:
    std::wstring _path;         // Image path
    mapMethodRVA _methods;      // Image methods

    // Kept to match the original layout
    void* _pMetaDisp = nullptr;
    void* _pMetaImport = nullptr;
    void* _pAssemblyImport = nullptr;
};

}

#else

#include "cor.h"
#include <atlbase.h>

namespace blackbone
{

/// <summary>
/// .NET metadata parser
/// </summary>
class ImageNET
{
public:
    using mapMethodRVA = std::map<std::pair<std::wstring, std::wstring>, uintptr_t>;

public:
    BLACKBONE_API ImageNET(void);
    BLACKBONE_API ~ImageNET(void);

    /// <summary>
    /// Initialize COM classes
    /// </summary>
    /// <param name="path">Image file path</param>
    /// <returns>true on success</returns>
    BLACKBONE_API bool Init( const std::wstring& path );

    /// <summary>
    /// Extract methods from image
    /// </summary>
    /// <param name="methods">Found Methods</param>
    /// <returns>true on success</returns>
    BLACKBONE_API bool Parse( mapMethodRVA* methods = nullptr );

    /// <summary>
    /// Get image .NET runtime version
    /// </summary>
    /// <returns>runtime version, "n/a" if nothing found</returns>
    BLACKBONE_API static std::wstring GetImageRuntimeVer( const wchar_t* ImagePath );

private:
    std::wstring _path;         // Image path
    mapMethodRVA _methods;      // Image methods

    // COM helpers
    CComPtr<IMetaDataDispenserEx>    _pMetaDisp;
    CComPtr<IMetaDataImport>         _pMetaImport;
    CComPtr<IMetaDataAssemblyImport> _pAssemblyImport;
};

}

#endif // BLACKBONE_NO_NET

#pragma warning(pop)

#endif
