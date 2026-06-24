#include "TrajCommon.h"
#include "TrajHeader.h"

// 计算两点距离
inline double GetLength(const OGRPoint& p0, const OGRPoint& p1)
{
	double dx = p0.getX() - p1.getX();
	double dy = p0.getY() - p1.getY();
	return hypot(dx, dy);
}

// 将线按照指定的距离拆分成多个线段
inline OGRMultiLineString*
SplitLineString(OGRLineString* poLineString, OGRMultiLineString* poLastLineString, double dfLength)
{
	OGRMultiLineString* poDstLineString = poLastLineString;
	if (poDstLineString == nullptr)
	{
		poDstLineString = static_cast<OGRMultiLineString*>(OGRGeometryFactory::createGeometry(wkbMultiLineString));
	}

	int nNumPoints = poLineString->getNumPoints();

	std::vector<int> vBreakPoint;
	{
		OGRPoint p0, p1;
		for (int i = 0; i < nNumPoints - 1; i++)
		{
			poLineString->getPoint(i, &p0);
			poLineString->getPoint(i + 1, &p1);

			if (GetLength(p0, p1) > dfLength)
				vBreakPoint.push_back(i);
		}
	}

	if (vBreakPoint.empty())
	{
		poDstLineString->addGeometry(poLineString);
	}
	else
	{
		int nStart = 0;
		for (int nEnd : vBreakPoint)
		{
			OGRLineString* poSubLineString =
			    static_cast<OGRLineString*>(OGRGeometryFactory::createGeometry(wkbLineString));

			for (int i = nStart; i <= nEnd; i++)
			{
				double x = poLineString->getX(i);
				double y = poLineString->getY(i);
				poSubLineString->addPoint(x, y);
			}

			if (poSubLineString->getNumPoints() < 3)
			{
				OGRGeometryFactory::destroyGeometry(poSubLineString);
				nStart = nEnd + 1;
				continue;
			}

			poDstLineString->addGeometryDirectly(poSubLineString);
			nStart = nEnd + 1;
		}

		if (nStart + 1 < nNumPoints)
		{
			OGRLineString* poSubLineString =
			    static_cast<OGRLineString*>(OGRGeometryFactory::createGeometry(wkbLineString));
			for (int i = nStart; i < nNumPoints; i++)
			{
				double x = poLineString->getX(i);
				double y = poLineString->getY(i);
				poSubLineString->addPoint(x, y);
			}
			poDstLineString->addGeometryDirectly(poSubLineString);
		}
	}

	return poDstLineString;
}

// 拆分线段
OGRMultiLineString* SplitGeometry(OGRGeometry* poSrcGeometry, double dfLength)
{
	OGRMultiLineString* poDstGeometry = nullptr;

	OGRwkbGeometryType eType = wkbFlatten(poSrcGeometry->getGeometryType());
	if (eType == wkbLineString)
	{
		OGRLineString* poLineString = static_cast<OGRLineString*>(poSrcGeometry);
		poDstGeometry               = SplitLineString(poLineString, poDstGeometry, dfLength);
	}
	else if (eType == wkbMultiLineString)
	{
		OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poSrcGeometry);
		for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
		{
			OGRLineString* poLineString = static_cast<OGRLineString*>(poMultiLineString->getGeometryRef(i));
			poDstGeometry               = SplitLineString(poLineString, poDstGeometry, dfLength);
		}
	}
	else if (eType == wkbGeometryCollection)
	{
		OGRGeometryCollection* poGeometryCollection = static_cast<OGRGeometryCollection*>(poSrcGeometry);
		for (int n = 0; n < poGeometryCollection->getNumGeometries(); n++)
		{
			OGRGeometry*       poSubGeometry = poGeometryCollection->getGeometryRef(n);
			OGRwkbGeometryType eSubType      = wkbFlatten(poSubGeometry->getGeometryType());
			if (eSubType == wkbLineString)
			{
				OGRLineString* poLineString = static_cast<OGRLineString*>(poSubGeometry);
				poDstGeometry               = SplitLineString(poLineString, poDstGeometry, dfLength);
			}
			else if (eSubType == wkbMultiLineString)
			{
				OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poSubGeometry);
				for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
				{
					OGRLineString* poLineString = static_cast<OGRLineString*>(poMultiLineString->getGeometryRef(i));
					poDstGeometry               = SplitLineString(poLineString, poDstGeometry, dfLength);
				}
			}
#ifdef _DEBUG
			else
			{
				CPLDebug("INFO", "subgeometry type = %s", OGRGeometryTypeToName(eSubType));
			}
#endif
		}
	}
#ifdef _DEBUG
	else
	{
		CPLDebug("INFO", "geometry type = %s", OGRGeometryTypeToName(eType));
	}
#endif

	return poDstGeometry;
}

inline OGRPolygon ConstructCircle(double dfx, double dfy, double dfr)
{
	// 构造圆形的几何形状
	OGRPolygon    polygon;
	OGRLinearRing ring;

	// 计算圆周上的点
	for (double angle = 0.0; angle < 2 * M_PI; angle += 0.1)
	{
		double x = dfx + dfr * cos(angle);
		double y = dfy + dfr * sin(angle);
		ring.addPoint(x, y);
	}
	ring.closeRings();

	polygon.addRing(&ring);
	return polygon;
}

inline std::vector<OGRLineString*> ExtractLineString(OGRGeometry* poGeometry)
{
	std::vector<OGRLineString*> vecLines;
	OGRwkbGeometryType          eType = wkbFlatten(poGeometry->getGeometryType());
	if (eType != wkbLineString && eType != wkbMultiLineString && eType != wkbGeometryCollection)
		return vecLines;

	if (eType == wkbLineString)
	{
		OGRLineString* poLineString = static_cast<OGRLineString*>(poGeometry);
		vecLines.push_back(poLineString);
	}
	else if (eType == wkbMultiLineString)
	{
		OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poGeometry);
		for (int i = 0; i < poMultiLineString->getNumGeometries(); i++)
		{
			auto poSubLine = static_cast<OGRLineString*>(poMultiLineString->getGeometryRef(i));
			vecLines.push_back(poSubLine);
		}
	}
	else if (eType == wkbGeometryCollection)
	{
		OGRGeometryCollection* poGeometryCollection = static_cast<OGRGeometryCollection*>(poGeometry);
		for (int i = 0; i < poGeometryCollection->getNumGeometries(); i++)
		{
			auto poSubGeometry = poGeometryCollection->getGeometryRef(i);
			if (wkbFlatten(poSubGeometry->getGeometryType()) == wkbLineString)
			{
				auto poSubLine = static_cast<OGRLineString*>(poSubGeometry);
				vecLines.push_back(poSubLine);
			}
		}
	}

	return vecLines;
}

inline std::vector<OGRPoint> ExtractPoints(OGRGeometry* poGeometry)
{
	std::vector<OGRPoint> vecPoints;

	auto vecLines = ExtractLineString(poGeometry);
	for (const auto& poLineString : vecLines)
	{
		for (int i = 0; i < poLineString->getNumPoints(); i++)
		{
			OGRPoint oPoint;
			poLineString->getPoint(i, &oPoint);
			vecPoints.push_back(oPoint);
		}
	}

	return vecPoints;
}

// 根据图形中最长的线段距离筛选，以及根据平行线个数筛选
bool FilterByLength(OGRGeometry* poGeometry, bool bDegree, double dfMaxLength, int nContinuosCount)
{
	std::vector<OGRPoint> vecPoints = ExtractPoints(poGeometry);
	if (vecPoints.empty())
		return false;

	// 点太少，删除
	if (vecPoints.size() < 11)
		return true;

	// 计算相邻点之间的最大距离
	double dfMax = 0.0;
	for (size_t i = 0; i < vecPoints.size() - 1; ++i)
	{
		double dfLength = GetLength(vecPoints[i], vecPoints[i + 1]);
		if (dfMax < dfLength)
			dfMax = dfLength;
	}

	if (dfMax > dfMaxLength)  // 最大长度大于指定阈值
		return true;

	auto computeAngle = [](const OGRPoint& p1, const OGRPoint& p2)
	{ return atan2(p2.getY() - p1.getY(), p2.getX() - p1.getX()) * 180.0 / M_PI; };

	// 计算相邻点之间的角度
	std::vector<double> Ti(vecPoints.size() - 1);
	for (size_t i = 0; i < Ti.size(); ++i)
		Ti[i] = computeAngle(vecPoints[i], vecPoints[i + 1]);

	std::vector<double> Di(Ti.size(), 0.0);
	for (size_t i = 0; i < Ti.size() - 1; ++i)
		Di[i] = fabs(Ti[i + 1] - Ti[i]);

	// 进一步判断散点集的特征
	constexpr double DEG_THRESHOLD   = 10.0;  // 最大允许角度偏差（度）
	int              nContinuousSize = 0;
	int              count           = 0;
	for (double d : Di)
	{
		if (d <= DEG_THRESHOLD)
		{
			// 判断是否有连续的角度差值小于阈值，说明不是散点集
			if (++count >= 5)
				nContinuousSize++;
		}
		else
		{
			count = 0;
		}
	}

	// 没有找到连续线段个数，先保留
	if (nContinuousSize == 0)
		return false;

	// 少于5条连续线段角度差值小于阈值，认为是散点集
	return nContinuousSize < nContinuosCount;
}

inline double GetGeomtryLength(OGRGeometry* poGeometry)
{
	OGRwkbGeometryType eType = wkbFlatten(poGeometry->getGeometryType());
	if (eType == wkbLineString)
	{
		OGRLineString* poLineString = static_cast<OGRLineString*>(poGeometry);
		return poLineString->get_Length();
	}
	else if (eType == wkbMultiLineString)
	{
		OGRMultiLineString* poMultiLineString = static_cast<OGRMultiLineString*>(poGeometry);
		return poMultiLineString->get_Length();
	}
	else if (eType == wkbGeometryCollection)
	{
		OGRGeometryCollection* poGeometryCollection = static_cast<OGRGeometryCollection*>(poGeometry);
		return poGeometryCollection->get_Length();
	}

	return 0.0;
}

// 计算当前图形的最大线密度
double GetLineDensity(OGRGeometry* poGeometry, bool bDegree)
{
	OGRwkbGeometryType eType = wkbFlatten(poGeometry->getGeometryType());
	if (eType != wkbLineString && eType != wkbMultiLineString && eType != wkbGeometryCollection)
		return 0;

	// 计算当前图形的最大线密度
	OGREnvelope oExtent;
	poGeometry->getEnvelope(&oExtent);

	double dfWidth  = oExtent.MaxX - oExtent.MinX;
	double dfHeight = oExtent.MaxY - oExtent.MinY;
	double dfRes    = 25.0;  // meter
	double dfRadis  = 50.0;  // meter
	if (bDegree)
	{
		dfRes /= g_dfScale;    // meter
		dfRadis /= g_dfScale;  // meter
	}

	int nSizeX = static_cast<int>(dfWidth / dfRes + 0.5);
	int nSizeY = static_cast<int>(dfHeight / dfRes + 0.5);

	double adfGeoTransform[6] = { oExtent.MinX, dfRes, 0, oExtent.MaxY, 0, -dfRes };

	auto GetLineDensity = [poGeometry, &adfGeoTransform, dfRadis](int x, int y)
	{
		double dfx = x;
		double dfy = y;
		GDALApplyGeoTransform(adfGeoTransform, x, y, &dfx, &dfy);

		OGRPolygon   oCircle     = ConstructCircle(dfx, dfy, dfRadis);
		double       dfArea      = oCircle.get_Area();
		OGRGeometry* poIntersect = poGeometry->Intersection(&oCircle);

		if (poIntersect == nullptr)
			return 0.0;

		double dfLength = GetGeomtryLength(poIntersect);
		OGRGeometryFactory::destroyGeometry(poIntersect);

		return dfLength / dfArea;
	};

	double dfMaxDensify = 0;
	for (int x = 0; x < nSizeX; x++)
	{
		for (int y = 0; y < nSizeY; y++)
		{
			double dfDensify = GetLineDensity(x, y);
			if (dfMaxDensify < dfDensify)
				dfMaxDensify = dfDensify;
		}
	}

	return dfMaxDensify;
}

OGRMultiLineString*
CleanGeometry(OGRGeometry* poSrcGeometry, bool bDegree, double dfLength, double dfDensity, int nContinuosCount)
{
	// 线长度筛选，最长的线段大于指定的阈值，认为是道路，清除
	if (FilterByLength(poSrcGeometry, bDegree, dfLength, nContinuosCount))
		return nullptr;

	// 线密度筛选
	if (GetLineDensity(poSrcGeometry, bDegree) > dfDensity)
		return nullptr;

	OGRMultiLineString* poDstGeometry = SplitGeometry(poSrcGeometry, dfLength);
	return poDstGeometry;
}

OGRMultiLineString* CleanGeometry(OGRGeometry* poSrcGeometry, bool bDegree, double dfMinDist)
{
	std::vector<OGRLineString*> vecLines = ExtractLineString(poSrcGeometry);
	if (vecLines.empty())
		return nullptr;

	OGRMultiLineString* poDstGeometry = nullptr;
	poDstGeometry = static_cast<OGRMultiLineString*>(OGRGeometryFactory::createGeometry(wkbMultiLineString));

	for (const auto& poLine : vecLines)
	{
		const auto& vecPoints = ExtractPoints(poLine);
		if (vecPoints.empty())
			continue;

		// 循环每个点，然后以两倍的农机作业宽度做缓冲区筛选点
		size_t            nPoints = vecPoints.size();
		std::vector<bool> vecKeepPoints(nPoints, true);
		for (size_t i = 0; i < nPoints; i++)
		{
			const OGRPoint& currPt = vecPoints[i];

			bool bKeep          = true;  // 默认保留当前点
			int  nNeighborCount = 0;     // 缓冲区内的非当前点数量
			bool bOnlyAdjacent  = true;  // 标记缓冲区内是否只有相邻点

			// 遍历其他所有点，检查是否在缓冲区内
			for (int j = 0; j < nPoints; ++j)
			{
				if (i == j)
					continue;  // 跳过当前点自身

				double dfDist = GetLength(currPt, vecPoints[j]);
				if (dfDist <= dfMinDist)  // 两倍农机作业宽度的缓冲区
				{
					nNeighborCount++;

					// 检查是否是相邻点（索引相差1）
					bool bIsAdjacent = (fabs(i - j) == 1);
					if (!bIsAdjacent)
					{
						bOnlyAdjacent = false;  // 存在非相邻点，不标记为仅相邻
					}
				}
			}

			// 3. 判定是否剔除当前点
			if (nNeighborCount == 0)
			{
				// 缓冲区中无其他点 → 剔除孤立点
				bKeep = false;
			}
			else if (bOnlyAdjacent)
			{
				// 缓冲区中只有相邻点 → 剔除冗余点
				bKeep = false;
			}

			vecKeepPoints[i] = bKeep;
		}

		std::vector<std::vector<OGRPoint>> vvecPoints;  // 二维数据

		std::vector<OGRPoint> vecPointsN;  // 一段点
		for (size_t i = 0; i < nPoints; i++)
		{
			if (!vecKeepPoints[i])  // 删除点
			{
				if (!vecPointsN.empty())
				{
					vvecPoints.push_back(vecPointsN);
					vecPointsN.clear();
				}
				continue;
			}

			vecPointsN.push_back(vecPoints[i]);
		}

		if (!vecPointsN.empty())
		{
			vvecPoints.push_back(vecPointsN);
			vecPointsN.clear();
		}

		for (const auto& vecPts : vvecPoints)
		{
			if (vecPts.size() < 2)
				continue;

			// 最后对当前折线中删除的点进行拆散，组成多线返回
			OGRLineString* poSubLineString =
			    static_cast<OGRLineString*>(OGRGeometryFactory::createGeometry(wkbLineString));

			for (const auto& pt : vecPts)
				poSubLineString->addPoint(&pt);

			poDstGeometry->addGeometryDirectly(poSubLineString);
		}
	}

	return poDstGeometry;
}

/// <summary>
/// 数据清洗
/// </summary>
/// <param name="pszSrcFile">清洗前数据路径</param>
/// <param name="pszDstFile">清洗后数据路径</param>
/// <returns></returns>
bool DataCleaning(
    const char* pszSrcFile, const char* pszDstFile, double dfLengthThreshold, double dfDensifyThreshold,
    int nContinuosCount, const char* pszFormat, const char* pszEncoding, GDALProgressFunc pFun, void* pArg)
{
	CPLDebug("INFO", "Start cleaning...");
	auto start_time = std::chrono::steady_clock::now();

	if (pFun != nullptr)
		pFun(0.0, "Start cleaning...", pArg);

	GDALDataset* poSrcDS = OpenVectorFile(pszSrcFile);
	if (poSrcDS == nullptr)
	{
		CPLDebug("INFO", "Open %s failed.", pszSrcFile);
		return false;
	}

	OGRLayer* poSrcLayer = poSrcDS->GetLayer(0);
	if (poSrcLayer == nullptr)
	{
		GDALClose((GDALDatasetH)poSrcDS);
		CPLDebug("INFO", "Get layer %s failed.", pszSrcFile);
		return false;
	}

	auto eGeomType = wkbFlatten(poSrcLayer->GetGeomType());
	if (eGeomType != wkbLineString && eGeomType != wkbMultiLineString)
	{
		CPLDebug("INFO", "Trajectory layer type is not linestring or multilinestring, can't process.");
		return false;
	}

	GDALDriver* poDirver = GetGDALDriverManager()->GetDriverByName(pszFormat);
	if (poDirver == nullptr)
	{
		CPLDebug("INFO", "Failed to initial output format %s.", pszFormat);
		return false;
	}

	poDirver->QuietDelete(pszDstFile);
	GDALDataset* poDstDS = poDirver->Create(pszDstFile, 0, 0, 0, GDT_Unknown, nullptr);
	if (poDstDS == nullptr)
	{
		GDALClose((GDALDatasetH)poSrcDS);
		CPLDebug("INFO", "Failed to create file %s use driver %s.", pszDstFile, pszFormat);
		return false;
	}

	auto poDstSrs   = poSrcLayer->GetSpatialRef();
	auto pszDstName = poSrcLayer->GetName();
	auto oDstType   = poSrcLayer->GetGeomType();
	if (poDstSrs == nullptr)
	{
		GDALClose((GDALDatasetH)poSrcDS);
		CPLDebug("INFO", "Failed to get spatial reference form input file %s.", pszSrcFile);
		return false;
	}

	char** papszOptions = nullptr;
	if (EQUAL(pszFormat, "ESRI Shapefile"))
		papszOptions = CSLAddNameValue(papszOptions, "ENCODING", pszEncoding != nullptr ? pszEncoding : "UTF-8");
	OGRLayer* poDstLayer = poDstDS->CreateLayer(pszDstName, poDstSrs, oDstType, papszOptions);
	CSLDestroy(papszOptions);
	if (poDstLayer == nullptr)
	{
		GDALClose((GDALDatasetH)poSrcDS);
		GDALClose((GDALDatasetH)poDstDS);
		CPLDebug("INFO", "Failed to create layer to file %s.", pszDstFile);
		return false;
	}

	OGRFeatureDefn* poFeatureDefn = poSrcLayer->GetLayerDefn();
	for (int i = 0; i < poFeatureDefn->GetFieldCount(); i++)
	{
		auto poFieldDefn = poFeatureDefn->GetFieldDefn(i);
		poDstLayer->CreateField(poFieldDefn);
	}

	bool bDegree = poDstSrs->IsGeographic();

	double dfWidth   = 5.0;
	double dfLength  = dfLengthThreshold;
	double dfDensity = dfDensifyThreshold;
	if (bDegree)
	{
		dfWidth /= g_dfScale;
		dfLength /= g_dfScale;
		dfDensity *= g_dfScale;
	}

	// 读取数据
	CPLDebug("INFO", "Reading features form %s...", pszSrcFile);
	if (pFun != nullptr)
		pFun(0.0, "Reading features ...", pArg);

	poSrcLayer->ResetReading();
	std::vector<OGRFeature*> vecFeature;

	OGRFeature* poSrcFeature = nullptr;
	while ((poSrcFeature = poSrcLayer->GetNextFeature()) != nullptr)
	{
		vecFeature.emplace_back(poSrcFeature->Clone());
		OGRFeature::DestroyFeature(poSrcFeature);
	}

	// 处理数据
	size_t nFeatureIndex = 0;
	size_t nFeatureCount = vecFeature.size();

	CPLDebug("INFO", "Cleaning features...");
	if (pFun != nullptr)
		pFun(0.0, "Cleaning features ...", pArg);

	std::vector<OGRGeometry*> vecGeometry(nFeatureCount, nullptr);

#pragma omp parallel for
	for (int idx = 0; idx < static_cast<int>(nFeatureCount); idx++)
	{
#pragma omp critical
		{
			nFeatureIndex++;
			if ((nFeatureIndex % 100) == 1)
				CPLDebug("INFO", "Cleaning FID: %ld/%ld", nFeatureIndex, nFeatureCount);

			if (pFun != nullptr)
				pFun(nFeatureIndex * 0.7 / nFeatureCount, nullptr, pArg);
		}

		OGRFeature*  poFeature     = vecFeature[idx];
		OGRGeometry* poSrcGeometry = poFeature->GetGeometryRef();
		if (poSrcGeometry == nullptr)
			continue;

		// OGRMultiLineString* poDstGeometry = CleanGeometry(poSrcGeometry, bDegree, dfLength, dfDensity,
		// nContinuosCount);
		OGRMultiLineString* poDstGeometry = CleanGeometry(poSrcGeometry, bDegree, dfLength);
		if (poDstGeometry == nullptr)
			continue;

		vecGeometry[idx] = poDstGeometry;
	}

	// 保存数据
	CPLDebug("INFO", "Saving features to %s...", pszDstFile);
	if (pFun != nullptr)
		pFun(0.7, "Saving features ...", pArg);

	OGRErr Err = poDstLayer->StartTransaction();

	GIntBig nFID = 1;  // FileGDB格式必须指定FID才可以，FID必须是正整数
	for (size_t idx = 0; idx < nFeatureCount; idx++)
	{
		if (pFun != nullptr)
			pFun(idx * 0.3 / nFeatureCount + 0.7, nullptr, pArg);

		OGRFeature*  poFeature  = vecFeature[idx];
		OGRGeometry* poGeometry = vecGeometry[idx];
		if (poGeometry == nullptr)
		{
			OGRFeature::DestroyFeature(poFeature);
			continue;
		}

		auto nGeometryType = poGeometry->getGeometryType();
		if (nGeometryType == wkbLineString)
		{
			poFeature->SetGeometry(poGeometry);
			poFeature->SetFID(nFID++);
			if (poDstLayer->CreateFeature(poFeature) != OGRERR_NONE)
				CPLDebug("INFO", "Failed to create feature: %ld/%ld", idx, nFeatureCount);
		}
		else if (nGeometryType == wkbMultiLineString)
		{
			OGRMultiLineString* poMultiGeometry = (OGRMultiLineString*)poGeometry;
			for (int i = 0; i < poMultiGeometry->getNumGeometries(); i++)
			{
				OGRGeometry* poSubGeometry = poMultiGeometry->getGeometryRef(i);
				if (poSubGeometry == nullptr)
					continue;

				OGRFeature* poSubFeature = poFeature->Clone();
				poSubFeature->SetGeometry(poSubGeometry);
				poSubFeature->SetFID(nFID++);
				if (poDstLayer->CreateFeature(poSubFeature) != OGRERR_NONE)
					CPLDebug("INFO", "Failed to create feature: %ld/%ld", idx, nFeatureCount);
				OGRFeature::DestroyFeature(poSubFeature);
			}
		}

		OGRFeature::DestroyFeature(poFeature);
		OGRGeometryFactory::destroyGeometry(poGeometry);
	}

	// 释放资源
	vecFeature.clear();
	vecGeometry.clear();

	Err = poDstLayer->CommitTransaction();
	Err = poDstLayer->SyncToDisk();

	GDALClose((GDALDatasetH)poSrcDS);
	GDALClose((GDALDatasetH)poDstDS);

	if (pFun != nullptr)
		pFun(1.0, "End cleaning", pArg);

	CPLDebug("INFO", "End cleaning: %f seconds.", FormatSpendTimeMin(start_time));
	return true;
}
