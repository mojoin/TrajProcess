/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: TrajProcessThd.cpp
 * Namespace:
 * Version:
 * CreateTime:
 * Description:
 * Author:
 *
 ******************************************************************************
 * Modify:
 * ModifyTime:
 * Modifer:
 * Description:
 *
 ******************************************************************************
 * Copyright (c) 2020, 2021 CVOX All Rights Reserved.
 *****************************************************************************/

#include "TrajProcessThd.h"
#include "ProgressDlg.h"
#include "TrajHeader.h"

#include "cpl_error.h"
#include "cpl_string.h"

#include <algorithm>
#include <float.h>

int AlgTermUIProgress(double dfComplete, const char* pszMessage, void* pProgressArg)
{
	if (pProgressArg == nullptr)
		return TRUE;

	UIProgress* pUIProgress = static_cast<UIProgress*>(pProgressArg);

	if (pUIProgress->IsCanceled())
		return FALSE;

	if (dfComplete >= 0)
		pUIProgress->SetPosition(dfComplete);

	if (pszMessage != nullptr && pszMessage[0] != '\0')
		pUIProgress->SetMessage(pszMessage);

	return TRUE;
}

const char* GetOutputFormat(const QString& strFileName)
{
	const char* pszFormat = "ESRI Shapefile";
	if (strFileName.endsWith("gdb"))
	{
		// 输出gdb有两个驱动，一个是gdal内置的OpenFileGDB一个是ESRI的FileGDB
		// pszFormat = "FileGDB";
		pszFormat = "OpenFileGDB";
	}
	else if (strFileName.endsWith("gpkg"))
	{
		pszFormat = "GPKG";
	}

	return pszFormat;
}

ProcessThread::ProcessThread(UIProgress* pProgress, QObject* parent)
    : QThread(parent)
    , m_pProgress(pProgress)
    , m_bStatus(false)
{
}

ProcessThread::~ProcessThread()
{
	requestInterruption();
	quit();
	wait();
}

void ProcessThread::SetData(
    const QString& strInputTraj, const QString& strOutputClean, const QString& strInputFarm,
    const QString& strOutputSelect, const QString& strShpEncoding, bool bClean, bool bSelec, bool bBound,
    double dfLengthThreshold, double dfAreaThreshold, double dfPercentThreshold, double dfRasterizeRes,
    int nContinuosCount, bool bFolder, bool b1Layer, bool bVector, const QString& strOutputBound, bool bUseBuffer,
    double dfBuffer, double dfAlpha)
{
	m_strInputTraj       = strInputTraj;
	m_strOutputClean     = strOutputClean;
	m_strInputFarm       = strInputFarm;
	m_strOutputSelect    = strOutputSelect;
	m_strOutputBound     = strOutputBound;
	m_strShpEncoding     = strShpEncoding;
	m_bClean             = bClean;
	m_bSelec             = bSelec;
	m_bBound             = bBound;
	m_dfLengthThreshold  = dfLengthThreshold;
	m_dfAreaThreshold    = dfAreaThreshold;
	m_dfPercentThreshold = dfPercentThreshold;
	m_dfRasterizeRes     = dfRasterizeRes;
	m_nContinuosCount    = nContinuosCount;
	m_bFolder            = bFolder;
	m_bOLayer            = b1Layer;
	m_bVector            = bVector;
	m_bUseBuffer         = bUseBuffer;
	m_dfBuffer           = dfBuffer;
	m_dfAlpha            = dfAlpha;
}

bool ProcessThread::GetStatus()
{
	return m_bStatus;
}

void ProcessThread::run()
{
	m_pProgress->SetMessageQStr(tr("Data Processing..."));
	m_bStatus = Process();
}

bool ProcessThread::Process()
{
	std::string strTrajFile  = m_strInputTraj.toStdString();
	std::string strClenFile  = m_strOutputClean.toStdString();
	std::string strFarmFile  = m_strOutputSelect.toStdString();
	std::string strBoundFile = m_strOutputBound.toStdString();
	std::string strLandFile  = m_strInputFarm.toStdString();
	std::string strLandDir   = m_strInputFarm.toStdString();
	std::string strEncoding  = m_strShpEncoding.toStdString();

	if (m_bFolder)
		strLandFile.clear();
	else
		strLandDir.clear();

	const char* pszEncoding = nullptr;
	if (!strEncoding.empty())
		pszEncoding = strEncoding.c_str();

	std::string strSrcFile = strTrajFile;
	if (!strClenFile.empty())
	{
		CPLDebug("INFO", "Starting Data cleaning...");
		const char* pszFormat = GetOutputFormat(m_strOutputClean);

		if (DataCleaning(
		        strTrajFile.c_str(), strClenFile.c_str(), m_dfLengthThreshold, m_dfAreaThreshold, m_nContinuosCount,
		        pszFormat, pszEncoding, AlgTermUIProgress, m_pProgress))
		{
			strSrcFile = std::move(strClenFile);
			CPLDebug("INFO", "Data cleaning DONE.");
		}
		else
		{
			CPLDebug("INFO", "Data cleaning FAILED.");
			return false;
		}

		if (m_bClean && (!m_bSelec && !m_bBound))  // 只做清洗时
		{
			CPLDebug("INFO", "Process DONE.");
			return true;
		}
	}

	if (!strLandDir.empty() && !strLandFile.empty())
	{
		m_strMessage =
		    tr("WARNNING: Simultaneously inputted farmland file and farmland folder, ignored farmland file, used "
		       "farmland folder for processing.");
		strLandFile.clear();
	}

	if (!strLandFile.empty())
	{
		CPLDebug("INFO", "Starting process status use FILE ...");
		const char* pszFormat = GetOutputFormat(m_strOutputSelect);

		bool flag = false;
		if (m_bVector)
			flag = SelectFarmLandFileVector(
			    strSrcFile.c_str(), strLandFile.c_str(), strFarmFile.c_str(), m_dfAreaThreshold, m_dfPercentThreshold,
			    pszFormat, pszEncoding, AlgTermUIProgress, m_pProgress);
		else
			flag = SelectFarmLandFileRaster(
			    strSrcFile.c_str(), strLandFile.c_str(), strFarmFile.c_str(), m_dfRasterizeRes, m_dfPercentThreshold,
			    pszFormat, pszEncoding, false, AlgTermUIProgress, m_pProgress);

		if (flag)
		{
			m_strMessage = tr("Process DONE.");
			return true;
		}
		else
		{
			m_strMessage = tr("Process FAILED.");
			return false;
		}
	}

	if (!strLandDir.empty())
	{
		CPLDebug("INFO", "Starting process status use FOLDER ...");
		bool        flag      = false;
		const char* pszFormat = GetOutputFormat(m_strOutputSelect);

		if (m_bVector)
			flag = SelectFarmLandFolderVector(
			    strSrcFile.c_str(), strLandDir.c_str(), strFarmFile.c_str(), m_dfAreaThreshold, m_dfPercentThreshold,
			    pszFormat, pszEncoding, AlgTermUIProgress, m_pProgress);
		else
			flag = SelectFarmLandFolderRaster(
			    strSrcFile.c_str(), strLandDir.c_str(), strFarmFile.c_str(), m_dfRasterizeRes, m_dfPercentThreshold,
			    pszFormat, pszEncoding, m_bOLayer, AlgTermUIProgress, m_pProgress);

		if (flag)
		{
			m_strMessage = tr("Process DONE.");
			return true;
		}
		else
		{
			m_strMessage = tr("Process FAILED.");
			return false;
		}
	}

	if (!strBoundFile.empty())
	{
		CPLDebug("INFO", "Starting extract boundary file ...");

		const char* pszFormat = GetOutputFormat(m_strOutputBound);

		bool flag = ExtractPolygon(
		    strSrcFile.c_str(), strBoundFile.c_str(), pszFormat, m_bUseBuffer, m_dfBuffer, m_dfAlpha, pszEncoding,
		    AlgTermUIProgress, m_pProgress);
		if (flag)
		{
			m_strMessage = tr("Process DONE.");
			return true;
		}
		else
		{
			m_strMessage = tr("Process FAILED.");
			return false;
		}
	}

	return false;
}

BoundaryThread::BoundaryThread(UIProgress* pProgress, QObject* parent)
    : QThread(parent)
    , m_pProgress(pProgress)
    , m_bStatus(false)
{
}

BoundaryThread::~BoundaryThread()
{
	requestInterruption();
	quit();
	wait();
}

void BoundaryThread::SetData(
    const QStringList& strInputTraj, const QStringList& strInputArea, const QStringList& strOutputTraj,
    const QStringList& strOutputClen, const QStringList& strOutputBdry, const QString strFormat,
    double dfLengthThreshold, double dfAreaThreshold, double dfPercentThreshold, double dfRasterizeRes,
    int nContinuosCount, double dfAlphaValue)
{
	m_strInputTraj  = strInputTraj;
	m_strInputArea  = strInputArea;
	m_strOutputTraj = strOutputTraj;
	m_strOutputClen = strOutputClen;
	m_strOutputBdry = strOutputBdry;
	m_strFormat     = strFormat;

	m_dfLengthThreshold  = dfLengthThreshold;
	m_dfAreaThreshold    = dfAreaThreshold;
	m_dfPercentThreshold = dfPercentThreshold;
	m_dfRasterizeRes     = dfRasterizeRes;
	m_nContinuosCount    = nContinuosCount;

	m_dfBuffer = dfRasterizeRes;
	m_dfAlpha  = dfAlphaValue;
}

bool BoundaryThread::GetStatus()
{
	return m_bStatus;
}

void BoundaryThread::run()
{
	m_pProgress->SetMessageQStr(tr("Boundary Extraction..."));
	m_bStatus = Process();
}

bool BoundaryThread::Process()
{
	// 将QStringList转换为char**
	auto ConstructFileList = [](const QStringList& strList) -> char**
	{
		char** papszFiles = nullptr;
		for (const QString& strFile : strList)
		{
			papszFiles = CSLAddString(papszFiles, strFile.toStdString().c_str());
		}
		return papszFiles;
	};

	char** papszTrajFiles = ConstructFileList(m_strInputTraj);
	char** papszAreaFiles = ConstructFileList(m_strInputArea);
	char** papszJsonFiles = ConstructFileList(m_strOutputTraj);
	char** papszClenFiles = ConstructFileList(m_strOutputClen);
	char** papszBdryFiles = ConstructFileList(m_strOutputBdry);

	CPLDebug("INFO", "Starting Boundary Extraction...");

	auto strFormat = m_strFormat.toStdString();
	bool bFlag     = ExtractBoundary(
        papszTrajFiles, papszAreaFiles, papszJsonFiles, papszClenFiles, papszBdryFiles, m_dfAreaThreshold,
        m_dfLengthThreshold, m_nContinuosCount, m_dfRasterizeRes, m_dfPercentThreshold, m_dfBuffer, m_dfAlpha,
        strFormat.c_str(), AlgTermUIProgress, m_pProgress);

	CSLDestroy(papszTrajFiles);
	CSLDestroy(papszAreaFiles);
	CSLDestroy(papszJsonFiles);
	CSLDestroy(papszClenFiles);
	CSLDestroy(papszBdryFiles);

	if (bFlag)
	{
		CPLDebug("INFO", "Boundary Extraction DONE.");
		return true;
	}
	// else
	{
		CPLDebug("INFO", "Boundary Extraction FAILED.");
		return false;
	}
}
