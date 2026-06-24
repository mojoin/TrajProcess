/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: ProgressDlg.h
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

#include "IProgress.h"

#include <QDateTime>
#include <QDialog>
#include <QObject>
#include <QTimer>

namespace Ui
{
	class ProgressDlg;
}

class UIProgress : public QObject, public IProgress
{
	Q_OBJECT

public:
	UIProgress(QObject* pParent = nullptr);
	~UIProgress();

	virtual void SetPosition(const double dPosition) override;

	virtual void SetMessage(const std::string& strMsg) override;

	virtual void SetMessageQStr(const QString& strMsg);

	virtual void Reset() override;

	virtual void SetStyle(bool bMarquee) override;

	void SetRange(double dfMin, double dfMax);

Q_SIGNALS:

	void positionChanged(int nPosition);

	void messageChanged(const QString& qMsg);

	void styleChanged(bool bMarquee);

private:
	int m_nLastPosition;

	double m_dfMin;
	double m_dfMax;
};

class ProgressDlg : public QDialog
{
	Q_OBJECT

public:
	ProgressDlg(QWidget* parent = Q_NULLPTR);
	~ProgressDlg();

	/**
	 * @brief		设置进度条，该函数仅可调用一次
	 * @Method		SetProgress
	 * @param		pProgress
	 * @Returns		void
	 */
	void SetProgress(UIProgress* pProgress = nullptr);

	/**
	 * @brief		获取进度条，该函数可以调用很多次
	 * @Method		GetProgress
	 * @Returns		UIProgress *
	 */
	UIProgress* GetProgress();

	/**
	 * @brief		重置
	 * @Method		Rest
	 * @Returns		void
	 */
	void Reset();

	void ProcessStateChanged(const QString& strInfo, const int nValue);

	void SetProcessStateInfo(const QString& strInfo);

	// 设置取消按钮可见性
	void SetCancelButtonVisible(bool bVisible);

	QString GetTime();

public Q_SLOTS:
	/**
	 * @brief		设置风格
	 * @Method		SetStyle
	 * @param		bMarquee, true表示一直运行的状态
	 * @Returns		void
	 */
	void SetStyle(bool bMarquee);

	void hide();

	void show();

	virtual int exec() override;

protected:
	virtual void keyPressEvent(QKeyEvent* event) override;
	virtual void closeEvent(QCloseEvent*) override;

private Q_SLOTS:
	void slotButtonCancelClicked();
	void slotTimeUpdate();

private:
	void Connect();

	void Disconnect();

private:
	Ui::ProgressDlg* m_pUI;

	UIProgress* m_pProgress;

	// 开始时间
	QDateTime m_StartTime;

	// 计时器
	QTimer* m_pTimer;
};
