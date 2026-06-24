#include "TrajCommon.h"
#include "TrajHeader.h"

const double g_dfProjBuffer = 2.0;              // 2m的缓冲区
const double g_dfGeogBuffer = 2.0 / g_dfScale;  // 2m的缓冲区

inline OGRGeometry* LineString2Polygon(OGRGeometry* poSrcGeom, OGRGeometry* poLndGeom, bool bIsGeogCS)
{
	double dfGrid = bIsGeogCS ? g_dfGeogBuffer : g_dfProjBuffer;
#ifdef USE_BUFFER
	OGRGeometry* poPlusBuffer = poSrcGeom->Buffer(dfGrid);
	OGRGeometry* poMinsBuffer = poPlusBuffer->Buffer(-dfGrid);
	OGRGeometry* poDstGeom    = poMinsBuffer->Intersection(poLndGeom);
	OGRGeometryFactory::destroyGeometry(poPlusBuffer);
	OGRGeometryFactory::destroyGeometry(poMinsBuffer);
	return poDstGeom;
#else
	// 按照2*2平方米插格网，如果格网中有线就认为有
	OGREnvelope oExtent;
	poLndGeom->getEnvelope(&oExtent);

	int    nXSize             = static_cast<int>((oExtent.MaxX - oExtent.MinX) / dfGrid + 0.5);
	int    nYSize             = static_cast<int>((oExtent.MaxY - oExtent.MinY) / dfGrid + 0.5);
	double adfGeoTransform[6] = { oExtent.MinX, dfGrid, 0, oExtent.MaxY, 0, -dfGrid };

	GByte* pabBuffer = new GByte[nXSize * nYSize];
	memset(pabBuffer, 0, nXSize * nYSize);

	bool bHave = false;
	for (int r = 0; r < nYSize; r++)
	{
		for (int c = 0; c < nXSize; c++)
		{
			// 构造当前格网矩形
			double        x = 0, y = 0;
			OGRLinearRing ring;
			GDALApplyGeoTransform(adfGeoTransform, c, r, &x, &y);  // 左上角
			ring.addPoint(x, y);
			GDALApplyGeoTransform(adfGeoTransform, c + 1, r, &x, &y);  // 左下角
			ring.addPoint(x, y);
			GDALApplyGeoTransform(adfGeoTransform, c + 1, r + 1, &x, &y);  // 右下角
			ring.addPoint(x, y);
			GDALApplyGeoTransform(adfGeoTransform, c, r + 1, &x, &y);  // 右上角
			ring.addPoint(x, y);
			ring.closeRings();
			OGRPolygon poly;
			poly.addRing(&ring);

			int idx = r * nXSize + c;
			// 判断当前矩形与线有没有交集
			if (poSrcGeom->Intersects(&poly))
			{
				pabBuffer[idx] = 1;
				bHave          = true;
			}
		}
	}

	// 没有相交的格子
	if (!bHave)
	{
		delete[] pabBuffer;
		return nullptr;
	}

	char szMemeryFile[256];
	sprintf(
	    szMemeryFile,
	    "MEM:::DATAPOINTER=%lld,PIXELS=%d,LINES=%d,BANDS=1,"
	    "DATATYPE=Byte",
	    (GInt64)(void*)pabBuffer, nXSize, nYSize);

	GDALDatasetH hMemDS = GDALOpen(szMemeryFile, GA_Update);
	if (hMemDS == nullptr)
	{
		delete[] pabBuffer;
		return nullptr;
	}

	GDALSetGeoTransform(hMemDS, adfGeoTransform);
	if (bIsGeogCS)
		GDALSetProjection(hMemDS, SRS_WKT_WGS84_LAT_LONG);

	GDALRasterBandH hBand = GDALGetRasterBand(hMemDS, 1);
	if (hBand == nullptr)
	{
		GDALClose(hMemDS);
		delete[] pabBuffer;
		return nullptr;
	}

	GDALDriverH  hMemDriver = GDALGetDriverByName("Memory");
	GDALDatasetH hVctDS     = GDALCreate(hMemDriver, "memory", 0, 0, 0, GDT_Unknown, nullptr);

	OGRSpatialReferenceH hSrs   = GDALGetSpatialRef(hMemDS);
	OGRLayerH            hLayer = GDALDatasetCreateLayer(hVctDS, "memory", hSrs, wkbPolygon, nullptr);

	OGRFieldDefnH hFieldDefn = OGR_Fld_Create("id", OFTInteger);
	OGR_L_CreateField(hLayer, hFieldDefn, TRUE);

	GDALPolygonize(hBand, hBand, hLayer, 0, nullptr, nullptr, nullptr);

	GDALClose(hMemDS);
	delete[] pabBuffer;

	OGRGeometryH poDstGeom = nullptr;

	OGRFeatureH hFeature;

	OGR_L_ResetReading(hLayer);
	while ((hFeature = OGR_L_GetNextFeature(hLayer)) != nullptr)
	{
		OGRGeometryH hGeometry = OGR_F_GetGeometryRef(hFeature);
		if (hGeometry != nullptr && wkbFlatten(OGR_G_GetGeometryType(hGeometry)) == wkbPolygon)
		{
			if (poDstGeom == nullptr)
				poDstGeom = OGR_G_Clone(hGeometry);
			else
			{
				OGRGeometryH hTmpGeom = OGR_G_Union(poDstGeom, hGeometry);
				OGR_G_DestroyGeometry(poDstGeom);
				poDstGeom = hTmpGeom;
			}
		}
		else
		{
			printf("no point geometry\n");
		}

		OGR_F_Destroy(hFeature);
	}

	GDALClose(hVctDS);

	return (OGRGeometry*)poDstGeom;
#endif
}

OGRMultiLineString* SelectTrajGeometryUseFilter(OGRLayer* poTrajLayer, OGRGeometry* poGeometry)
{
	poTrajLayer->ResetReading();
	poTrajLayer->SetSpatialFilter(poGeometry);

	std::vector<OGRGeometry*> vecTrajGeometrys;
	for (const auto& poTrajFeature : poTrajLayer)
	{
		OGRGeometry* poTrajGeometry = poTrajFeature->GetGeometryRef();
		if (poTrajGeometry == nullptr)
			continue;

		vecTrajGeometrys.push_back(poTrajGeometry);
	}

	std::vector<OGRGeometry*> vecInterGeometrys(vecTrajGeometrys.size(), nullptr);
#pragma omp parallel for
	for (int idx = 0; idx < vecTrajGeometrys.size(); idx++)
	{
		vecInterGeometrys[idx] = poGeometry->Intersection(vecTrajGeometrys[idx]);
	}

	// 将所有的相交的线段构造到一个几何体中
	OGRMultiLineString* poMultiLine =
	    static_cast<OGRMultiLineString*>(OGRGeometryFactory::createGeometry(wkbMultiLineString));
	for (size_t idx = 0; idx < vecInterGeometrys.size(); idx++)
	{
		OGRGeometry* poIntersectGeom = vecInterGeometrys[idx];
		if (poIntersectGeom == nullptr || poIntersectGeom->IsValid() != TRUE)
		{
			continue;
		}

		// 计算求交后的线段长度
		OGRwkbGeometryType eType = wkbFlatten(poIntersectGeom->getGeometryType());
		if (eType == wkbLineString)
		{
			poMultiLine->addGeometry(poIntersectGeom);
		}
		else if (eType == wkbMultiLineString)
		{
			OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poIntersectGeom);
			for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
			{
				poMultiLine->addGeometry(poMultiLineString->getGeometryRef(i));
			}
		}
		else if (eType == wkbGeometryCollection)
		{
			OGRGeometryCollection* poGeometryCollection = static_cast<OGRGeometryCollection*>(poIntersectGeom);
			for (int i = 0; i < poGeometryCollection->getNumGeometries(); i++)
			{
				OGRGeometry*       poSubGeometry = poGeometryCollection->getGeometryRef(i);
				OGRwkbGeometryType eSubType      = wkbFlatten(poSubGeometry->getGeometryType());
				if (eSubType == wkbLineString)
				{
					poMultiLine->addGeometry(poSubGeometry);
				}
				else if (eSubType == wkbMultiLineString)
				{
					OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poSubGeometry);
					for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
					{
						poMultiLine->addGeometry(poMultiLineString->getGeometryRef(i));
					}
				}
#ifdef _DEBUG
				else
				{
					CPLDebug("DEBUG", "unsupport geometry type: %s", OGRGeometryTypeToName(eSubType));
				}
#endif
			}
		}
#ifdef _DEBUG
		else
		{
			CPLDebug("DEBUG", "unsupport geometry type: %s", OGRGeometryTypeToName(eType));
		}
#endif

		OGRGeometryFactory::destroyGeometry(poIntersectGeom);
	}

	vecTrajGeometrys.clear();
	vecInterGeometrys.clear();

	if (poMultiLine->getNumGeometries() > 0)
		return poMultiLine;

	OGRGeometryFactory::destroyGeometry(poMultiLine);
	return nullptr;
}

void SelectTrajGeometry(
    const std::vector<OGRFeature*>& vecLandFeature, const std::vector<OGRGeometry*>& vecTrajGeometrys,
    std::vector<OGRMultiLineString*>& vecMultiLineString)
{
	size_t nFeatureIndex = 0;
	size_t nFeatureCount = vecLandFeature.size();
	vecMultiLineString.resize(nFeatureCount, nullptr);

#pragma omp parallel for
	for (int idx = 0; idx < static_cast<int>(nFeatureCount); idx++)
	{
#pragma omp critical
		{
			nFeatureIndex++;
			if ((nFeatureIndex % 100) == 1)
				CPLDebug("INFO", "Intersecting land FID: %ld/%ld", nFeatureIndex, nFeatureCount);
		}

		// 将所有的相交的线段构造到一个几何体中
		OGRMultiLineString* poMultiLine =
		    static_cast<OGRMultiLineString*>(OGRGeometryFactory::createGeometry(wkbMultiLineString));

		OGRGeometry* poGeometry = vecLandFeature[idx]->GetGeometryRef();
		for (OGRGeometry* poTrajGeometry : vecTrajGeometrys)
		{
			if (poTrajGeometry == nullptr)
				continue;

			OGRGeometry* poIntersectGeom = poGeometry->Intersection(poTrajGeometry);
			if (poIntersectGeom == nullptr || poIntersectGeom->IsValid() != TRUE)
			{
				continue;
			}

			// 计算求交后的线段长度
			OGRwkbGeometryType eType = wkbFlatten(poIntersectGeom->getGeometryType());
			if (eType == wkbLineString)
			{
				poMultiLine->addGeometry(poIntersectGeom);
			}
			else if (eType == wkbMultiLineString)
			{
				OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poIntersectGeom);
				for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
				{
					poMultiLine->addGeometry(poMultiLineString->getGeometryRef(i));
				}
			}
			else if (eType == wkbGeometryCollection)
			{
				OGRGeometryCollection* poGeometryCollection = static_cast<OGRGeometryCollection*>(poIntersectGeom);
				for (int i = 0; i < poGeometryCollection->getNumGeometries(); i++)
				{
					OGRGeometry*       poSubGeometry = poGeometryCollection->getGeometryRef(i);
					OGRwkbGeometryType eSubType      = wkbFlatten(poSubGeometry->getGeometryType());
					if (eSubType == wkbLineString)
					{
						poMultiLine->addGeometry(poSubGeometry);
					}
					else if (eSubType == wkbMultiLineString)
					{
						OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poSubGeometry);
						for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
						{
							poMultiLine->addGeometry(poMultiLineString->getGeometryRef(i));
						}
					}
#ifdef _DEBUG
					else
					{
						CPLDebug("DEBUG", "unsupport geometry type: %s", OGRGeometryTypeToName(eSubType));
					}
#endif
				}
			}
#ifdef _DEBUG
			else
			{
				CPLDebug("DEBUG", "unsupport geometry type: %s", OGRGeometryTypeToName(eType));
			}
#endif

			OGRGeometryFactory::destroyGeometry(poIntersectGeom);
		}

		if (poMultiLine->getNumGeometries() > 0)
			vecMultiLineString[idx] = poMultiLine;
	}
}

/// <summary>
/// 计算当前图斑中轨迹的密度
/// </summary>
/// <param name="poTrajLayer">轨迹图层</param>
/// <param name="poLandGeometry">耕地图版</param>
/// <param name="dfDensity">耕地密度</param>
/// <param name="dfPercent">耕地面积比例</param>
/// <param name="nLandFid">耕地图斑FID</param>
/// <param name="bUseFilter">是否启用空间过滤</param>
/// <returns></returns>
void ComputeFeatureDensity(
    OGRMultiLineString* poMultiLine, OGRGeometry* poLandGeometry, bool bIsGeogCS, double& dfDensity, double& dfPercent)
{
	auto GetLength = [](OGRGeometry* poGeom) -> double
	{
		OGRwkbGeometryType eType = wkbFlatten(poGeom->getGeometryType());
		if (eType == wkbLineString)
		{
			OGRLineString* poLineString = static_cast<OGRLineString*>(poGeom);
			return poLineString->get_Length();
		}
		else if (eType == wkbMultiLineString)
		{
			OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poGeom);
			return poMultiLineString->get_Length();
		}
		else
			return 0.0;
	};

	auto GetArea = [](OGRGeometry* poGeom) -> double
	{
		double dfArea = 0.0;

		OGRwkbGeometryType eType = wkbFlatten(poGeom->getGeometryType());
		if (eType == wkbPolygon)
		{
			dfArea += static_cast<OGRPolygon*>(poGeom)->get_Area();
		}
		else if (eType == wkbMultiPolygon)
		{
			OGRMultiPolygon* poMultiPolygon = static_cast<OGRMultiPolygon*>(poGeom);
			for (int i = 0; i < poMultiPolygon->getNumGeometries(); i++)
			{
				dfArea += static_cast<OGRPolygon*>(poMultiPolygon->getGeometryRef(i))->get_Area();
			}
		}
		else if (eType == wkbGeometryCollection)
		{
			OGRGeometryCollection* poGeometryCollection = static_cast<OGRGeometryCollection*>(poGeom);
			for (int i = 0; i < poGeometryCollection->getNumGeometries(); i++)
			{
				OGRGeometry*       poSubGeometry = poGeometryCollection->getGeometryRef(i);
				OGRwkbGeometryType eSubType      = wkbFlatten(poSubGeometry->getGeometryType());
				if (eSubType == wkbPolygon)
				{
					dfArea += static_cast<OGRPolygon*>(poSubGeometry)->get_Area();
				}
				else if (eSubType == wkbMultiPolygon)
				{
					OGRMultiPolygon* poMultiPolygon = static_cast<OGRMultiPolygon*>(poSubGeometry);
					for (int i = 0; i < poMultiPolygon->getNumGeometries(); i++)
					{
						dfArea += static_cast<OGRPolygon*>(poMultiPolygon->getGeometryRef(i))->get_Area();
					}
				}
#ifdef _DEBUG
				else
				{
					CPLDebug("DEBUG", "unsupport sub area geometry type: %s", OGRGeometryTypeToName(eSubType));
				}
#endif
			}
		}

#ifdef _DEBUG
		else
		{
			CPLDebug("DEBUG", "unsupport area geometry type: %s", OGRGeometryTypeToName(eType));
		}
#endif

		return dfArea;
	};

	// 线转面后计算面积
	OGRGeometry* poPolygon = LineString2Polygon(poMultiLine, poLandGeometry, bIsGeogCS);

	// 计算总体面积和密度信息
	double dfLandArea = GetArea(poLandGeometry);
	double dfLength   = GetLength(poMultiLine);
	double dfArea     = 0.0;

	if (poPolygon != nullptr)
	{
		dfArea = GetArea(poPolygon);
		OGRGeometryFactory::destroyGeometry(poPolygon);
	}

	// 计算密度信息
	dfDensity = dfLength / dfLandArea;
	dfPercent = dfArea / dfLandArea;

	if (bIsGeogCS)
		dfDensity /= 1000.0;  // 经验值
}

/// <summary>
/// 处理图层更新属性字段值
/// </summary>
/// <param name="poTrajLayer">轨迹图层</param>
/// <param name="poLandLayer">耕地图层</param>
/// <param name="poFarmLayer">筛选耕地图层</param>
/// <param name="dfAreaThreshold">密度阈值</param>
/// <param name="dfPercentThreshold">耕地阈值</param>
/// <returns></returns>
bool SelectFarmLandVector(
    OGRLayer* poTrajLayer, OGRLayer* poLandLayer, OGRLayer* poFarmLayer, double dfAreaThreshold,
    double dfPercentThreshold)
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

	bool bIsGeogCS  = poLandSrs->IsGeographic();       // 是否为地理坐标系
	bool bUseFilter = eTrajGeomType == wkbLineString;  // 只有线类型启用，多线启用空间过滤有问题

	const char* pszFieldStatus  = "Status";
	const char* pszFieldValue   = "Value";
	const char* pszFieldPercent = "Percent";

	CreateField(poLandLayer, pszFieldStatus, OFTInteger);
	CreateField(poLandLayer, pszFieldValue, OFTReal);
	CreateField(poLandLayer, pszFieldPercent, OFTReal);

	if (poFarmLayer != nullptr)
	{
		CreateField(poFarmLayer, pszFieldStatus, OFTInteger);
		CreateField(poFarmLayer, pszFieldValue, OFTReal);
		CreateField(poFarmLayer, pszFieldPercent, OFTReal);
	}

	std::vector<OGRFeature*>         vecLandFeature;
	std::vector<OGRMultiLineString*> vecMultiLineString;

	// 读取数据
	poLandLayer->ResetReading();

	if (bUseFilter)
	{
		CPLDebug("INFO", "Intersecting traj features use spatial filter...");
		OGRFeature* poLandFeature = nullptr;
		while ((poLandFeature = poLandLayer->GetNextFeature()) != nullptr)
		{
			OGRGeometry* poGeometry = poLandFeature->GetGeometryRef();
			if (poGeometry == nullptr)
				continue;

			OGRMultiLineString* poMultiLine = SelectTrajGeometryUseFilter(poTrajLayer, poGeometry);
			vecMultiLineString.emplace_back(poMultiLine);
			vecLandFeature.push_back(poLandFeature);
		}
	}
	else
	{
		CPLDebug("INFO", "Reading land features...");
		OGRFeature* poLandFeature = nullptr;
		while ((poLandFeature = poLandLayer->GetNextFeature()) != nullptr)
		{
			OGRGeometry* poGeometry = poLandFeature->GetGeometryRef();
			if (poGeometry == nullptr)
				continue;

			vecLandFeature.push_back(poLandFeature);
		}

		CPLDebug("INFO", "Reading traj features...");
		std::vector<OGRGeometry*> vecTrajGeometrys;

		OGRFeature* poTrajFeature = nullptr;
		while ((poTrajFeature = poTrajLayer->GetNextFeature()) != nullptr)
		{
			OGRGeometry* poGeometry = poTrajFeature->GetGeometryRef();
			if (poGeometry == nullptr)
				continue;

			vecTrajGeometrys.push_back(poGeometry->clone());
			OGRFeature::DestroyFeature(poTrajFeature);
		}

		CPLDebug("INFO", "Intersecting traj features...");
		SelectTrajGeometry(vecLandFeature, vecTrajGeometrys, vecMultiLineString);
	}

	// 处理数据
	size_t nFeatureIndex = 0;
	size_t nFeatureCount = vecLandFeature.size();

	struct Density
	{
		double dfDensity = 0.0;
		double dfPercent = 0.0;
	};

	std::vector<Density> vecLandDensity(nFeatureCount);
	CPLDebug("INFO", "Selceting land features...");

#pragma omp parallel for
	for (int idx = 0; idx < static_cast<int>(nFeatureCount); idx++)
	{
#pragma omp critical
		{
			nFeatureIndex++;
			if ((nFeatureIndex % 100) == 1)
				CPLDebug("INFO", "Selecting land FID: %ld/%ld", nFeatureIndex, nFeatureCount);
		}

		OGRFeature*         poLandFeature = vecLandFeature[idx];
		OGRGeometry*        poGeometry    = poLandFeature->GetGeometryRef();
		OGRMultiLineString* poMultiLine   = vecMultiLineString[idx];
		if (poMultiLine == nullptr)
			continue;

		double dfDensity = 0.0;
		double dfPercent = 0.0;
		ComputeFeatureDensity(poMultiLine, poGeometry, bIsGeogCS, dfDensity, dfPercent);

		vecLandDensity[idx].dfDensity = dfDensity;
		vecLandDensity[idx].dfPercent = dfPercent;
	}

	// 保存数据
	CPLDebug("INFO", "Saving features...");

	poLandLayer->ResetReading();
	OGRErr Err = poLandLayer->StartTransaction();

	for (size_t nFeatureIndex = 0; nFeatureIndex < nFeatureCount; nFeatureIndex++)
	{
		OGRFeature* poLandFeature = vecLandFeature[nFeatureIndex];
		double      dfDensity     = vecLandDensity[nFeatureIndex].dfDensity;
		double      dfPercent     = vecLandDensity[nFeatureIndex].dfPercent;

		// 如果密度大于15m/m^2，则认为该地块处理过，1表示耕过，其他为没有耕
		poLandFeature->SetField(pszFieldStatus, (dfDensity < dfAreaThreshold) ? 0 : 1);
		poLandFeature->SetField(pszFieldValue, dfDensity);
		poLandFeature->SetField(pszFieldPercent, dfPercent);
		Err = poLandLayer->SetFeature(poLandFeature);

		if (dfPercent > dfPercentThreshold && poFarmLayer != nullptr)
		{
			OGRFeature* poFarmFeature = poLandFeature->Clone();
			Err                       = poFarmLayer->CreateFeature(poFarmFeature);
			OGRFeature::DestroyFeature(poFarmFeature);
		}

		OGRFeature::DestroyFeature(poLandFeature);
	}

	Err = poLandLayer->CommitTransaction();

	vecLandFeature.clear();
	vecLandDensity.clear();

	Err = poLandLayer->SyncToDisk();

	return Err == OGRERR_NONE;
}

bool SelectFarmLandFileVector(
    const char* pszTrajFile, const char* pszLandFile, const char* pszFarmFile, double dfAreaThreshold,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, GDALProgressFunc pFun, void* pArg)
{
	CPLDebug("INFO", "Start selecting from %s...", pszLandFile);
	auto start_time = std::chrono::steady_clock::now();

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

	std::string  strTempFile = "wgs84_temp.gpkg";
	GDALDataset* poLandDS    = OpenVectorAndReprojectionFile(pszLandFile, strTempFile.c_str());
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

	bool bFlag = SelectFarmLandVector(poTrajLayer, poLandLayer, poFarmLayer, dfAreaThreshold, dfPercentThreshold);

	GDALClose((GDALDatasetH)poTrajDS);
	GDALClose((GDALDatasetH)poLandDS);
	if (poFarmDS != nullptr)
		GDALClose((GDALDatasetH)poFarmDS);

	VSIUnlink(strTempFile.c_str());

	CPLDebug("INFO", "End selecting from file: %f seconds.", FormatSpendTimeMin(start_time));
	return bFlag;
}

bool SelectFarmLandFolderVector(
    const char* pszTrajFile, const char* pszLandDir, const char* pszFarmFile, double dfAreaThreshold,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, GDALProgressFunc pFun, void* pArg)
{
	CPLDebug("INFO", "Start selecting from folder ...");
	auto start_time = std::chrono::steady_clock::now();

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

	GDALDataset* poFarmDS    = nullptr;
	OGRLayer*    poFarmLayer = nullptr;
	if (pszFarmFile != nullptr)
	{
		GDALDataset* poLandDS    = OpenVectorFile(vstrLandFiles[0].c_str(), true);
		OGRLayer*    poLandLayer = poLandDS->GetLayer(0);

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

	size_t nSuccessCount = 0;
	for (const auto& strLandFile : vstrLandFiles)
	{
		std::string  strTempFile = "wgs84_temp.gpkg";
		GDALDataset* poLandDS    = OpenVectorAndReprojectionFile(strLandFile.c_str(), strTempFile.c_str());
		if (poLandDS == nullptr)
		{
			GDALClose((GDALDatasetH)poTrajDS);
			CPLDebug("INFO", "Open %s failed.", strLandFile.c_str());
			return false;
		}

		OGRLayer* poLandLayer = poLandDS->GetLayer(0);
		if (poLandLayer == nullptr)
		{
			GDALClose((GDALDatasetH)poTrajDS);
			GDALClose((GDALDatasetH)poLandDS);
			CPLDebug("INFO", "Get layer %s failed.", strLandFile.c_str());
			return false;
		}

		bool bFlag = SelectFarmLandVector(poTrajLayer, poLandLayer, poFarmLayer, dfAreaThreshold, dfPercentThreshold);

		GDALClose((GDALDatasetH)poLandDS);
		VSIUnlink(strTempFile.c_str());

		if (bFlag)
			nSuccessCount++;
	}

	GDALClose((GDALDatasetH)poTrajDS);
	if (poFarmDS != nullptr)
		GDALClose((GDALDatasetH)poFarmDS);

	CPLDebug("INFO", "End selecting from folder: %f seconds.", FormatSpendTimeMin(start_time));
	return nSuccessCount == vstrLandFiles.size();
}
