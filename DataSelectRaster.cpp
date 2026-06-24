#include "TrajCommon.h"
#include "TrajHeader.h"

#include "gdal_alg.h"

inline bool endsWithShp(const std::string& str)
{
	// 检查字符串长度是否至少为 4（".shp" 的长度）
	if (str.size() >= 4)
	{
		// 从字符串末尾开始比较最后 4 个字符是否等于 ".shp"
		return str.compare(str.size() - 4, 4, ".shp") == 0;
	}
	return false;
}

struct Density
{
	double  dfDensity = 0.0;
	double  dfPercent = 0.0;
	GIntBig nFID      = -1;
	int     nOffX     = 0;
	int     nOffY     = 0;
	int     nWidth    = 0;
	int     nHeight   = 0;
};

// 将矢量数据栅格化
GDALDataset* Rastersize(
    GDALDriver* poDriver, const char* pszRasterFile, OGRLayer* poLayer, double adfGeoTransform[6], int nXSize,
    int nYSize, bool bBurnFid = false, GDALProgressFunc pfnProgress = nullptr, void* pProgressArg = nullptr)
{
	GDALDataset* poDS = poDriver->Create(pszRasterFile, nXSize, nYSize, 1, bBurnFid ? GDT_UInt32 : GDT_Byte, nullptr);
	if (poDS == nullptr)
		return nullptr;

	poDS->SetGeoTransform(adfGeoTransform);

	int    nBandList    = 1;
	double dfBurnValue  = 255.0;
	char** papszOptions = nullptr;
	if (bBurnFid)
	{
		papszOptions = CSLAddNameValue(papszOptions, "ATTRIBUTE", "ID");

		CreateField(poLayer, "ID", OFTInteger);

		poLayer->ResetReading();
		OGRErr Err = poLayer->StartTransaction();

		OGRFeature* poLandFeature = nullptr;
		while ((poLandFeature = poLayer->GetNextFeature()) != nullptr)
		{
			// 如果密度大于15m/m^2，则认为该地块处理过，1表示耕过，其他为没有耕
			poLandFeature->SetField("ID", poLandFeature->GetFID());
			Err = poLayer->SetFeature(poLandFeature);
			OGRFeature::DestroyFeature(poLandFeature);
		}

		Err = poLayer->CommitTransaction();
		Err = poLayer->SyncToDisk();
	}

	OGRLayerH    hLayer = (OGRLayerH)poLayer;
	GDALDatasetH hDS    = (GDALDatasetH)poDS;

	CPLErr err = GDALRasterizeLayers(
	    hDS, 1, &nBandList, 1, &hLayer, nullptr, nullptr, &dfBurnValue, papszOptions, pfnProgress, pProgressArg);

	CSLDestroy(papszOptions);

	if (err != CE_None)
	{
		GDALClose((GDALDatasetH)poDS);
		return nullptr;
	}

	poDS->FlushCache();
	return poDS;
}

// 计算地块的密度和百分比
void ComputeLandDensity(GDALRasterBand* poTrajBand, GDALRasterBand* poLandBand, Density& oDensity)
{
	int nWidth  = oDensity.nWidth;
	int nHeight = oDensity.nHeight;

	uint8_t*  pabyMask = new uint8_t[nWidth * nHeight];
	uint32_t* pa32Land = new uint32_t[nWidth * nHeight];

	poTrajBand->RasterIO(
	    GF_Read, oDensity.nOffX, oDensity.nOffY, nWidth, nHeight, pabyMask, nWidth, nHeight, GDT_Byte, 0, 0);
	poLandBand->RasterIO(
	    GF_Read, oDensity.nOffX, oDensity.nOffY, nWidth, nHeight, pa32Land, nWidth, nHeight, GDT_UInt32, 0, 0);

	int nGeomCount  = 0;
	int nValueCount = 0;

#pragma omp parallel for reduction(+ : nGeomCount, nValueCount)
	for (int y = 0; y < nHeight; y++)
	{
		for (int x = 0; x < nWidth; x++)
		{
			int idx = x + y * nWidth;
			if (pa32Land[idx] != oDensity.nFID)
				continue;  // 不是当前图斑中的点

			nGeomCount++;
			if (pabyMask[idx] == 0)
				continue;  // 不是轨迹点

			nValueCount++;
		}
	}

#ifdef _DEBUG
	if (oDensity.nFID == 128)
	{
		printf("fid = %lld\n", oDensity.nFID);
		printf("geom = %d, value = %d\n", nGeomCount, nValueCount);
		printf("OffX = %d, OffY= %d\n", oDensity.nOffX, oDensity.nOffY);
		printf("land mask:\n");
		for (int y = 0; y < nHeight; y++)
		{
			for (int x = 0; x < nWidth; x++)
			{
				int idx = x + y * nWidth;
				printf("%s ", pa32Land[idx] == oDensity.nFID ? "x" : "o");
			}
			printf("\n");
		}

		printf("traj mask:\n");
		for (int y = 0; y < nHeight; y++)
		{
			for (int x = 0; x < nWidth; x++)
			{
				int idx = x + y * nWidth;
				printf("%s ", pabyMask[idx] != 0 ? "x" : "o");
			}
			printf("\n");
		}
	}
#endif

	delete[] pabyMask;
	delete[] pa32Land;

	if (nGeomCount == 0)
		return;

	oDensity.dfDensity = nValueCount * 1.0 / nGeomCount;
	oDensity.dfPercent = nValueCount * 1.0 / nGeomCount;
}

/// <summary>
/// 处理图层更新属性字段值
/// </summary>
/// <param name="poTrajLayer">轨迹图层</param>
/// <param name="poLandLayer">耕地图层</param>
/// <param name="poFarmLayer">筛选耕地图层</param>
/// <param name="dfRasterizeRes">删格化分辨率</param>
/// <param name="dfPercentThreshold">耕地阈值</param>
/// <param name="bConvert2Utf8">是否转属性Utf8编码</param>
/// <param name="bDebug">是否输出调试信息</param>
/// <param name="pFun">进度回调函数</param>
/// <param name="pArg">进度回调函数参数</param>
/// <returns></returns>
bool SelectFarmLandRaster(
    OGRLayer* poTrajLayer, OGRLayer* poLandLayer, OGRLayer* poFarmLayer, double dfRasterizeRes,
    double dfPercentThreshold, bool bConvert2Utf8, bool bDebug, GDALProgressFunc pFun, void* pArg)
{
	// 如果空间参考不一致，直接返回
	auto poTrajSrs = poTrajLayer->GetSpatialRef();
	auto poLandSrs = poLandLayer->GetSpatialRef();
	if (poTrajSrs->IsProjected() || poLandSrs->IsProjected())
	{
		if (!poTrajSrs->IsSame(poLandSrs))
		{
			CPLDebug("INFO", "Different spatial reference system, can't process.");
			return false;
		}
	}

	auto eTrajGeomType = wkbFlatten(poTrajLayer->GetGeomType());
	if (eTrajGeomType != wkbLineString && eTrajGeomType != wkbMultiLineString)
	{
		CPLDebug("INFO", "Trajectory layer type is not linestring or multilinestring, can't process.");
		return false;
	}

	auto eLandGeomType = wkbFlatten(poLandLayer->GetGeomType());
	if (eLandGeomType != wkbPolygon && eLandGeomType != wkbMultiPolygon)
	{
		CPLDebug("INFO", "Land layer type is not polygon or multipolygon, can't process.");
		return false;
	}

	bool bIsGeogCS = poLandSrs->IsGeographic();  // 是否为地理坐标系

	OGREnvelope oTrajExtent;
	poTrajLayer->GetExtent(&oTrajExtent);
	OGREnvelope oLandExtent;
	poLandLayer->GetExtent(&oLandExtent);
	if (!oTrajExtent.Intersects(oLandExtent))
	{
		CPLDebug("INFO", "Two layers do not intersect, can't process.");
		return false;
	}

	// 求交结果范围
	OGREnvelope oExtent = oTrajExtent;
	oExtent.Intersect(oLandExtent);

	std::string strDirver  = "GTiff";
	std::string strTrajMem = "traj.tif";
	std::string strLandMem = "land.tif";
	if (!bDebug)
	{
		strDirver  = "MEM";
		strTrajMem = "/vsimem/traj.tif";
		strLandMem = "/vsimem/land.tif";
	}

	GDALDriver* poDriver = GetGDALDriverManager()->GetDriverByName(strDirver.c_str());
	if (poDriver == nullptr)
	{
		CPLDebug("INFO", "Failed to get driver MEM.");
		return false;
	}

	double dfRes = bIsGeogCS ? (dfRasterizeRes / g_dfScale) : dfRasterizeRes;
	double dfHpx = dfRes * 0.5;  // 一半像素

	// 计算栅格尺寸
	double adfGeoTransform[6];
	adfGeoTransform[0] = oExtent.MinX;
	adfGeoTransform[1] = dfRes;
	adfGeoTransform[2] = 0;
	adfGeoTransform[3] = oExtent.MaxY;
	adfGeoTransform[4] = 0;
	adfGeoTransform[5] = -dfRes;

	double adfInvGeotransform[6];
	GDALInvGeoTransform(adfGeoTransform, adfInvGeotransform);

	int nXSize = static_cast<int>((oExtent.MaxX - oExtent.MinX) / dfRes + 0.5);
	int nYSize = static_cast<int>((oExtent.MaxY - oExtent.MinY) / dfRes + 0.5);

	GDALDataset* poTrajDS =
	    Rastersize(poDriver, strTrajMem.c_str(), poTrajLayer, adfGeoTransform, nXSize, nYSize, false);
	if (poTrajDS == nullptr)
	{
		CPLDebug("INFO", "Failed to Rastersize for %s.", strTrajMem.c_str());
		return false;
	}

	GDALDataset* poLandDS =
	    Rastersize(poDriver, strLandMem.c_str(), poLandLayer, adfGeoTransform, nXSize, nYSize, true);
	if (poLandDS == nullptr)
	{
		GDALClose(GDALDatasetH(poTrajDS));
		CPLDebug("INFO", "Failed to Rastersize for %s.", strLandMem.c_str());
		return false;
	}

	GDALRasterBand* poTrajBand = poTrajDS->GetRasterBand(1);
	GDALRasterBand* poLandBand = poLandDS->GetRasterBand(1);

	const char* pszFieldValue   = "Value";
	const char* pszFieldPercent = "Percent";

	CreateField(poLandLayer, pszFieldValue, OFTReal);
	CreateField(poLandLayer, pszFieldPercent, OFTReal);

	OGRFeatureDefn* poLandDefn = poLandLayer->GetLayerDefn();
	OGRFeatureDefn* poFarmDefn = nullptr;

	bool bSameFeatureDefn = false;
	if (poFarmLayer != nullptr)
	{
		CreateField(poFarmLayer, pszFieldValue, OFTReal);
		CreateField(poFarmLayer, pszFieldPercent, OFTReal);
		poFarmDefn = poFarmLayer->GetLayerDefn();

		if (!bConvert2Utf8)  // 如果标记了需要对属性表进行编码转换，则不需要判断属性表是否一致
			bSameFeatureDefn = poFarmDefn->IsSame(poLandDefn);

		OGRErr Err = poFarmLayer->StartTransaction();
	}

	// 处理数据
	CPLDebug("INFO", "Selceting land features...");

	GIntBig nFeatureCount = poLandLayer->GetFeatureCount();
	GIntBig nFeatureIndex = 0;

	poLandLayer->ResetReading();
	OGRErr Err = poLandLayer->StartTransaction();

	OGRFeature* poLandFeature = nullptr;
	while ((poLandFeature = poLandLayer->GetNextFeature()) != nullptr)
	{
		{
			nFeatureIndex++;
			if ((nFeatureIndex % 100) == 1)
				CPLDebug("INFO", "Selecting land FID: %lld/%lld", nFeatureIndex, nFeatureCount);

			if (pFun != nullptr)
				pFun(nFeatureIndex * 1.0 / nFeatureCount, nullptr, pArg);
		}

		OGRGeometry* poGeometry = poLandFeature->GetGeometryRef();
		if (poGeometry == nullptr)
		{
			OGRFeature::DestroyFeature(poLandFeature);
			continue;
		}

		OGREnvelope oGeomExtent;
		poGeometry->getEnvelope(&oGeomExtent);
		// 范围外扩半个像素
		oGeomExtent.MinX -= dfHpx;
		oGeomExtent.MinY -= dfHpx;
		oGeomExtent.MaxX += dfHpx;
		oGeomExtent.MaxY += dfHpx;

		double dfULX, dfULY, dfDRX, dfDRY;
		GDALApplyGeoTransform(adfInvGeotransform, oGeomExtent.MinX, oGeomExtent.MaxY, &dfULX, &dfULY);  // 左上角
		GDALApplyGeoTransform(adfInvGeotransform, oGeomExtent.MaxX, oGeomExtent.MinY, &dfDRX, &dfDRY);  // 右下角

		Density oDensity;
		oDensity.nFID    = poLandFeature->GetFID();
		oDensity.nOffX   = static_cast<int>(dfULX + 0.5);
		oDensity.nOffY   = static_cast<int>(dfULY + 0.5);
		oDensity.nWidth  = static_cast<int>(dfDRX - dfULX + 0.5);
		oDensity.nHeight = static_cast<int>(dfDRY - dfULY + 0.5);

		// 边界处理
		if (oDensity.nOffX < 0)
			oDensity.nOffX = 0;
		if (oDensity.nOffY < 0)
			oDensity.nOffY = 0;

		// 边界处理
		if ((oDensity.nOffX + oDensity.nWidth) >= nXSize)
			oDensity.nWidth = nXSize - oDensity.nOffX;
		if ((oDensity.nOffY + oDensity.nHeight) >= nYSize)
			oDensity.nHeight = nYSize - oDensity.nOffY;

		if (oDensity.nWidth <= 0 || oDensity.nHeight <= 0)
		{
			OGRFeature::DestroyFeature(poLandFeature);
			continue;
		}

#ifdef _DEBUG
		if (oDensity.nFID == 128)
		{
			printf("fid = %lld\n", oDensity.nFID);
			printf("OffX = %f, OffY= %f\n", oGeomExtent.MinX, oGeomExtent.MaxY);
		}
#endif

		ComputeLandDensity(poTrajBand, poLandBand, oDensity);

		// 设置属性值
		poLandFeature->SetField(pszFieldValue, oDensity.dfDensity);
		poLandFeature->SetField(pszFieldPercent, oDensity.dfPercent);
		Err = poLandLayer->SetFeature(poLandFeature);

		if (oDensity.dfPercent > dfPercentThreshold && poFarmLayer != nullptr)
		{
			OGRFeature* poFarmFeature = nullptr;
			if (bSameFeatureDefn)
			{
				poFarmFeature = poLandFeature->Clone();
			}
			else
			{
				poFarmFeature = OGRFeature::CreateFeature(poFarmDefn);
				poFarmFeature->SetGeometry(poLandFeature->GetGeometryRef());

				for (int nFarmIndex = 0; nFarmIndex < poFarmDefn->GetFieldCount(); nFarmIndex++)
				{
					OGRFieldDefn* poFieldDefn  = poFarmDefn->GetFieldDefn(nFarmIndex);
					const char*   pszFieldName = poFieldDefn->GetNameRef();
					int           nLandIndex   = poLandFeature->GetFieldIndex(pszFieldName);
					if (nLandIndex < 0)
						continue;

					switch (poFieldDefn->GetType())
					{
						case OFTInteger:
							poFarmFeature->SetField(nFarmIndex, poLandFeature->GetFieldAsInteger(nLandIndex));
							break;
						case OFTInteger64:
							poFarmFeature->SetField(nFarmIndex, poLandFeature->GetFieldAsInteger64(nLandIndex));
							break;
						case OFTReal:
							poFarmFeature->SetField(nFarmIndex, poLandFeature->GetFieldAsDouble(nLandIndex));
							break;
						case OFTString:
							if (bConvert2Utf8)
							{
								const char* pszValue    = poLandFeature->GetFieldAsString(nLandIndex);
								char*       pszNewValue = CPLRecode(pszValue, CPL_ENC_LOCALE, CPL_ENC_UTF8);
								poFarmFeature->SetField(nFarmIndex, pszNewValue);
								CPLFree(pszNewValue);
							}
							else
							{
								const char* pszValue = poLandFeature->GetFieldAsString(nLandIndex);
								poFarmFeature->SetField(nFarmIndex, pszValue);
							}
							break;
						default:
							poFarmFeature->SetField(nFarmIndex, poLandFeature->GetFieldAsString(nLandIndex));
							break;
					}
				}
			}

			Err = poFarmLayer->CreateFeature(poFarmFeature);
			OGRFeature::DestroyFeature(poFarmFeature);
		}

		OGRFeature::DestroyFeature(poLandFeature);
	}

	if (pFun != nullptr)
		pFun(1.0, "Writing to disk...", pArg);

	Err = poLandLayer->CommitTransaction();
	Err = poLandLayer->SyncToDisk();

	if (poFarmLayer != nullptr)
	{
		Err = poFarmLayer->CommitTransaction();
		Err = poFarmLayer->SyncToDisk();
	}

	GDALClose(GDALDatasetH(poTrajDS));
	GDALClose(GDALDatasetH(poLandDS));
	if (!bDebug)
	{
		VSIUnlink(strTrajMem.c_str());
		VSIUnlink(strLandMem.c_str());
	}

	return true;
}

bool SelectFarmLandFileRaster(
    const char* pszTrajFile, const char* pszLandFile, const char* pszFarmFile, double dfRasterizeRes,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, bool bDebug, GDALProgressFunc pFun,
    void* pArg)
{
	CPLDebug("INFO", "Start selecting from %s...", pszLandFile);
	auto start_time = std::chrono::steady_clock::now();

	std::string strFileName = std::string(CPLGetFilename(pszLandFile));
	if (pFun != nullptr)
	{
		std::string strMessage = "Selecting from file: " + strFileName + "...";
		pFun(0.0, strMessage.c_str(), pArg);
	}

	GDALDataset* poTrajDS = OpenVectorFile(pszTrajFile);
	if (poTrajDS == nullptr)
	{
		CPLDebug("INFO", "Open %s failed.", pszTrajFile);
		return false;
	}

	OGRLayer* poTrajLayer = poTrajDS->GetLayer(0);
	if (poTrajLayer == nullptr)
	{
		GDALClose((GDALDatasetH)poTrajDS);
		CPLDebug("INFO", "Get layer %s failed.", pszTrajFile);
		return false;
	}

	std::string strTempFile = CPLGenerateTempFilename("wgs84_temp");
	strTempFile             = strTempFile + ".gpkg";  // 构造临时文件路径

	GDALDataset* poLandDS = OpenVectorAndReprojectionFile(pszLandFile, strTempFile.c_str());
	if (poLandDS == nullptr)
	{
		GDALClose((GDALDatasetH)poTrajDS);
		CPLDebug("INFO", "Open %s failed.", pszLandFile);
		return false;
	}

	OGRLayer* poLandLayer = poLandDS->GetLayer(0);
	if (poLandLayer == nullptr)
	{
		GDALClose((GDALDatasetH)poTrajDS);
		GDALClose((GDALDatasetH)poLandDS);
		CPLDebug("INFO", "Get layer %s failed.", pszLandFile);
		return false;
	}

	GDALDataset* poFarmDS    = nullptr;
	OGRLayer*    poFarmLayer = nullptr;
	if (pszFarmFile != nullptr)
	{
		GDALDriver* poDirver = GetGDALDriverManager()->GetDriverByName(pszFormat);
		if (poDirver == nullptr)
		{
			CPLDebug("INFO", "Failed to initial output format %s.", pszFormat);
			return false;
		}

		poFarmDS = poDirver->Create(pszFarmFile, 0, 0, 0, GDT_Unknown, nullptr);
		if (poFarmDS == nullptr)
		{
			GDALClose((GDALDatasetH)poTrajDS);
			GDALClose((GDALDatasetH)poLandDS);
			CPLDebug("INFO", "Failed to create file %s use driver %s.", pszFarmFile, pszFormat);
			return false;
		}

		// use traj srs(WGS84)
		char** papszOptions = nullptr;
		if (EQUAL(pszFormat, "ESRI Shapefile"))
			papszOptions = CSLAddNameValue(papszOptions, "ENCODING", pszEncoding != nullptr ? pszEncoding : "UTF-8");
		poFarmLayer =
		    poFarmDS->CreateLayer(CPLGetBasename(pszFarmFile), poTrajLayer->GetSpatialRef(), wkbPolygon, nullptr);
		CSLDestroy(papszOptions);
		if (poFarmLayer == nullptr)
		{
			GDALClose((GDALDatasetH)poTrajDS);
			GDALClose((GDALDatasetH)poLandDS);
			GDALClose((GDALDatasetH)poFarmDS);
			CPLDebug("INFO", "Failed to copy layer to file %s.", pszFarmFile);
			return false;
		}

		OGRFeatureDefn* poFeatureDefn = poLandLayer->GetLayerDefn();
		for (int i = 0; i < poFeatureDefn->GetFieldCount(); i++)
		{
			auto poFieldDefn = poFeatureDefn->GetFieldDefn(i);
			poFarmLayer->CreateField(poFieldDefn);
		}
	}

	if (pFun != nullptr)
	{
		std::string strMessage = "Processing from file: " + strFileName + "...";
		pFun(0.0, strMessage.c_str(), pArg);
	}

	bool bToUtf8 = endsWithShp(pszLandFile);
	bool bFlag   = SelectFarmLandRaster(
        poTrajLayer, poLandLayer, poFarmLayer, dfRasterizeRes, dfPercentThreshold, bToUtf8, bDebug, pFun, pArg);

	GDALClose((GDALDatasetH)poTrajDS);
	GDALClose((GDALDatasetH)poLandDS);
	if (poFarmDS != nullptr)
		GDALClose((GDALDatasetH)poFarmDS);

	VSIUnlink(strTempFile.c_str());

	if (pFun != nullptr)
		pFun(1.0, "End selecting from file", pArg);

	CPLDebug("INFO", "End selecting from file: %s %f seconds.", strFileName.c_str(), FormatSpendTimeMin(start_time));
	return bFlag;
}

OGRLayer* CreateFarmLayer(
    GDALDataset* poFarmDS, OGRLayer* poTrajLayer, OGRLayer* poLandLayer, const char* pszLayerName,
    const char* pszFormat, const char* pszEncoding)
{
	OGRLayer* poFarmLayer = nullptr;

	char** papszOptions = nullptr;
	if (EQUAL(pszFormat, "ESRI Shapefile"))
		papszOptions = CSLAddNameValue(papszOptions, "ENCODING", pszEncoding != nullptr ? pszEncoding : "UTF-8");
	poFarmLayer = poFarmDS->CreateLayer(pszLayerName, poTrajLayer->GetSpatialRef(), wkbPolygon, papszOptions);
	CSLDestroy(papszOptions);

	if (poFarmLayer == nullptr)
		return nullptr;

	OGRFeatureDefn* poFeatureDefn = poLandLayer->GetLayerDefn();
	for (int i = 0; i < poFeatureDefn->GetFieldCount(); i++)
	{
		auto poFieldDefn = poFeatureDefn->GetFieldDefn(i);
		poFarmLayer->CreateField(poFieldDefn);
	}

	return poFarmLayer;
}

bool SelectFarmLandFolderRaster(
    const char* pszTrajFile, const char* pszLandDir, const char* pszFarmFile, double dfRasterizeRes,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, bool bOneLayer, GDALProgressFunc pFun,
    void* pArg)
{
	CPLDebug("INFO", "Start selecting from folder ...");
	auto start_time = std::chrono::steady_clock::now();

	bool bDebug = false;  // 是否输出临时文件

	if (pFun != nullptr)
		pFun(0.0, "Start selecting from folder ...", pArg);

	const auto& vstrLandFiles = FindShpFiles(pszLandDir);
	if (vstrLandFiles.empty())
	{
		CPLDebug("INFO", "Not found any shp file in folder: %s.", pszLandDir);
		return false;
	}

	CPLDebug("INFO", "Found %ld shp file in folder: %s.", vstrLandFiles.size(), pszLandDir);

	GDALDataset* poTrajDS = OpenVectorFile(pszTrajFile);
	if (poTrajDS == nullptr)
	{
		CPLDebug("INFO", "Open %s failed.", pszTrajFile);
		return false;
	}

	OGRLayer* poTrajLayer = poTrajDS->GetLayer(0);
	if (poTrajLayer == nullptr)
	{
		GDALClose((GDALDatasetH)poTrajDS);
		CPLDebug("INFO", "Get layer %s failed.", pszTrajFile);
		return false;
	}

	OGRSpatialReference* poTrajSrs = poTrajLayer->GetSpatialRef();

	bool bOutputShp = EQUAL(pszFormat, "ESRI Shapefile");

	// 创建筛选输出文件
	GDALDataset* poFarmDS    = nullptr;
	OGRLayer*    poFarmLayer = nullptr;
	if (pszFarmFile != nullptr)
	{
		GDALDriver* poDirver = GetGDALDriverManager()->GetDriverByName(pszFormat);
		if (poDirver == nullptr)
		{
			CPLDebug("INFO", "Failed to initial output format %s.", pszFormat);
			return false;
		}

		// 如果输出shp格式，并且不是输出同一个图层，创建一个文件夹
		if (bOutputShp && !bOneLayer)
		{
			if (!CPLCheckForFile((char*)pszFarmFile, nullptr))
			{
				VSIMkdirRecursive(pszFarmFile, 0777);
			}
			else
			{
				GDALClose((GDALDatasetH)poTrajDS);
				CPLDebug("INFO", "Output folder %s already exists.", pszFarmFile);
				return false;
			}
		}

		poFarmDS = poDirver->Create(pszFarmFile, 0, 0, 0, GDT_Unknown, nullptr);
		if (poFarmDS == nullptr)
		{
			GDALClose((GDALDatasetH)poTrajDS);
			CPLDebug("INFO", "Failed to create file %s use driver %s.", pszFarmFile, pszFormat);
			return false;
		}

		// 输出到同一个图层
		if (bOneLayer)
		{
			GDALDataset* poLandDS    = OpenVectorFile(vstrLandFiles[0].c_str(), false);
			OGRLayer*    poLandLayer = poLandDS->GetLayer(0);

			poFarmLayer = CreateFarmLayer(
			    poFarmDS, poTrajLayer, poLandLayer, CPLGetBasename(pszFarmFile), pszFormat, pszEncoding);
			if (poFarmLayer == nullptr)
			{
				GDALClose((GDALDatasetH)poTrajDS);
				GDALClose((GDALDatasetH)poLandDS);
				GDALClose((GDALDatasetH)poFarmDS);
				CPLDebug("INFO", "Failed to create layer to file %s.", pszFarmFile);
				return false;
			}

			GDALClose((GDALDatasetH)poLandDS);
		}
	}

	void* pSubArg = nullptr;

	size_t nSuccessCount = 0;
	size_t nFileCount    = vstrLandFiles.size();
	double dfStep        = 1.0 / nFileCount;
	for (size_t index = 0; index < nFileCount; index++)
	{
		const auto& strLandFile  = vstrLandFiles[index];
		std::string strLayerName = CPLGetBasename(strLandFile.c_str());
		std::string strTempFile  = CPLGenerateTempFilename(strLayerName.c_str());
		strTempFile              = strTempFile + ".gpkg";  // 构造临时文件路径

		if (pFun != nullptr)
		{
			pSubArg = GDALCreateScaledProgress(index * dfStep, (index + 1) * dfStep, pFun, pArg);

			std::string strFileName = std::string(CPLGetFilename(strLandFile.c_str()));
			std::string strMessage  = "Processing from file: " + strFileName + "...";
			GDALScaledProgress(0.0, strMessage.c_str(), pSubArg);
		}

		// 打开耕地图层并重投影为经纬度坐标系
		GDALDataset* poLandDS = OpenVectorAndReprojectionFile(strLandFile.c_str(), strTempFile.c_str());
		if (poLandDS == nullptr)
		{
			CPLDebug("INFO", "Open %s failed.", strLandFile.c_str());
			continue;
		}

		OGRLayer* poLandLayer = poLandDS->GetLayer(0);
		if (poLandLayer == nullptr)
		{
			GDALClose((GDALDatasetH)poLandDS);
			CPLDebug("INFO", "Get layer %s failed.", strLandFile.c_str());
			continue;
		}

		if (poFarmDS != nullptr && !bOneLayer)
		{
			// 创建筛选图层(WGS84)
			poFarmLayer =
			    CreateFarmLayer(poFarmDS, poTrajLayer, poLandLayer, strLayerName.c_str(), pszFormat, pszEncoding);
			if (poFarmLayer == nullptr)
				CPLDebug("INFO", "Failed to create layer %s to file %s.", strLayerName.c_str(), pszFarmFile);
		}

		bool bToUtf8 = endsWithShp(strLandFile);  // 如果图斑是shp文件，需要转换编码为UTF-8
		bool bFlag   = SelectFarmLandRaster(
            poTrajLayer, poLandLayer, poFarmLayer, dfRasterizeRes, dfPercentThreshold, bToUtf8, bDebug,
            GDALScaledProgress, pSubArg);

		if (pSubArg != nullptr)
			GDALDestroyScaledProgress(pSubArg);

		GDALClose((GDALDatasetH)poLandDS);
		VSIUnlink(strTempFile.c_str());

		if (bFlag)
			nSuccessCount++;
	}

	GDALClose((GDALDatasetH)poTrajDS);

	if (poFarmDS != nullptr)
		GDALClose((GDALDatasetH)poFarmDS);

	if (pFun != nullptr)
		pFun(1.0, "End selecting from folder", pArg);

	CPLDebug("INFO", "End selecting from folder: %f seconds.", FormatSpendTimeMin(start_time));
	return nSuccessCount == vstrLandFiles.size();
}
