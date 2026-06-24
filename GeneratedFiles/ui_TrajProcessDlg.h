/********************************************************************************
** Form generated from reading UI file 'TrajProcessDlg.ui'
**
** Created by: Qt User Interface Compiler version 5.12.0
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_TRAJPROCESSDLG_H
#define UI_TRAJPROCESSDLG_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QDoubleSpinBox>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHeaderView>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QTableWidget>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_TrajProcessDlg
{
public:
    QVBoxLayout *verticalLayout;
    QTabWidget *tabWidget;
    QWidget *tabClean;
    QVBoxLayout *verticalLayout_2;
    QGroupBox *groupBoxData;
    QGridLayout *gridLayout;
    QLabel *labelTraj;
    QLineEdit *lineEditTraj;
    QPushButton *pushButtonTraj;
    QGroupBox *groupBoxClean;
    QGridLayout *gridLayout_2;
    QPushButton *pushButtonClea;
    QLabel *labelLength;
    QLineEdit *lineEditClea;
    QDoubleSpinBox *doubleSpinBoxArea;
    QLabel *labelClean;
    QLabel *labelArea;
    QDoubleSpinBox *doubleSpinBoxLength;
    QLabel *labelContinuos;
    QSpinBox *spinBoxContinuos;
    QGroupBox *groupBoxSelect;
    QGridLayout *gridLayout_3;
    QLabel *labelSele;
    QPushButton *pushButtonSele;
    QLabel *labelRes;
    QCheckBox *checkBoxVector;
    QLabel *labelFarm;
    QLabel *labelPer;
    QPushButton *pushButtonFarm;
    QCheckBox *checkBoxFolder;
    QLabel *label;
    QCheckBox *checkBoxLayer1;
    QComboBox *comboBoxEncd;
    QDoubleSpinBox *doubleSpinBoxRes;
    QLineEdit *lineEditFarm;
    QLineEdit *lineEditSele;
    QDoubleSpinBox *doubleSpinBoxPer;
    QGroupBox *groupBoxBoundary;
    QGridLayout *gridLayout_5;
    QLabel *labelBund;
    QPushButton *pushButtonBund;
    QLabel *labelBuffer;
    QLabel *labelMode;
    QDoubleSpinBox *doubleSpinBoxBuffer;
    QDoubleSpinBox *doubleSpinBoxAlpha;
    QLineEdit *lineEditBund;
    QLabel *labelAlpha;
    QComboBox *comboBoxMode;
    QWidget *tabExtract;
    QGridLayout *gridLayout_4;
    QLabel *labelIptFld;
    QLineEdit *lineEditIptFld;
    QPushButton *pushButtonIptFld;
    QLabel *labelOptFld;
    QLineEdit *lineEditOptFld;
    QPushButton *pushButtonOptFld;
    QTableWidget *tableWidget;
    QDialogButtonBox *buttonBox;

    void setupUi(QDialog *TrajProcessDlg)
    {
        if (TrajProcessDlg->objectName().isEmpty())
            TrajProcessDlg->setObjectName(QString::fromUtf8("TrajProcessDlg"));
        TrajProcessDlg->resize(552, 435);
        verticalLayout = new QVBoxLayout(TrajProcessDlg);
        verticalLayout->setSpacing(6);
        verticalLayout->setContentsMargins(11, 11, 11, 11);
        verticalLayout->setObjectName(QString::fromUtf8("verticalLayout"));
        tabWidget = new QTabWidget(TrajProcessDlg);
        tabWidget->setObjectName(QString::fromUtf8("tabWidget"));
        tabClean = new QWidget();
        tabClean->setObjectName(QString::fromUtf8("tabClean"));
        verticalLayout_2 = new QVBoxLayout(tabClean);
        verticalLayout_2->setSpacing(6);
        verticalLayout_2->setContentsMargins(11, 11, 11, 11);
        verticalLayout_2->setObjectName(QString::fromUtf8("verticalLayout_2"));
        verticalLayout_2->setContentsMargins(0, 6, 0, 3);
        groupBoxData = new QGroupBox(tabClean);
        groupBoxData->setObjectName(QString::fromUtf8("groupBoxData"));
        gridLayout = new QGridLayout(groupBoxData);
        gridLayout->setSpacing(6);
        gridLayout->setContentsMargins(11, 11, 11, 11);
        gridLayout->setObjectName(QString::fromUtf8("gridLayout"));
        labelTraj = new QLabel(groupBoxData);
        labelTraj->setObjectName(QString::fromUtf8("labelTraj"));

        gridLayout->addWidget(labelTraj, 0, 0, 1, 1);

        lineEditTraj = new QLineEdit(groupBoxData);
        lineEditTraj->setObjectName(QString::fromUtf8("lineEditTraj"));

        gridLayout->addWidget(lineEditTraj, 0, 1, 1, 1);

        pushButtonTraj = new QPushButton(groupBoxData);
        pushButtonTraj->setObjectName(QString::fromUtf8("pushButtonTraj"));
        pushButtonTraj->setMaximumSize(QSize(75, 16777215));

        gridLayout->addWidget(pushButtonTraj, 0, 2, 1, 1);


        verticalLayout_2->addWidget(groupBoxData);

        groupBoxClean = new QGroupBox(tabClean);
        groupBoxClean->setObjectName(QString::fromUtf8("groupBoxClean"));
        groupBoxClean->setCheckable(true);
        gridLayout_2 = new QGridLayout(groupBoxClean);
        gridLayout_2->setSpacing(6);
        gridLayout_2->setContentsMargins(11, 11, 11, 11);
        gridLayout_2->setObjectName(QString::fromUtf8("gridLayout_2"));
        pushButtonClea = new QPushButton(groupBoxClean);
        pushButtonClea->setObjectName(QString::fromUtf8("pushButtonClea"));
        pushButtonClea->setMaximumSize(QSize(75, 16777215));

        gridLayout_2->addWidget(pushButtonClea, 3, 2, 1, 1);

        labelLength = new QLabel(groupBoxClean);
        labelLength->setObjectName(QString::fromUtf8("labelLength"));

        gridLayout_2->addWidget(labelLength, 0, 0, 1, 1);

        lineEditClea = new QLineEdit(groupBoxClean);
        lineEditClea->setObjectName(QString::fromUtf8("lineEditClea"));

        gridLayout_2->addWidget(lineEditClea, 3, 1, 1, 1);

        doubleSpinBoxArea = new QDoubleSpinBox(groupBoxClean);
        doubleSpinBoxArea->setObjectName(QString::fromUtf8("doubleSpinBoxArea"));
        doubleSpinBoxArea->setMinimum(1.000000000000000);
        doubleSpinBoxArea->setMaximum(100.000000000000000);
        doubleSpinBoxArea->setValue(15.000000000000000);

        gridLayout_2->addWidget(doubleSpinBoxArea, 1, 1, 1, 1);

        labelClean = new QLabel(groupBoxClean);
        labelClean->setObjectName(QString::fromUtf8("labelClean"));

        gridLayout_2->addWidget(labelClean, 3, 0, 1, 1);

        labelArea = new QLabel(groupBoxClean);
        labelArea->setObjectName(QString::fromUtf8("labelArea"));

        gridLayout_2->addWidget(labelArea, 1, 0, 1, 1);

        doubleSpinBoxLength = new QDoubleSpinBox(groupBoxClean);
        doubleSpinBoxLength->setObjectName(QString::fromUtf8("doubleSpinBoxLength"));
        doubleSpinBoxLength->setMinimum(1.000000000000000);
        doubleSpinBoxLength->setMaximum(1000.000000000000000);
        doubleSpinBoxLength->setValue(5.000000000000000);

        gridLayout_2->addWidget(doubleSpinBoxLength, 0, 1, 1, 1);

        labelContinuos = new QLabel(groupBoxClean);
        labelContinuos->setObjectName(QString::fromUtf8("labelContinuos"));

        gridLayout_2->addWidget(labelContinuos, 2, 0, 1, 1);

        spinBoxContinuos = new QSpinBox(groupBoxClean);
        spinBoxContinuos->setObjectName(QString::fromUtf8("spinBoxContinuos"));
        spinBoxContinuos->setMinimum(3);
        spinBoxContinuos->setMaximum(99);
        spinBoxContinuos->setValue(25);

        gridLayout_2->addWidget(spinBoxContinuos, 2, 1, 1, 1);


        verticalLayout_2->addWidget(groupBoxClean);

        groupBoxSelect = new QGroupBox(tabClean);
        groupBoxSelect->setObjectName(QString::fromUtf8("groupBoxSelect"));
        groupBoxSelect->setCheckable(true);
        groupBoxSelect->setChecked(false);
        gridLayout_3 = new QGridLayout(groupBoxSelect);
        gridLayout_3->setSpacing(6);
        gridLayout_3->setContentsMargins(11, 11, 11, 11);
        gridLayout_3->setObjectName(QString::fromUtf8("gridLayout_3"));
        labelSele = new QLabel(groupBoxSelect);
        labelSele->setObjectName(QString::fromUtf8("labelSele"));

        gridLayout_3->addWidget(labelSele, 7, 0, 1, 1);

        pushButtonSele = new QPushButton(groupBoxSelect);
        pushButtonSele->setObjectName(QString::fromUtf8("pushButtonSele"));
        pushButtonSele->setMaximumSize(QSize(75, 16777215));

        gridLayout_3->addWidget(pushButtonSele, 7, 3, 1, 1);

        labelRes = new QLabel(groupBoxSelect);
        labelRes->setObjectName(QString::fromUtf8("labelRes"));

        gridLayout_3->addWidget(labelRes, 4, 0, 1, 1);

        checkBoxVector = new QCheckBox(groupBoxSelect);
        checkBoxVector->setObjectName(QString::fromUtf8("checkBoxVector"));

        gridLayout_3->addWidget(checkBoxVector, 0, 2, 1, 1);

        labelFarm = new QLabel(groupBoxSelect);
        labelFarm->setObjectName(QString::fromUtf8("labelFarm"));

        gridLayout_3->addWidget(labelFarm, 6, 0, 1, 1);

        labelPer = new QLabel(groupBoxSelect);
        labelPer->setObjectName(QString::fromUtf8("labelPer"));

        gridLayout_3->addWidget(labelPer, 5, 0, 1, 1);

        pushButtonFarm = new QPushButton(groupBoxSelect);
        pushButtonFarm->setObjectName(QString::fromUtf8("pushButtonFarm"));
        pushButtonFarm->setMaximumSize(QSize(75, 16777215));

        gridLayout_3->addWidget(pushButtonFarm, 6, 3, 1, 1);

        checkBoxFolder = new QCheckBox(groupBoxSelect);
        checkBoxFolder->setObjectName(QString::fromUtf8("checkBoxFolder"));

        gridLayout_3->addWidget(checkBoxFolder, 0, 0, 1, 1);

        label = new QLabel(groupBoxSelect);
        label->setObjectName(QString::fromUtf8("label"));

        gridLayout_3->addWidget(label, 1, 0, 1, 1);

        checkBoxLayer1 = new QCheckBox(groupBoxSelect);
        checkBoxLayer1->setObjectName(QString::fromUtf8("checkBoxLayer1"));

        gridLayout_3->addWidget(checkBoxLayer1, 0, 1, 1, 1);

        comboBoxEncd = new QComboBox(groupBoxSelect);
        comboBoxEncd->addItem(QString());
        comboBoxEncd->addItem(QString());
        comboBoxEncd->setObjectName(QString::fromUtf8("comboBoxEncd"));
        comboBoxEncd->setEditable(true);

        gridLayout_3->addWidget(comboBoxEncd, 1, 1, 1, 2);

        doubleSpinBoxRes = new QDoubleSpinBox(groupBoxSelect);
        doubleSpinBoxRes->setObjectName(QString::fromUtf8("doubleSpinBoxRes"));
        doubleSpinBoxRes->setMinimum(1.000000000000000);
        doubleSpinBoxRes->setValue(5.000000000000000);

        gridLayout_3->addWidget(doubleSpinBoxRes, 4, 1, 1, 2);

        lineEditFarm = new QLineEdit(groupBoxSelect);
        lineEditFarm->setObjectName(QString::fromUtf8("lineEditFarm"));

        gridLayout_3->addWidget(lineEditFarm, 6, 1, 1, 2);

        lineEditSele = new QLineEdit(groupBoxSelect);
        lineEditSele->setObjectName(QString::fromUtf8("lineEditSele"));

        gridLayout_3->addWidget(lineEditSele, 7, 1, 1, 2);

        doubleSpinBoxPer = new QDoubleSpinBox(groupBoxSelect);
        doubleSpinBoxPer->setObjectName(QString::fromUtf8("doubleSpinBoxPer"));
        doubleSpinBoxPer->setDecimals(2);
        doubleSpinBoxPer->setMinimum(0.000000000000000);
        doubleSpinBoxPer->setMaximum(100.000000000000000);
        doubleSpinBoxPer->setSingleStep(1.000000000000000);
        doubleSpinBoxPer->setValue(30.000000000000000);

        gridLayout_3->addWidget(doubleSpinBoxPer, 5, 1, 1, 2);


        verticalLayout_2->addWidget(groupBoxSelect);

        groupBoxBoundary = new QGroupBox(tabClean);
        groupBoxBoundary->setObjectName(QString::fromUtf8("groupBoxBoundary"));
        groupBoxBoundary->setCheckable(true);
        groupBoxBoundary->setChecked(false);
        gridLayout_5 = new QGridLayout(groupBoxBoundary);
        gridLayout_5->setSpacing(6);
        gridLayout_5->setContentsMargins(11, 11, 11, 11);
        gridLayout_5->setObjectName(QString::fromUtf8("gridLayout_5"));
        labelBund = new QLabel(groupBoxBoundary);
        labelBund->setObjectName(QString::fromUtf8("labelBund"));

        gridLayout_5->addWidget(labelBund, 2, 0, 1, 1);

        pushButtonBund = new QPushButton(groupBoxBoundary);
        pushButtonBund->setObjectName(QString::fromUtf8("pushButtonBund"));
        pushButtonBund->setMaximumSize(QSize(75, 16777215));

        gridLayout_5->addWidget(pushButtonBund, 2, 5, 1, 1);

        labelBuffer = new QLabel(groupBoxBoundary);
        labelBuffer->setObjectName(QString::fromUtf8("labelBuffer"));

        gridLayout_5->addWidget(labelBuffer, 1, 0, 1, 1);

        labelMode = new QLabel(groupBoxBoundary);
        labelMode->setObjectName(QString::fromUtf8("labelMode"));

        gridLayout_5->addWidget(labelMode, 0, 0, 1, 1);

        doubleSpinBoxBuffer = new QDoubleSpinBox(groupBoxBoundary);
        doubleSpinBoxBuffer->setObjectName(QString::fromUtf8("doubleSpinBoxBuffer"));
        doubleSpinBoxBuffer->setDecimals(2);
        doubleSpinBoxBuffer->setValue(3.000000000000000);

        gridLayout_5->addWidget(doubleSpinBoxBuffer, 1, 1, 1, 1);

        doubleSpinBoxAlpha = new QDoubleSpinBox(groupBoxBoundary);
        doubleSpinBoxAlpha->setObjectName(QString::fromUtf8("doubleSpinBoxAlpha"));
        doubleSpinBoxAlpha->setMaximum(1000.000000000000000);
        doubleSpinBoxAlpha->setSingleStep(5.000000000000000);
        doubleSpinBoxAlpha->setValue(0.000000000000000);

        gridLayout_5->addWidget(doubleSpinBoxAlpha, 1, 4, 1, 1);

        lineEditBund = new QLineEdit(groupBoxBoundary);
        lineEditBund->setObjectName(QString::fromUtf8("lineEditBund"));

        gridLayout_5->addWidget(lineEditBund, 2, 1, 1, 4);

        labelAlpha = new QLabel(groupBoxBoundary);
        labelAlpha->setObjectName(QString::fromUtf8("labelAlpha"));

        gridLayout_5->addWidget(labelAlpha, 1, 3, 1, 1);

        comboBoxMode = new QComboBox(groupBoxBoundary);
        comboBoxMode->addItem(QString());
        comboBoxMode->addItem(QString());
        comboBoxMode->setObjectName(QString::fromUtf8("comboBoxMode"));

        gridLayout_5->addWidget(comboBoxMode, 0, 1, 1, 1);


        verticalLayout_2->addWidget(groupBoxBoundary);

        tabWidget->addTab(tabClean, QString());
        tabExtract = new QWidget();
        tabExtract->setObjectName(QString::fromUtf8("tabExtract"));
        gridLayout_4 = new QGridLayout(tabExtract);
        gridLayout_4->setSpacing(6);
        gridLayout_4->setContentsMargins(11, 11, 11, 11);
        gridLayout_4->setObjectName(QString::fromUtf8("gridLayout_4"));
        gridLayout_4->setContentsMargins(9, -1, 9, -1);
        labelIptFld = new QLabel(tabExtract);
        labelIptFld->setObjectName(QString::fromUtf8("labelIptFld"));

        gridLayout_4->addWidget(labelIptFld, 0, 0, 1, 1);

        lineEditIptFld = new QLineEdit(tabExtract);
        lineEditIptFld->setObjectName(QString::fromUtf8("lineEditIptFld"));

        gridLayout_4->addWidget(lineEditIptFld, 0, 1, 1, 1);

        pushButtonIptFld = new QPushButton(tabExtract);
        pushButtonIptFld->setObjectName(QString::fromUtf8("pushButtonIptFld"));

        gridLayout_4->addWidget(pushButtonIptFld, 0, 2, 1, 1);

        labelOptFld = new QLabel(tabExtract);
        labelOptFld->setObjectName(QString::fromUtf8("labelOptFld"));

        gridLayout_4->addWidget(labelOptFld, 1, 0, 1, 1);

        lineEditOptFld = new QLineEdit(tabExtract);
        lineEditOptFld->setObjectName(QString::fromUtf8("lineEditOptFld"));

        gridLayout_4->addWidget(lineEditOptFld, 1, 1, 1, 1);

        pushButtonOptFld = new QPushButton(tabExtract);
        pushButtonOptFld->setObjectName(QString::fromUtf8("pushButtonOptFld"));

        gridLayout_4->addWidget(pushButtonOptFld, 1, 2, 1, 1);

        tableWidget = new QTableWidget(tabExtract);
        if (tableWidget->columnCount() < 5)
            tableWidget->setColumnCount(5);
        QTableWidgetItem *__qtablewidgetitem = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(0, __qtablewidgetitem);
        QTableWidgetItem *__qtablewidgetitem1 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(1, __qtablewidgetitem1);
        QTableWidgetItem *__qtablewidgetitem2 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(2, __qtablewidgetitem2);
        QTableWidgetItem *__qtablewidgetitem3 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(3, __qtablewidgetitem3);
        QTableWidgetItem *__qtablewidgetitem4 = new QTableWidgetItem();
        tableWidget->setHorizontalHeaderItem(4, __qtablewidgetitem4);
        tableWidget->setObjectName(QString::fromUtf8("tableWidget"));
        tableWidget->setEditTriggers(QAbstractItemView::NoEditTriggers);
        tableWidget->setAlternatingRowColors(true);
        tableWidget->setSelectionBehavior(QAbstractItemView::SelectRows);

        gridLayout_4->addWidget(tableWidget, 2, 0, 1, 3);

        tabWidget->addTab(tabExtract, QString());

        verticalLayout->addWidget(tabWidget);

        buttonBox = new QDialogButtonBox(TrajProcessDlg);
        buttonBox->setObjectName(QString::fromUtf8("buttonBox"));
        buttonBox->setStandardButtons(QDialogButtonBox::Cancel|QDialogButtonBox::Ok);

        verticalLayout->addWidget(buttonBox);

        QWidget::setTabOrder(tabWidget, lineEditTraj);
        QWidget::setTabOrder(lineEditTraj, pushButtonTraj);
        QWidget::setTabOrder(pushButtonTraj, groupBoxClean);
        QWidget::setTabOrder(groupBoxClean, doubleSpinBoxLength);
        QWidget::setTabOrder(doubleSpinBoxLength, doubleSpinBoxArea);
        QWidget::setTabOrder(doubleSpinBoxArea, spinBoxContinuos);
        QWidget::setTabOrder(spinBoxContinuos, lineEditClea);
        QWidget::setTabOrder(lineEditClea, pushButtonClea);
        QWidget::setTabOrder(pushButtonClea, groupBoxSelect);
        QWidget::setTabOrder(groupBoxSelect, checkBoxFolder);
        QWidget::setTabOrder(checkBoxFolder, checkBoxLayer1);
        QWidget::setTabOrder(checkBoxLayer1, checkBoxVector);
        QWidget::setTabOrder(checkBoxVector, comboBoxEncd);
        QWidget::setTabOrder(comboBoxEncd, doubleSpinBoxRes);
        QWidget::setTabOrder(doubleSpinBoxRes, doubleSpinBoxPer);
        QWidget::setTabOrder(doubleSpinBoxPer, lineEditFarm);
        QWidget::setTabOrder(lineEditFarm, pushButtonFarm);
        QWidget::setTabOrder(pushButtonFarm, lineEditSele);
        QWidget::setTabOrder(lineEditSele, pushButtonSele);
        QWidget::setTabOrder(pushButtonSele, groupBoxBoundary);
        QWidget::setTabOrder(groupBoxBoundary, comboBoxMode);
        QWidget::setTabOrder(comboBoxMode, doubleSpinBoxBuffer);
        QWidget::setTabOrder(doubleSpinBoxBuffer, doubleSpinBoxAlpha);
        QWidget::setTabOrder(doubleSpinBoxAlpha, lineEditBund);
        QWidget::setTabOrder(lineEditBund, pushButtonBund);
        QWidget::setTabOrder(pushButtonBund, lineEditIptFld);
        QWidget::setTabOrder(lineEditIptFld, pushButtonIptFld);
        QWidget::setTabOrder(pushButtonIptFld, lineEditOptFld);
        QWidget::setTabOrder(lineEditOptFld, pushButtonOptFld);
        QWidget::setTabOrder(pushButtonOptFld, tableWidget);

        retranslateUi(TrajProcessDlg);

        tabWidget->setCurrentIndex(0);


        QMetaObject::connectSlotsByName(TrajProcessDlg);
    } // setupUi

    void retranslateUi(QDialog *TrajProcessDlg)
    {
        TrajProcessDlg->setWindowTitle(QApplication::translate("TrajProcessDlg", "Trajectory Data Application Model System", nullptr));
        groupBoxData->setTitle(QApplication::translate("TrajProcessDlg", "Input Trajectory Data", nullptr));
        labelTraj->setText(QApplication::translate("TrajProcessDlg", "Input Trajectory Data:", nullptr));
        pushButtonTraj->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        groupBoxClean->setTitle(QApplication::translate("TrajProcessDlg", "Clean Trajectory", nullptr));
        pushButtonClea->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        labelLength->setText(QApplication::translate("TrajProcessDlg", "Length Threshold:", nullptr));
        doubleSpinBoxArea->setSuffix(QApplication::translate("TrajProcessDlg", " square meter", nullptr));
        labelClean->setText(QApplication::translate("TrajProcessDlg", "Output Clean Data:", nullptr));
        labelArea->setText(QApplication::translate("TrajProcessDlg", "Area Threshold:", nullptr));
        doubleSpinBoxLength->setSuffix(QApplication::translate("TrajProcessDlg", " meter", nullptr));
        labelContinuos->setText(QApplication::translate("TrajProcessDlg", "Continuous Threshold:", nullptr));
        groupBoxSelect->setTitle(QApplication::translate("TrajProcessDlg", "Selected Data", nullptr));
        labelSele->setText(QApplication::translate("TrajProcessDlg", "Output Selected Data:", nullptr));
        pushButtonSele->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        labelRes->setText(QApplication::translate("TrajProcessDlg", "Rasterize Resoulation:", nullptr));
        checkBoxVector->setText(QApplication::translate("TrajProcessDlg", "Use Vector Algorithum", nullptr));
        labelFarm->setText(QApplication::translate("TrajProcessDlg", "Input Farmland Data:", nullptr));
        labelPer->setText(QApplication::translate("TrajProcessDlg", "Percent Threshold:", nullptr));
        pushButtonFarm->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        checkBoxFolder->setText(QApplication::translate("TrajProcessDlg", "Use Folder Data", nullptr));
        label->setText(QApplication::translate("TrajProcessDlg", "Shape File Encoding:", nullptr));
        checkBoxLayer1->setText(QApplication::translate("TrajProcessDlg", "Output to One Layer", nullptr));
        comboBoxEncd->setItemText(0, QApplication::translate("TrajProcessDlg", "LOCALE", nullptr));
        comboBoxEncd->setItemText(1, QApplication::translate("TrajProcessDlg", "UTF-8", nullptr));

        doubleSpinBoxRes->setSuffix(QApplication::translate("TrajProcessDlg", " meter", nullptr));
        doubleSpinBoxPer->setSuffix(QApplication::translate("TrajProcessDlg", " %", nullptr));
        groupBoxBoundary->setTitle(QApplication::translate("TrajProcessDlg", "Boundary Extract", nullptr));
        labelBund->setText(QApplication::translate("TrajProcessDlg", "Boundary Data:", nullptr));
        pushButtonBund->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        labelBuffer->setText(QApplication::translate("TrajProcessDlg", "Buffer Distance:", nullptr));
        labelMode->setText(QApplication::translate("TrajProcessDlg", "Extract Mode:", nullptr));
        doubleSpinBoxBuffer->setSuffix(QApplication::translate("TrajProcessDlg", " meter", nullptr));
        labelAlpha->setText(QApplication::translate("TrajProcessDlg", "Alpha Value:", nullptr));
        comboBoxMode->setItemText(0, QApplication::translate("TrajProcessDlg", "Buffer", nullptr));
        comboBoxMode->setItemText(1, QApplication::translate("TrajProcessDlg", "Alpha-Shapes", nullptr));

        tabWidget->setTabText(tabWidget->indexOf(tabClean), QApplication::translate("TrajProcessDlg", "Trajectory Clean & Selected", nullptr));
        labelIptFld->setText(QApplication::translate("TrajProcessDlg", "Input Trajectory Data:", nullptr));
        pushButtonIptFld->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        labelOptFld->setText(QApplication::translate("TrajProcessDlg", "Output Boundary Data:", nullptr));
        pushButtonOptFld->setText(QApplication::translate("TrajProcessDlg", "Browse...", nullptr));
        QTableWidgetItem *___qtablewidgetitem = tableWidget->horizontalHeaderItem(0);
        ___qtablewidgetitem->setText(QApplication::translate("TrajProcessDlg", "Traj-Json", nullptr));
        QTableWidgetItem *___qtablewidgetitem1 = tableWidget->horizontalHeaderItem(1);
        ___qtablewidgetitem1->setText(QApplication::translate("TrajProcessDlg", "Area-Json", nullptr));
        QTableWidgetItem *___qtablewidgetitem2 = tableWidget->horizontalHeaderItem(2);
        ___qtablewidgetitem2->setText(QApplication::translate("TrajProcessDlg", "Traj-Shape", nullptr));
        QTableWidgetItem *___qtablewidgetitem3 = tableWidget->horizontalHeaderItem(3);
        ___qtablewidgetitem3->setText(QApplication::translate("TrajProcessDlg", "Clean-Shape", nullptr));
        QTableWidgetItem *___qtablewidgetitem4 = tableWidget->horizontalHeaderItem(4);
        ___qtablewidgetitem4->setText(QApplication::translate("TrajProcessDlg", "Boundary-Shape", nullptr));
        tabWidget->setTabText(tabWidget->indexOf(tabExtract), QApplication::translate("TrajProcessDlg", "Trajectory Boundary Extract", nullptr));
    } // retranslateUi

};

namespace Ui {
    class TrajProcessDlg: public Ui_TrajProcessDlg {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_TRAJPROCESSDLG_H
