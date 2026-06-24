/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: ProgressDlg.cpp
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

#include "ProgressDlg.h"

#include "ui_ProgressDlg.h"

#include <QCloseEvent>
#include <QMessageBox>

inline void TimeFormat(const QDateTime& dtStart, QString& strTitle)
{
	QStringList strList = strTitle.split("	");

	QDateTime dtEnd = QDateTime::currentDateTime();  // 获取计算结束时间

	int iTime = dtStart.secsTo(dtEnd);
	if (iTime < 1.0)
		iTime = 1.0;

	int iHours   = iTime / 3600;
	int iMinutes = (iTime - iHours * 3600) / 60;
	int iSeconds = iTime - iHours * 3600 - iMinutes * 60;

	QString strTimes = QString("[%1:%2:%3]")
	                       .arg(iHours, 2, 10, QLatin1Char('0'))
	                       .arg(iMinutes, 2, 10, QLatin1Char('0'))
	                       .arg(iSeconds, 2, 10, QLatin1Char('0'));

	strTitle = strList[0] + "	" + strTimes;
}

UIProgress::UIProgress(QObject* pParent)
    : QObject(pParent)
    , m_nLastPosition(-1)
    , m_dfMin(0.0)
    , m_dfMax(0.0)
{
}

UIProgress::~UIProgress() {}

void UIProgress::SetPosition(const double dPosition)
{
	m_dPosition   = dPosition;
	int nPosition = std::max(std::min(dPosition * 100, 100.0), 0.0);

	if (m_nLastPosition == nPosition)
	{
		return;
	}
	m_nLastPosition = nPosition;

	emit positionChanged(nPosition);
}

void UIProgress::SetMessage(const std::string& strMsg)
{
	emit messageChanged(QString::fromStdString(strMsg));
}

void UIProgress::SetMessageQStr(const QString& strMsg)
{
	emit messageChanged(strMsg);
}

void UIProgress::Reset()
{
	m_nLastPosition = -1;
	IProgress::Reset();
	SetPosition(0.0);
	SetMessage("");
}

void UIProgress::SetStyle(bool bMarquee)
{
	emit styleChanged(bMarquee);
}

void UIProgress::SetRange(double dfMin, double dfMax)
{
	m_dfMin = dfMin;
	m_dfMax = dfMax;
}

ProgressDlg::ProgressDlg(QWidget* parent)
    : QDialog(parent, Qt::WindowTitleHint)
    , m_pUI(nullptr)
    , m_pProgress(nullptr)
    , m_pTimer(nullptr)
{
	m_pUI = new Ui::ProgressDlg();
	m_pUI->setupUi(this);
	setFixedSize(size());
	m_pTimer = new QTimer(this);
	connect(m_pTimer, SIGNAL(timeout()), this, SLOT(slotTimeUpdate()));
}

ProgressDlg::~ProgressDlg()
{
	if (m_pTimer != nullptr)
	{
		delete m_pTimer;
		m_pTimer = nullptr;
	}

	if (m_pUI != nullptr)
	{
		delete m_pUI;
		m_pUI = nullptr;
	}
}

void ProgressDlg::SetProgress(UIProgress* pProgress)
{
	Disconnect();
	if (pProgress != nullptr)
	{
		m_pProgress = pProgress;
	}
	else
	{
		if (m_pProgress != nullptr)
		{
			delete m_pProgress;
			m_pProgress = nullptr;
		}
		m_pProgress = new UIProgress(this);
	}
	Connect();
}

UIProgress* ProgressDlg::GetProgress()
{
	return m_pProgress;
}

void ProgressDlg::Reset()
{
	m_pUI->progressBar->setMinimum(0);
	m_pUI->progressBar->setMaximum(100);
	m_pUI->pushButtonCancel->setEnabled(true);
	m_pUI->pushButtonCancel->setVisible(true);
	m_pUI->progressBar->setValue(0);
	m_pUI->labelMessage->setText("");

	m_pProgress->Reset();

	m_pTimer->stop();
	m_StartTime = QDateTime::currentDateTime();
}

void ProgressDlg::ProcessStateChanged(const QString& strInfo, const int nValue)
{
	m_pUI->labelMessage->setText(strInfo);
	m_pUI->progressBar->setValue(nValue);
}

void ProgressDlg::SetProcessStateInfo(const QString& strInfo)
{
	m_pUI->labelMessage->setText(strInfo);
}

void ProgressDlg::SetCancelButtonVisible(bool bVisible)
{
	m_pUI->pushButtonCancel->setVisible(bVisible);
}

QString ProgressDlg::GetTime()
{
	QString strTime(tr("Elapsed Time:	"));
	TimeFormat(m_StartTime, strTime);
	return strTime;
}

void ProgressDlg::SetStyle(bool bMarquee)
{
	if (bMarquee)
	{
		m_pUI->progressBar->setMinimum(0);
		m_pUI->progressBar->setMaximum(0);
	}
	else
	{
		m_pUI->progressBar->setMinimum(0);
		m_pUI->progressBar->setMaximum(100);
	}
}

void ProgressDlg::slotButtonCancelClicked()
{
	auto question = QMessageBox::question(
	    this, tr("Information"), tr("Do you want to cancel the processing?"), QMessageBox::Yes | QMessageBox::No,
	    QMessageBox::No);
	if (question == QMessageBox::No)
		return;

	if (!m_pProgress->IsCanceled())
	{
		m_pProgress->SetCancel();
		m_pUI->pushButtonCancel->setEnabled(false);
	}

	if (m_pTimer != nullptr)
		m_pTimer->stop();
}

void ProgressDlg::Connect()
{
	if (m_pProgress)
	{
		connect(m_pProgress, SIGNAL(positionChanged(int)), m_pUI->progressBar, SLOT(setValue(int)));
		connect(
		    m_pProgress, SIGNAL(messageChanged(const QString&)), m_pUI->labelMessage, SLOT(setText(const QString&)));
		connect(m_pProgress, SIGNAL(styleChanged(bool)), this, SLOT(SetStyle(bool)));
		connect(m_pUI->pushButtonCancel, SIGNAL(clicked()), this, SLOT(slotButtonCancelClicked()));
	}
}

void ProgressDlg::Disconnect()
{
	if (m_pProgress)
	{
		disconnect(m_pProgress, SIGNAL(positionChanged(int)), m_pUI->progressBar, SLOT(setValue(int)));
		disconnect(
		    m_pProgress, SIGNAL(messageChanged(const QString&)), m_pUI->labelMessage, SLOT(setText(const QString&)));
		disconnect(m_pProgress, SIGNAL(styleChanged(bool)), this, SLOT(SetStyle(bool)));
		disconnect(m_pUI->pushButtonCancel, SIGNAL(clicked()), this, SLOT(slotButtonCancelClicked()));
	}
}

void ProgressDlg::keyPressEvent(QKeyEvent* event)
{
	if (event->key() == Qt::Key_Escape)
		return;

	QDialog::keyPressEvent(event);
}

void ProgressDlg::closeEvent(QCloseEvent*)
{
	m_pTimer->stop();
	QWidget::hide();
}

void ProgressDlg::hide()
{
	m_pTimer->stop();
	QWidget::hide();
}

void ProgressDlg::show()
{
	m_pTimer->stop();
	m_StartTime = QDateTime::currentDateTime();
	m_pTimer->start(1000);

	QString strTitle = windowTitle();
	TimeFormat(m_StartTime, strTitle);
	setWindowTitle(strTitle);

	return QWidget::show();
}

int ProgressDlg::exec()
{
	m_pTimer->stop();
	m_StartTime = QDateTime::currentDateTime();
	m_pTimer->start(1000);

	QString strTitle = windowTitle();
	TimeFormat(m_StartTime, strTitle);
	setWindowTitle(strTitle);

	return QDialog::exec();
}

void ProgressDlg::slotTimeUpdate()
{
	QString strTitle = windowTitle();
	TimeFormat(m_StartTime, strTitle);
	setWindowTitle(strTitle);

	if (m_pUI->labelMessage->text().isEmpty())
		m_pUI->labelMessage->setText(tr("Processing..."));
}
