#pragma once

#include "gdal_alg.h"
#include "gdal_priv.h"
#include "gdal_utils_priv.h"
#include "ogrsf_frmts.h"

#include "boost/locale.hpp"

#include <chrono>  //用于计时
#include <filesystem>
#include <locale>

#ifdef _WIN32
/*! 开启崩溃记录 */
// #define HAVE_BREAKPAD
#endif

#ifdef HAVE_BREAKPAD
#if defined(_WIN32)
#include "client/windows/handler/exception_handler.h"
#elif defined(__APPLE__)
#include "client/mac/handler/exception_handler.h"
#else
#include "client/linux/handler/exception_handler.h"
#endif

#if defined(_WIN32)
bool DumpCallback(
    const wchar_t* dump_path, const wchar_t* id, void* context, EXCEPTION_POINTERS* exinfo,
    MDRawAssertionInfo* assertion, bool succeeded);
#elif defined(__APPLE__)
bool DumpCallback(const char* dump_path, const char* id, void* context, bool succeeded);
#else
bool DumpCallback(const google_breakpad::MinidumpDescriptor& descr, void* context, bool succeeded);
#endif
#endif

const double g_dfScale = 110000.0;  // 度转米比例系数

inline std::string ToUtf8(const char* pszLocale)
{
	if (pszLocale == nullptr)
		return std::string();

	char*       pszUtf8 = CPLRecode(pszLocale, CPL_ENC_LOCALE, CPL_ENC_UTF8);
	std::string strUtf8(pszUtf8);
	CPLFree(pszUtf8);
	return strUtf8;
}

inline std::string ToLocale(const char* pszUtf8)
{
	if (pszUtf8 == nullptr)
		return std::string();

	char*       pszLocale = CPLRecode(pszUtf8, CPL_ENC_UTF8, CPL_ENC_LOCALE);
	std::string strLocale(pszLocale);
	CPLFree(pszLocale);
	return strLocale;
}

inline double FormatSpendTimeMin(const std::chrono::steady_clock::time_point& start)
{
	std::chrono::steady_clock::time_point end_time = std::chrono::steady_clock::now();
	std::chrono::duration<double>         fp_ms    = end_time - start;
	return fp_ms.count();
}

#ifdef _WIN32
inline std::wstring s2ws(const std::string& s)
{
	using namespace boost::locale;
	const std::string& system_code_page = util::get_system_locale();
	const std::locale& system_locacle   = generator().generate(system_code_page);
	return conv::to_utf<wchar_t>(s, system_locacle);
}

inline std::filesystem::path GetPath(const std::string& p)
{
	std::string  dir_path = ToLocale(p.c_str());
	std::wstring wdirname = s2ws(dir_path);

	// 使用 std::filesystem 和 std::wstring 来创建目录
	return std::filesystem::path(wdirname);
}
#else
inline std::filesystem::path GetPath(const std::string& p)
{
	return std::filesystem::path(p);
}
#endif

inline std::vector<std::string> FindShpFiles(const std::string& path)
{
	std::vector<std::string> vstrShpFiles;
	try
	{
		using std::filesystem::recursive_directory_iterator;
		const auto& dir_path = GetPath(path);

		for (const auto& file : recursive_directory_iterator(dir_path))
		{
			const auto& file_path = file.path();
			if (file_path.extension() == ".shp")
			{
				const auto& shp_path = file_path.string();
				vstrShpFiles.emplace_back(ToUtf8(shp_path.c_str()));
			}
		}

		return vstrShpFiles;
	}
	catch (const std::exception& e)
	{
		CPLDebug("INFO", "ERROR: %s", e.what());
		return vstrShpFiles;
	}
}

// 查找属性表中有没有字段，没有创建一个
inline void CreateField(OGRLayer* poLayer, const char* pszName, OGRFieldType eType)
{
	OGRFeatureDefn* poFeatureDefn = poLayer->GetLayerDefn();
	if (poFeatureDefn->GetFieldIndex(pszName) < 0)
	{
		OGRFieldDefn* poFieldDefn = new OGRFieldDefn(pszName, eType);
		poFieldDefn->SetWidth(10);
		poFieldDefn->SetPrecision(3);
		poLayer->CreateField(poFieldDefn);
	}
}

/// <summary>
/// 打开矢量数据
/// </summary>
/// <param name="pszFileName">矢量文件路径</param>
/// <param name="bUpdate">是否以更新方式打开</param>
/// <returns></returns>
inline GDALDataset* OpenVectorFile(const char* pszFileName, bool bUpdate = false)
{
	unsigned int nOpenFlag = GDAL_OF_VECTOR | (bUpdate ? GDAL_OF_UPDATE : GDAL_OF_READONLY);
	GDALDataset* poDS      = (GDALDataset*)GDALOpenEx(pszFileName, nOpenFlag, nullptr, nullptr, nullptr);
	return poDS;
}

inline GDALDataset* OpenVectorAndReprojectionFile(const char* pszFileName, const char* pszTempFileName)
{
	GDALDatasetH hSrcDS = GDALOpenEx(pszFileName, GDAL_OF_VECTOR | GDAL_OF_UPDATE, nullptr, nullptr, nullptr);
	if (hSrcDS == nullptr)
		return nullptr;

	OGRLayerH hLayer = OGR_DS_GetLayer(hSrcDS, 0);
	if (hLayer == nullptr)
		return nullptr;

	OGRSpatialReferenceH hSrs = OGR_L_GetSpatialRef(hLayer);
	if (OSRIsGeographic(hSrs))
		return (GDALDataset*)hSrcDS;

	char** paArgv = nullptr;

	paArgv = CSLAddString(paArgv, "-of");
	paArgv = CSLAddString(paArgv, "GPKG");
	paArgv = CSLAddString(paArgv, "-t_srs");
	paArgv = CSLAddString(paArgv, "WGS84");
	paArgv = CSLAddString(paArgv, "-overwrite");
	paArgv = CSLAddString(paArgv, pszTempFileName);  // dst
	paArgv = CSLAddString(paArgv, pszFileName);      // src

	GDALVectorTranslateOptionsForBinary oBinary;
	GDALVectorTranslateOptions*         psOptions = GDALVectorTranslateOptionsNew(paArgv, &oBinary);
	CSLDestroy(paArgv);

	GDALDatasetH hDstDS      = nullptr;
	int          bUsageError = FALSE;
#if GDAL_VERSION_NUM >= 3090000
	GDALDatasetH hOutDS =
	    GDALVectorTranslate(oBinary.osDestDataSource.c_str(), hDstDS, 1, &hSrcDS, psOptions, &bUsageError);
#else
	GDALDatasetH hOutDS = GDALVectorTranslate(oBinary.pszDestDataSource, hDstDS, 1, &hSrcDS, psOptions, &bUsageError);
#endif
	GDALVectorTranslateOptionsFree(psOptions);

	GDALClose(hDstDS);
	GDALClose(hSrcDS);

	if (hOutDS == nullptr)
		return nullptr;

	return (GDALDataset*)hOutDS;
}
