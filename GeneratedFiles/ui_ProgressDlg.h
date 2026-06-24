/********************************************************************************
** Form generated from reading UI file 'ProgressDlg.ui'
**
** Created by: Qt User Interface Compiler version 5.12.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_PROGRESSDLG_H
#define UI_PROGRESSDLG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QDialog>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>

QT_BEGIN_NAMESPACE

class Ui_ProgressDlg
{
public:
    QGridLayout *gridLayout;
    QLabel *labelProgress;
    QProgressBar *progressBar;
    QLabel *labelInfo;
    QLabel *labelMessage;
    QPushButton *pushButtonCancel;

    void setupUi(QDialog *ProgressDlg)
    {
        if (ProgressDlg->objectName().isEmpty())
            ProgressDlg->setObjectName(QString::fromUtf8("ProgressDlg"));
        ProgressDlg->resize(551, 74);
        QSizePolicy sizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
        sizePolicy.setHorizontalStretch(0);
        sizePolicy.setVerticalStretch(0);
        sizePolicy.setHeightForWidth(ProgressDlg->sizePolicy().hasHeightForWidth());
        ProgressDlg->setSizePolicy(sizePolicy);
        gridLayout = new QGridLayout(ProgressDlg);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        labelProgress = new QLabel(ProgressDlg);
        labelProgress->setObjectName(QString::fromUtf8("labelProgress"));
        labelProgress->setMinimumSize(QSize(0, 25));

        gridLayout->addWidget(labelProgress, 0, 0, 1, 1);

        progressBar = new QProgressBar(ProgressDlg);
        progressBar->setObjectName(QString::fromUtf8("progressBar"));
        progressBar->setMinimumSize(QSize(0, 25));
        progressBar->setStyleSheet(QString::fromUtf8("text-align: center;"));
        progressBar->setValue(0);
        progressBar->setInvertedAppearance(false);
        progressBar->setTextDirection(QProgressBar::TopToBottom);

        gridLayout->addWidget(progressBar, 0, 1, 1, 2);

        labelInfo = new QLabel(ProgressDlg);
        labelInfo->setObjectName(QString::fromUtf8("labelInfo"));
        labelInfo->setMinimumSize(QSize(0, 25));

        gridLayout->addWidget(labelInfo, 1, 0, 1, 1);

        labelMessage = new QLabel(ProgressDlg);
        labelMessage->setObjectName(QString::fromUtf8("labelMessage"));
        labelMessage->setMinimumSize(QSize(0, 25));

        gridLayout->addWidget(labelMessage, 1, 1, 1, 1);

        pushButtonCancel = new QPushButton(ProgressDlg);
        pushButtonCancel->setObjectName(QString::fromUtf8("pushButtonCancel"));
        pushButtonCancel->setMinimumSize(QSize(0, 25));

        gridLayout->addWidget(pushButtonCancel, 1, 2, 1, 1);

        gridLayout->setColumnStretch(0, 1);
        gridLayout->setColumnStretch(1, 5);
        gridLayout->setColumnStretch(2, 1);

        retranslateUi(ProgressDlg);

        QMetaObject::connectSlotsByName(ProgressDlg);
    } // setupUi

    void retranslateUi(QDialog *ProgressDlg)
    {
        ProgressDlg->setWindowTitle(QApplication::translate("ProgressDlg", "Progress Dialog", nullptr));
        labelProgress->setText(QApplication::translate("ProgressDlg", "Progress:", nullptr));
        labelInfo->setText(QApplication::translate("ProgressDlg", "Message:", nullptr));
        labelMessage->setText(QString());
        pushButtonCancel->setText(QApplication::translate("ProgressDlg", "Cancel", nullptr));
    } // retranslateUi

};

namespace Ui {
    class ProgressDlg: public Ui_ProgressDlg {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_PROGRESSDLG_H
