#pragma once

#include "cpl_progress.h"
#include <string>

/// <summary>
/// 数据清洗
/// </summary>
/// <param name="pszSrcFile">清洗前数据路径</param>
/// <param name="pszDstFile">清洗后数据路径</param>
/// <returns></returns>
bool DataCleaning(
    const char* pszSrcFile, const char* pszDstFile, double dfLengthThreshold, double dfDensifyThreshold,
    int nContinuosCount, const char* pszFormat, const char* pszEncoding, GDALProgressFunc pFun = nullptr,
    void* pArg = nullptr);

bool SelectFarmLandFileVector(
    const char* pszTrajFile, const char* pszLandFile, const char* pszFarmFile, double dfAreaThreshold,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, GDALProgressFunc pFun = nullptr,
    void* pArg = nullptr);

bool SelectFarmLandFolderVector(
    const char* pszTrajFile, const char* pszLandDir, const char* pszFarmFile, double dfAreaThreshold,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, GDALProgressFunc pFun = nullptr,
    void* pArg = nullptr);

bool SelectFarmLandFileRaster(
    const char* pszTrajFile, const char* pszLandFile, const char* pszFarmFile, double dfRasterizeRes,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, bool bDebug = false,
    GDALProgressFunc pFun = nullptr, void* pArg = nullptr);

bool SelectFarmLandFolderRaster(
    const char* pszTrajFile, const char* pszLandDir, const char* pszFarmFile, double dfRasterizeRes,
    double dfPercentThreshold, const char* pszFormat, const char* pszEncoding, bool bOneLayer = false,
    GDALProgressFunc pFun = nullptr, void* pArg = nullptr);

bool ExtractPolygon(
    const char* pszTrajFile, const char* pszBdryFile, const char* pszFormat, bool bUseBuffer, double dfBufferDistance,
    double dfAlphaValue, const char* pszEncoding, GDALProgressFunc pFun = nullptr, void* pArg = nullptr);

// double dfAreaThreshold    = 15.0;   // m/m^2
// double dfLengthThreshold  = 100.0;  // m
// double dfPercentThreshold = 0.3;    // 筛选耕地图斑百分比
// double dfRasterizeRes     = 5.0;    // 删格化分辨率
// int    nContinuosCount    = 5;      // 连续点数阈值，判断是否为散点集，大于该值认为不是散点集
bool ExtractBoundary(
    char** papszTrajFiles, char** papszAreaFiles, char** papszJsonFiles, char** papszClenFiles, char** papszBdryFiles,
    double dfAreaThreshold = 15.0, double dfLengthThreshold = 100.0, int nContinuosCount = 5,
    double dfRasterizeRes = 5.0, double dfPercentThreshold = 0.3, double dfBuffer = 5.0, double dfAlpha = 1.5,
    const char* pszFormat = "ESRI Shapefile", GDALProgressFunc pFun = nullptr, void* pArg = nullptr);