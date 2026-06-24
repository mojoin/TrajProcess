/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: TrajProcessThd.h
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

#pragma once

#include <QString>
#include <QThread>

class UIProgress;
class ProcessThread : public QThread
{
	Q_OBJECT

public:
	ProcessThread(UIProgress* pProgress, QObject* parent);
	~ProcessThread();

	void SetData(
	    const QString& strInputTraj, const QString& strOutputClean, const QString& strInputFarm,
	    const QString& strOutputSelect, const QString& strShpEncoding, bool bClean, bool bSelec, bool bBound,
	    double dfLengthThreshold, double dfAreaThreshold, double dfPercentThreshold, double dfRasterizeRes,
	    int nContinuosCount, bool bFolder, bool b1Layer, bool bVector, const QString& strOutputBound, bool bUseBuffer,
	    double dfBuffer, double dfAlpha);

	bool GetStatus();

private:
	bool Process();

protected:
	/**
	 * @brief     运行
	 * @Method    run
	 * @Returns   void
	 */
	virtual void run() override;

private:
	UIProgress* m_pProgress;
	bool        m_bStatus;

	QString m_strInputTraj;
	QString m_strOutputClean;
	QString m_strInputFarm;
	QString m_strOutputSelect;
	QString m_strOutputBound;
	QString m_strShpEncoding;
	bool    m_bClean;
	bool    m_bSelec;
	bool    m_bBound;
	double  m_dfLengthThreshold;
	double  m_dfAreaThreshold;
	double  m_dfPercentThreshold;
	double  m_dfRasterizeRes;
	int     m_nContinuosCount;
	bool    m_bFolder;
	bool    m_bOLayer;
	bool    m_bVector;
	bool    m_bUseBuffer;
	double  m_dfBuffer;
	double  m_dfAlpha;
	QString m_strMessage;
};

class BoundaryThread : public QThread
{
	Q_OBJECT
public:
	BoundaryThread(UIProgress* pProgress, QObject* parent);
	~BoundaryThread();

	void SetData(
	    const QStringList& strInputTraj, const QStringList& strInputArea, const QStringList& strOutputTraj,
	    const QStringList& strOutputClen, const QStringList& strOutputBdry, const QString strFormat,
	    double dfLengthThreshold, double dfAreaThreshold, double dfPercentThreshold, double dfRasterizeRes,
	    int nContinuosCount, double dfAlphaValue);

	bool GetStatus();

private:
	bool Process();

protected:
	/**
	 * @brief     运行
	 * @Method    run
	 * @Returns   void
	 */
	virtual void run() override;

private:
	UIProgress* m_pProgress;
	bool        m_bStatus;

	QStringList m_strInputTraj;
	QStringList m_strInputArea;
	QStringList m_strOutputTraj;
	QStringList m_strOutputClen;
	QStringList m_strOutputBdry;
	QString     m_strFormat = "GeoJson";

	double m_dfLengthThreshold;
	double m_dfAreaThreshold;
	double m_dfPercentThreshold;
	double m_dfRasterizeRes;
	int    m_nContinuosCount;
	double m_dfBuffer;
	double m_dfAlpha;

	QString m_strMessage;
};

/**
 * @brief     将UIProgress进度条转换为gdal能识别的进度条
 * @Method    AlgTermUIProgress
 * @param     dfComplete
 * @param     pszMessage
 * @param     pProgressArg
 * @Returns   int
 */
int AlgTermUIProgress(double dfComplete, const char* pszMessage, void* pProgressArg);
