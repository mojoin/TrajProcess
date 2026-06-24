#include "DataBoundaryCGAL.h"
#include "TrajCommon.h"
#include "TrajHeader.h"

#include "boost/property_tree/json_parser.hpp"
#include "boost/property_tree/ptree.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace pt = boost::property_tree;
using namespace std;

// 读取轨迹JSON文件，返回坐标点集合（使用boost::ptree）
vector<OGRPoint> readTrajectory(const string& filePath)
{
	vector<OGRPoint> points;
	pt::ptree        root;

	try
	{
		pt::read_json(filePath, root);
	}
	catch (const pt::json_parser_error& e)
	{
		cerr << "解析轨迹文件失败: " << e.what() << endl;
		return points;
	}

	// 遍历JSON数组中的每个点
	for (const auto& item : root)
	{
		try
		{
			// item.first是空字符串（数组元素无键），item.second是点对象
			double lng = item.second.get<double>("lng");
			double lat = item.second.get<double>("lat");
			points.emplace_back(lng, lat);
		}
		catch (const pt::ptree_error& e)
		{
			cerr << "解析轨迹点失败: " << e.what() << "，跳过该点" << endl;
			continue;
		}
	}

	return points;
}

// 读取面积JSON文件，返回属性信息（使用boost::ptree）
bool readAreaInfo(const string& filePath, double& area, string& pln, string& day)
{
	pt::ptree root;

	try
	{
		pt::read_json(filePath, root);
	}
	catch (const pt::json_parser_error& e)
	{
		cerr << "解析面积文件失败: " << e.what() << endl;
		return false;
	}

	try
	{
		// 获取数组中的第一个元素
		const pt::ptree& firstItem = root.begin()->second;
		area                       = firstItem.get<double>("area");
		pln                        = firstItem.get<string>("pln");
		day                        = firstItem.get<string>("day");
		return true;
	}
	catch (const pt::ptree_error& e)
	{
		cerr << "解析面积属性失败: " << e.what() << endl;
		return false;
	}
}

// 转换为GeoJSON（核心逻辑不变）
bool ConvertToGeoJSON(
    const string& traPath, const string& areaPath, const string& outputPath, const char* format = "GeoJSON")
{
	// 获取GeoJSON驱动
	GDALDriver* poDriver = GetGDALDriverManager()->GetDriverByName(format);
	if (poDriver == nullptr)
	{
		cerr << "无法获取GeoJSON驱动" << endl;
		return false;
	}

	// 创建输出数据源
	GDALDataset* poDS = poDriver->Create(outputPath.c_str(), 0, 0, 0, GDT_Unknown, nullptr);
	if (poDS == nullptr)
	{
		cerr << "无法创建输出文件: " << outputPath << endl;
		return false;
	}

	// 定义空间参考(WGS84)
	OGRSpatialReference oSRS;
	oSRS.SetWellKnownGeogCS("WGS84");

	// 创建图层
	OGRLayer* poLayer = poDS->CreateLayer("trajectory", &oSRS, wkbLineString, nullptr);
	if (poLayer == nullptr)
	{
		cerr << "无法创建图层" << endl;
		GDALClose(poDS);
		return false;
	}

	// 添加属性字段
	OGRFieldDefn oAreaField("area", OFTReal);
	oAreaField.SetWidth(10);
	oAreaField.SetPrecision(3);
	if (poLayer->CreateField(&oAreaField) != OGRERR_NONE)
	{
		cerr << "无法创建area字段" << endl;
		GDALClose(poDS);
		return false;
	}

	OGRFieldDefn oPlnField("pln", OFTString);
	oPlnField.SetWidth(20);
	if (poLayer->CreateField(&oPlnField) != OGRERR_NONE)
	{
		cerr << "无法创建pln字段" << endl;
		GDALClose(poDS);
		return false;
	}

	OGRFieldDefn oDayField("day", OFTString);
	oDayField.SetWidth(10);
	if (poLayer->CreateField(&oDayField) != OGRERR_NONE)
	{
		cerr << "无法创建day字段" << endl;
		GDALClose(poDS);
		return false;
	}

	// 读取数据
	vector<OGRPoint> points = readTrajectory(traPath);
	if (points.size() < 2)
	{
		cerr << "轨迹点数量不足（至少需要2个点），无法创建线要素" << endl;
		GDALClose(poDS);
		return false;
	}

	double area;
	string pln, day;
	if (!readAreaInfo(areaPath, area, pln, day))
	{
		GDALClose(poDS);
		return false;
	}

	// 创建线要素
	OGRFeature*   poFeature = OGRFeature::CreateFeature(poLayer->GetLayerDefn());
	OGRLineString line;
	for (const auto& point : points)
	{
		line.addPoint(&point);
	}
	poFeature->SetGeometry(&line);

	// 设置属性
	poFeature->SetField("area", area);
	poFeature->SetField("pln", pln.c_str());
	poFeature->SetField("day", day.c_str());

	// 添加要素到图层
	if (poLayer->CreateFeature(poFeature) != OGRERR_NONE)
	{
		cerr << "无法添加要素到图层" << endl;
		OGRFeature::DestroyFeature(poFeature);
		GDALClose(poDS);
		return false;
	}

	// 清理资源
	OGRFeature::DestroyFeature(poFeature);
	GDALClose(poDS);

	cout << "转换完成，输出文件: " << outputPath << endl;
	return true;
}

OGRGeometry*
ConstructPolygon(OGRGeometry* poGeometry, bool bDegree, bool useBuffer, double bufferDistance, double alphaValue)
{
	if (useBuffer)
	{
		double dfBuffer = bufferDistance;
		if (bDegree)
			dfBuffer /= g_dfScale;

		// ========== 方法1：缓冲区实现线转面 ==========
		// 对轨迹线创建缓冲区（生成面）
		OGRGeometry* poBuffer = poGeometry->Buffer(dfBuffer, 30);  // 30为缓冲区分段数
		if (poBuffer == nullptr)
			return nullptr;

		auto eGeomType = wkbFlatten(poBuffer->getGeometryType());
		if (eGeomType == wkbPolygon || eGeomType == wkbMultiPolygon)
			return poBuffer;

		OGRGeometryFactory::destroyGeometry(poBuffer);
		return nullptr;
	}
	else
	{
		double step = 2.0;
		if (bDegree)
			step /= g_dfScale;

		// ========== 方法2：Alpha-Shape算法线转面 ==========
		std::vector<Point_2> points;

		auto* poLine  = (OGRLineString*)poGeometry;
		int   nPoints = poLine->getNumPoints();
#ifdef USE_ORI_POINT
		// 使用原始点
		for (int i = 0; i < nPoints; ++i)
		{
			points.emplace_back(poLine->getX(i), poLine->getY(i));
		}
#else
		// 使用插值点
		for (int i = 0; i < nPoints - 1; ++i)
		{
			IntersectPoints(poLine->getX(i), poLine->getY(i), poLine->getX(i + 1), poLine->getY(i + 1), step, points);
		}
		points.emplace_back(poLine->getX(nPoints - 1), poLine->getY(nPoints - 1));  // 将最后一个点加入
#endif

		// Alpha-Shape生成面
		return AlphaShapeToPolygon(points, bDegree, alphaValue);
	}
}

//  结合gdal库实现轨迹线生成面的方法
bool ExtractPolygon(
    const char* pszTrajFile, const char* pszBdryFile, const char* pszFormat, bool bUseBuffer, double dfBufferDistance,
    double dfAlphaValue, const char* pszEncoding, GDALProgressFunc pFun, void* pArg)
{
	CPLDebug("INFO", "Start extract boundary ...");
	auto start_time = std::chrono::steady_clock::now();

	if (pFun != nullptr)
		pFun(0.0, "Start extract boundary ...", pArg);

	// 打开输入矢量文件
	GDALDataset* poSrcDS = (GDALDataset*)GDALOpenEx(pszTrajFile, GDAL_OF_VECTOR, nullptr, nullptr, nullptr);
	if (poSrcDS == nullptr)
	{
		printf("无法打开输入文件: %s\n", pszTrajFile);
		return false;
	}

	// 获取第一个图层（假设轨迹线在第一个图层）
	OGRLayer* poSrcLayer = poSrcDS->GetLayer(0);
	if (poSrcLayer == nullptr)
	{
		printf("无法获取输入图层\n");
		GDALClose(poSrcDS);
		return false;
	}

	auto eGeomType = wkbFlatten(poSrcLayer->GetGeomType());
	if (eGeomType != wkbLineString && eGeomType != wkbMultiLineString)
	{
		printf("输入图层类型不是线图层\n");
		GDALClose(poSrcDS);
		return false;
	}

	if (poSrcLayer->GetFeatureCount() <= 0)
	{
		printf("输入图层中没有要素\n");
		GDALClose(poSrcDS);
		return false;
	}

	// 获取输入图层的空间参考
	OGRSpatialReference* poSRS = poSrcLayer->GetSpatialRef();
	if (poSRS == nullptr)
	{
		printf("输入图层无空间参考，默认使用WGS84\n");
		poSRS = new OGRSpatialReference();
		poSRS->SetWellKnownGeogCS("WGS84");
	}

	// 创建输出矢量文件
	GDALDriver* poDriver = GetGDALDriverManager()->GetDriverByName(pszFormat);
	if (poDriver == nullptr)
	{
		printf("不支持的输出格式: %s\n", pszFormat);
		GDALClose(poSrcDS);
		return false;
	}

	// 删除已存在的输出文件
	if (poDriver->Delete(pszBdryFile) != CE_None)
	{
		printf("删除已有输出文件失败\n");
	}

	// 创建输出数据集
	GDALDataset* poDstDS = poDriver->Create(pszBdryFile, 0, 0, 0, GDT_Unknown, nullptr);
	if (poDstDS == nullptr)
	{
		printf("无法创建输出文件: %s\n", pszBdryFile);
		GDALClose(poSrcDS);
		return false;
	}

	auto   pszDstName   = poSrcLayer->GetName();
	char** papszOptions = nullptr;
	if (EQUAL(pszFormat, "ESRI Shapefile"))
		papszOptions = CSLAddNameValue(papszOptions, "ENCODING", pszEncoding != nullptr ? pszEncoding : "UTF-8");

	// 创建输出图层（面要素）
	OGRLayer* poDstLayer = poDstDS->CreateLayer(pszDstName, poSRS, wkbPolygon, papszOptions);
	if (poDstLayer == nullptr)
	{
		printf("无法创建输出图层\n");
		GDALClose(poSrcDS);
		GDALClose(poDstDS);
		return false;
	}

	OGRFeatureDefn* poFeatureDefn = poSrcLayer->GetLayerDefn();
	for (int i = 0; i < poFeatureDefn->GetFieldCount(); i++)
	{
		auto poFieldDefn = poFeatureDefn->GetFieldDefn(i);
		poDstLayer->CreateField(poFieldDefn);
	}

	bool bDegree = poSRS->IsGeographic();

	// 读取数据
	CPLDebug("INFO", "Reading features form %s...", pszTrajFile);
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

	CPLDebug("INFO", "Extracting features...");
	if (pFun != nullptr)
		pFun(0.0, "Extracting features ...", pArg);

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

		OGRFeature*  poFeature  = vecFeature[idx];
		OGRGeometry* poGeometry = poFeature->GetGeometryRef();
		if (poGeometry == nullptr)
			continue;

		eGeomType = wkbFlatten(poGeometry->getGeometryType());
		if (eGeomType != wkbLineString && eGeomType != wkbMultiLineString)
		{
			printf("要素非线类型，跳过\n");
			OGRFeature::DestroyFeature(poSrcFeature);
			continue;
		}

		OGRGeometry* poPolygon = ConstructPolygon(poGeometry, bDegree, bUseBuffer, dfBufferDistance, dfAlphaValue);
		if (poPolygon == nullptr)
		{
			printf("生成面失败\n");
			OGRFeature::DestroyFeature(poSrcFeature);
			continue;
		}

		vecGeometry[idx] = poPolygon;
	}

	// 保存数据
	CPLDebug("INFO", "Saving features to %s...", pszBdryFile);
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

		poFeature->SetGeometry(poGeometry);
		poFeature->SetFID(nFID++);
		if (poDstLayer->CreateFeature(poFeature) != OGRERR_NONE)
			CPLDebug("INFO", "Failed to create feature: %ld/%ld", idx, nFeatureCount);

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
		pFun(1.0, "End extract boundary", pArg);

	CPLDebug("INFO", "End extract boundary: %f seconds.", FormatSpendTimeMin(start_time));
	return true;
}

bool ExtractBoundary(
    char** papszTrajFiles, char** papszAreaFiles, char** papszJsonFiles, char** papszClenFiles, char** papszBdryFiles,
    double dfAreaThreshold, double dfLengthThreshold, int nContinuosCount, double dfRasterizeRes,
    double dfPercentThreshold, double dfBuffer, double dfAlpha, const char* pszFormat, GDALProgressFunc pFun,
    void* pArg)
{
	int nTrajFiles = CSLCount(papszTrajFiles);
	int nAreaFiles = CSLCount(papszAreaFiles);
	int nJsonFiles = CSLCount(papszJsonFiles);
	int nClenFiles = CSLCount(papszClenFiles);
	int nBdryFiles = CSLCount(papszBdryFiles);
	if (nTrajFiles != nAreaFiles || nTrajFiles != nJsonFiles || nTrajFiles != nClenFiles || nTrajFiles != nBdryFiles)
	{
		CPLDebug("ERROR", "输入文件数量不匹配");
		return false;
	}

	bool useBuffer = fabs(dfBuffer) > DBL_EPSILON;

	for (int i = 0; i < nTrajFiles; i++)
	{
		string trajPath = papszTrajFiles[i];
		string areaPath = papszAreaFiles[i];
		string jsonPath = papszJsonFiles[i];
		string clenPath = papszClenFiles[i];
		string bdryPath = papszBdryFiles[i];

		CPLDebug("INFO", "正在转为GeoJson文件: %s 和 %s", trajPath.c_str(), areaPath.c_str());
		if (!ConvertToGeoJSON(trajPath, areaPath, jsonPath, pszFormat))
		{
			CPLDebug("ERROR", "转为GeoJson文件失败: %s 和 %s", trajPath.c_str(), areaPath.c_str());
			continue;
		}

		CPLDebug("INFO", "正在清洗数据: %s -> %s", jsonPath.c_str(), clenPath.c_str());
		if (!DataCleaning(
		        jsonPath.c_str(), clenPath.c_str(), dfLengthThreshold, dfAreaThreshold, nContinuosCount, pszFormat,
		        "UTF-8"))
		{
			CPLDebug("ERROR", "清洗数据失败: %s 和 %s", jsonPath.c_str(), clenPath.c_str());
			continue;
		}

		CPLDebug("INFO", "正在提取地块: %s -> %s", clenPath.c_str(), bdryPath.c_str());
		if (!ExtractPolygon(clenPath.c_str(), bdryPath.c_str(), pszFormat, useBuffer, dfBuffer, dfAlpha, "UTF-8"))
		{
			CPLDebug("ERROR", "提取地块失败: %s 和 %s", clenPath.c_str(), bdryPath.c_str());
			continue;
		}

		if (pFun != nullptr)
		{
			double dfProgress = static_cast<double>(i + 1) / nTrajFiles;
			if (pFun(dfProgress, nullptr, pArg) == FALSE)
			{
				CPLDebug("INFO", "用户中止处理");
				return false;
			}
		}
	}

	return true;
}