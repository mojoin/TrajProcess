/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: TrajProcessDlg.h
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
 * Copyright (c) 2024, 2024 CVOX All Rights Reserved.
 *****************************************************************************/

#pragma once
#include "ProgressDlg.h"
#include "TrajProcessThd.h"

#include <QtCore>
#include <QtGui>
#include <QtWidgets>

namespace Ui
{
	class TrajProcessDlg;
}

class TrajProcessDlg : public QDialog
{
	Q_OBJECT

public:
	TrajProcessDlg(QWidget* parent = Q_NULLPTR);
	~TrajProcessDlg();

private:
	void RecursiveScanDir(QDir& dir, QMap<QString, QString>& areaFiles, QMap<QString, QString>& trajFiles);
	void UpdateTableWidgetSrc(const QString& strSrcDir);
	void UpdateTableWidgetDst(const QString& strDstDir);
	bool GetBoundaryTableData(
	    QStringList& listTraj, QStringList& listArea, QStringList& listJson, QStringList& listClen,
	    QStringList& listBdry);

private slots:
	void slotButtonTraj();
	void slotButtonClean();
	void slotButtonFarm();
	void slotButtonSelect();
	void slotButtonExtract();

	void slotButtonIptTraj();
	void slotButtonOptBdry();

	void slotButtonOk();
	void slotButtonCancel();

	void slotProcessThreadStarted();
	void slotProcessThreadFinished();

	void slotBoundaryThreadStarted();
	void slotBoundaryThreadFinished();

private:
	Ui::TrajProcessDlg* ui;

	ProcessThread*  m_pProcessThread;
	BoundaryThread* m_pBoundaryThread;

	ProgressDlg* m_pProgressDlg;
};
