/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: TrajProcessDlg.cpp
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

#include "TrajProcessDlg.h"

// #include "../../Src/CvoxCore/Version.hpp"
# include "Version.hpp"

#include "ui_TrajProcessDlg.h"

TrajProcessDlg::TrajProcessDlg(QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::TrajProcessDlg())
{
	ui->setupUi(this);

	connect(ui->pushButtonTraj, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonTraj);
	connect(ui->pushButtonClea, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonClean);
	connect(ui->pushButtonFarm, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonFarm);
	connect(ui->pushButtonSele, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonSelect);
	connect(ui->pushButtonBund, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonExtract);
	connect(ui->pushButtonIptFld, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonIptTraj);
	connect(ui->pushButtonOptFld, &QPushButton::clicked, this, &TrajProcessDlg::slotButtonOptBdry);
	connect(ui->buttonBox, &QDialogButtonBox::accepted, this, &TrajProcessDlg::slotButtonOk);
	connect(ui->buttonBox, &QDialogButtonBox::rejected, this, &TrajProcessDlg::slotButtonCancel);

	// 给标题添加版本号
	QString strTitle = QString("%1 V1.1.%2").arg(this->windowTitle()).arg(IMG_VERSION_BUILD);
	this->setWindowTitle(strTitle);
}

TrajProcessDlg::~TrajProcessDlg()
{
	delete ui;
}

void TrajProcessDlg::slotButtonTraj()
{
	QString lastFile = ui->lineEditTraj->text();
	QString fileName = QFileDialog::getOpenFileName(
	    this, tr("Select Trajectory File"), lastFile,
	    tr("Esri Shape File(*.shp);;FileGDB File(gdb);;GeoPackage File(*.gpkg)"));

	if (!fileName.isEmpty())
	{
		if (fileName.endsWith("gdb"))
			fileName = fileName.remove(fileName.length() - 4, 4);

		ui->lineEditTraj->setText(fileName);
	}
}

void TrajProcessDlg::slotButtonClean()
{
	QString lastFile = ui->lineEditClea->text();
	QString fileName = QFileDialog::getSaveFileName(
	    this, tr("Save Clean Trajectory File"), lastFile,
	    tr("Esri Shape File(*.shp);;FileGDB File(*.gdb);;GeoPackage File(*.gpkg)"));

	if (!fileName.isEmpty())
	{
		ui->lineEditClea->setText(fileName);
	}
}

void TrajProcessDlg::slotButtonFarm()
{
	bool    bFolder  = ui->checkBoxFolder->isChecked();
	QString lastFile = ui->lineEditFarm->text();
	QString fileName;

	if (bFolder)
	{
		fileName = QFileDialog::getExistingDirectory(this, tr("Select Farmland File"), lastFile);
		if (!fileName.isEmpty())
		{
			ui->lineEditFarm->setText(fileName);
		}
	}
	else
	{
		fileName = QFileDialog::getOpenFileName(
		    this, tr("Select Farmland File"), lastFile,
		    tr("Esri Shape File(*.shp);;FileGDB File(gdb);;GeoPackage File(*.gpkg)"));

		if (!fileName.isEmpty())
		{
			if (fileName.endsWith("gdb"))
				fileName = fileName.remove(fileName.length() - 4, 4);

			ui->lineEditFarm->setText(fileName);
		}
	}
}

void TrajProcessDlg::slotButtonSelect()
{
	QString lastFile = ui->lineEditSele->text();
	QString fileName = QFileDialog::getSaveFileName(
	    this, tr("Save Selected File"), lastFile,
	    tr("Esri Shape File(*.shp);;FileGDB File(*.gdb);;GeoPackage File(*.gpkg)"));

	if (!fileName.isEmpty())
	{
		ui->lineEditSele->setText(fileName);
	}
}

void TrajProcessDlg::slotButtonExtract()
{
	QString lastFile = ui->lineEditBund->text();
	QString fileName = QFileDialog::getSaveFileName(
	    this, tr("Save Boundary File"), lastFile,
	    tr("Esri Shape File(*.shp);;FileGDB File(*.gdb);;GeoPackage File(*.gpkg)"));

	if (!fileName.isEmpty())
	{
		ui->lineEditBund->setText(fileName);
	}
}

void TrajProcessDlg::slotButtonIptTraj()
{
	QString lastFile = ui->lineEditIptFld->text();
	QString dataName = QFileDialog::getExistingDirectory(
	    this, tr("Select Trajectory Folder"), lastFile, QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

	if (!dataName.isEmpty())
	{
		ui->lineEditIptFld->setText(dataName);

		// 扫描文件夹下的所有轨迹文件，填充到列表中
		UpdateTableWidgetSrc(dataName);
	}
}

void TrajProcessDlg::slotButtonOptBdry()
{
	// 弹出保存边界目录对话框，然后更新表格中的输出边界路径
	QString lastFile = ui->lineEditOptFld->text();
	QString dataName = QFileDialog::getExistingDirectory(
	    this, tr("Select Output Boundary Folder"), lastFile,
	    QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
	if (!dataName.isEmpty())
	{
		ui->lineEditOptFld->setText(dataName);

		// 更新表格中的输出边界路径
		UpdateTableWidgetDst(dataName);
	}
}

// 辅助函数：递归扫描单个目录及其子目录
void TrajProcessDlg::RecursiveScanDir(QDir& dir, QMap<QString, QString>& areaFiles, QMap<QString, QString>& trajFiles)
{
	// 1. 处理当前目录下的文件
	dir.setFilter(QDir::Files | QDir::NoSymLinks);
	foreach (const QFileInfo& fileInfo, dir.entryInfoList())
	{
		QString fileName = fileInfo.fileName();
		QString filePath = fileInfo.absoluteFilePath();

		if (fileName.endsWith("-area.json"))
		{
			QString prefix = fileName.left(fileName.length() - QString("-area.json").length());
			// 若同一前缀存在多个area文件，这里会覆盖（可根据需求调整，比如保留第一个/最后一个）
			areaFiles.insert(prefix, filePath);
		}
		else if (fileName.endsWith("-tra.json"))
		{
			QString prefix = fileName.left(fileName.length() - QString("-tra.json").length());
			trajFiles.insert(prefix, filePath);
		}
	}

	// 2. 递归处理子目录
	dir.setFilter(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);  // 只获取子目录（排除.和..）
	foreach (const QFileInfo& subDirInfo, dir.entryInfoList())
	{
		QDir subDir(subDirInfo.absoluteFilePath());
		RecursiveScanDir(subDir, areaFiles, trajFiles);  // 递归调用
	}
}

void TrajProcessDlg::UpdateTableWidgetSrc(const QString& strSrcDir)
{
	using JsonPair = struct
	{
		QString areaFilePath;
		QString trajFilePath;
	};

	// 检查目录是否存在且有效
	QDir targetDir(strSrcDir);
	if (!targetDir.exists())
	{
		QMessageBox::warning(
		    this, tr("Warning"), tr("The directory does not exist or is inaccessible: %1").arg(strSrcDir));
		return;
	}

	// 存储前缀与文件路径的映射（key: 前缀，value: area/traj路径）
	QMap<QString, QString> areaFiles;
	QMap<QString, QString> trajFiles;

	RecursiveScanDir(targetDir, areaFiles, trajFiles);

	// 进行文件配对：找出同时存在area和traj的前缀
	QList<JsonPair> pairs;
	foreach (const QString& prefix, areaFiles.keys())
	{
		if (trajFiles.contains(prefix))
		{
			JsonPair pair;
			pair.areaFilePath = areaFiles.value(prefix);
			pair.trajFilePath = trajFiles.value(prefix);
			pairs.append(pair);
		}
	}

	if (pairs.isEmpty())
	{
		QMessageBox::warning(
		    this, tr("Warning"), tr("No matching area-traj file pairs found in the directory: %1").arg(strSrcDir));
		return;
	}

	// 设置表格行数为配对数据的数量
	ui->tableWidget->setRowCount(pairs.size());

	// 逐行填充数据
	for (int i = 0; i < pairs.size(); ++i)
	{
		const JsonPair& pair = pairs[i];

		// 第一列：traj文件路径
		QTableWidgetItem* trajItem = new QTableWidgetItem(pair.trajFilePath);
		ui->tableWidget->setItem(i, 0, trajItem);

		// 第二列：area文件路径
		QTableWidgetItem* areaItem = new QTableWidgetItem(pair.areaFilePath);
		ui->tableWidget->setItem(i, 1, areaItem);
	}

	// 自动调整列宽（可选，优化显示效果）
	ui->tableWidget->horizontalHeader()->setStretchLastSection(true);  // 最后一列拉伸填充
	ui->tableWidget->resizeColumnsToContents();                        // 自适应内容宽度
}

void TrajProcessDlg::UpdateTableWidgetDst(const QString& strDstDir)
{
	// 1. 检查表格是否有效，且有数据行
	if (!ui->tableWidget || ui->tableWidget->rowCount() == 0)
	{
		return;
	}

	// 2. 遍历每一行，构造输出路径并填充
	for (int i = 0; i < ui->tableWidget->rowCount(); ++i)
	{
		// 获取第二列（traj文件路径）的内容
		QTableWidgetItem* item = ui->tableWidget->item(i, 0);
		if (!item || item->text().isEmpty())
		{
			continue;  // 若traj路径为空，跳过该行
		}

		QFileInfo trajFileInfo(item->text());
		QString   trajFileName = trajFileInfo.fileName();

		// 拼接输出目录和文件名，生成完整路径（自动处理路径分隔符）
		QDir outputDir(strDstDir);

		// 提取前缀（例如：从"data1-traj.json"提取"data1"）
		QString prefix = trajFileName.left(trajFileName.length() - QString("-traj.json").length());

		// 构造输出文件名（可根据需求修改命名规则，比如prefix + "_result.shp"）
		QString trajName     = QString("%1_traj.shp").arg(prefix);
		QString trajFilePath = outputDir.absoluteFilePath(trajName);

		QString cleanName     = QString("%1_clean.shp").arg(prefix);
		QString cleanFilePath = outputDir.absoluteFilePath(cleanName);

		QString boundName     = QString("%1_bound.shp").arg(prefix);
		QString boundFilePath = outputDir.absoluteFilePath(boundName);

		// 4. 将输出路径填充到第4列
		QTableWidgetItem* trajItem = new QTableWidgetItem(trajFilePath);
		ui->tableWidget->setItem(i, 2, trajItem);

		// 5. 将输出路径填充到第5列
		QTableWidgetItem* cleanItem = new QTableWidgetItem(cleanFilePath);
		ui->tableWidget->setItem(i, 3, cleanItem);

		// 6. 将输出路径填充到第6列
		QTableWidgetItem* boundItem = new QTableWidgetItem(boundFilePath);
		ui->tableWidget->setItem(i, 4, boundItem);
	}

	// 可选：自动调整第四列宽度以适配内容
	ui->tableWidget->resizeColumnToContents(3);
}

bool TrajProcessDlg::GetBoundaryTableData(
    QStringList& listTraj, QStringList& listArea, QStringList& listJson, QStringList& listClen, QStringList& listBdry)
{
	// 清空旧数据，避免数据累积
	listTraj.clear();
	listArea.clear();
	listJson.clear();
	listClen.clear();
	listBdry.clear();

	// 检查表格指针有效性及是否有数据行
	if (!ui->tableWidget || ui->tableWidget->rowCount() == 0)
	{
		return false;
	}

	// 遍历表格每一行，提取对应列的数据
	for (int i = 0; i < ui->tableWidget->rowCount(); ++i)
	{
		// 提取第1列（Traj路径）数据
		QTableWidgetItem* trajItem = ui->tableWidget->item(i, 0);
		QString           trajPath = trajItem ? trajItem->text().trimmed() : "";

		// 提取第2列（Area路径）数据
		QTableWidgetItem* areaItem = ui->tableWidget->item(i, 1);
		QString           areaPath = areaItem ? areaItem->text().trimmed() : "";

		// 提取第3列（输出路径）数据
		QTableWidgetItem* jsonItem = ui->tableWidget->item(i, 2);
		QString           jsonPath = jsonItem ? jsonItem->text().trimmed() : "";

		// 提取第4列（输出路径）数据
		QTableWidgetItem* clenItem = ui->tableWidget->item(i, 3);
		QString           clenPath = clenItem ? clenItem->text().trimmed() : "";

		// 提取第5列（输出路径）数据
		QTableWidgetItem* bdryItem = ui->tableWidget->item(i, 4);
		QString           bdryPath = bdryItem ? bdryItem->text().trimmed() : "";

		// 仅添加非空数据（可选，根据业务需求调整）
		if (!trajPath.isEmpty() && !areaPath.isEmpty() && !jsonPath.isEmpty() && !clenPath.isEmpty()
		    && !bdryPath.isEmpty())
		{
			listTraj.append(trajPath);
			listArea.append(areaPath);
			listJson.append(jsonPath);
			listClen.append(clenPath);
			listBdry.append(bdryPath);
		}
	}

	return true;
}

void TrajProcessDlg::slotButtonOk()
{
	// 清洗参数
	double dfLengthThreshold = ui->doubleSpinBoxLength->value();
	double dfAreaThreshold   = ui->doubleSpinBoxArea->value();
	int    nContinuosCount   = ui->spinBoxContinuos->value();
	// 筛选参数
	double dfPercentThreshold = ui->doubleSpinBoxPer->value() * 0.01;
	double dfRasterizeRes     = ui->doubleSpinBoxRes->value();

	int nCurrentIndex = ui->tabWidget->currentIndex();
	if (nCurrentIndex == 0)
	{
		QString strInputTraj = ui->lineEditTraj->text();
		if (strInputTraj.isEmpty())
		{
			QMessageBox::information(this, tr("Warning"), tr("Input trajectory file path is empty."));
			return;
		}

		bool bClean = ui->groupBoxClean->isChecked();
		bool bSelec = ui->groupBoxSelect->isChecked();
		if (!bClean && !bSelec)
		{
			QMessageBox::warning(this, tr("Warning"), tr("Clean and Select must be check one."));
			return;
		}

		QString strOutputClean  = ui->lineEditClea->text();
		QString strInputFarm    = ui->lineEditFarm->text();
		QString strOutputSelect = ui->lineEditSele->text();
		QString strOutputBound  = ui->lineEditBund->text();
		QString strShpEncoding  = ui->comboBoxEncd->currentText();
		if (strShpEncoding == "LOCALE")
			strShpEncoding = "";

		if (bClean && strOutputClean.isEmpty())
		{
			QMessageBox::information(this, tr("Warning"), tr("Ouput clean trajectory file path is empty."));
			return;
		}

		bool bBound = ui->groupBoxBoundary->isChecked();
		if (bBound && strOutputBound.isEmpty())
		{
			QMessageBox::information(this, tr("Warning"), tr("Ouput boundary file path is empty."));
			return;
		}

		if (bSelec)
		{
			if (strInputFarm.isEmpty())
			{
				QMessageBox::information(this, tr("Warning"), tr("Input farm file path or folder path is empty."));
				return;
			}

			if (strOutputSelect.isEmpty())
			{
				QMessageBox::information(this, tr("Warning"), tr("Ouput select farm file path is empty."));
				return;
			}
		}

		bool bFolder = ui->checkBoxFolder->isChecked();
		bool b1Layer = ui->checkBoxLayer1->isChecked();
		bool bVector = ui->checkBoxVector->isChecked();

		bool   bUseBuffer = ui->comboBoxMode->currentIndex() == 0;
		double dfBuffer   = ui->doubleSpinBoxBuffer->value();
		double dfAlpha    = ui->doubleSpinBoxAlpha->value();

		m_pProgressDlg = new ProgressDlg(this);
		m_pProgressDlg->SetProgress();

		m_pProcessThread = new ProcessThread(m_pProgressDlg->GetProgress(), this);
		connect(m_pProcessThread, SIGNAL(started()), this, SLOT(slotProcessThreadStarted()));
		connect(m_pProcessThread, SIGNAL(finished()), this, SLOT(slotProcessThreadFinished()));

		m_pProcessThread->SetData(
		    strInputTraj, strOutputClean, strInputFarm, strOutputSelect, strShpEncoding, bClean, bSelec, bBound,
		    dfLengthThreshold, dfAreaThreshold, dfPercentThreshold, dfRasterizeRes, nContinuosCount, bFolder, b1Layer,
		    bVector, strOutputBound, bUseBuffer, dfBuffer, dfAlpha);
		m_pProcessThread->start();
	}
	else if (nCurrentIndex == 1)
	{
		// 从表格中获取输入输出边界路径，然后启动边界处理线程
		QStringList listTrajFiles;
		QStringList listAreaFiles;
		QStringList listJsonFiles;
		QStringList listClenFiles;
		QStringList listBdryFiles;

		if (!GetBoundaryTableData(listAreaFiles, listTrajFiles, listJsonFiles, listClenFiles, listBdryFiles))
		{
			QMessageBox::warning(this, tr("Warning"), tr("No valid boundary data found in the table."));
			return;
		}

		m_pProgressDlg = new ProgressDlg(this);
		m_pProgressDlg->SetProgress();

		// 输出矢量格式
		QString strFormat = "ESRI Shapefile";

		m_pBoundaryThread = new BoundaryThread(m_pProgressDlg->GetProgress(), this);
		connect(m_pBoundaryThread, SIGNAL(started()), this, SLOT(slotBoundaryThreadStarted()));
		connect(m_pBoundaryThread, SIGNAL(finished()), this, SLOT(slotBoundaryThreadFinished()));

		m_pBoundaryThread->SetData(
		    listAreaFiles, listTrajFiles, listJsonFiles, listClenFiles, listBdryFiles, strFormat, dfLengthThreshold,
		    dfAreaThreshold, dfPercentThreshold, dfRasterizeRes, nContinuosCount, 0.0);
		m_pBoundaryThread->start();
	}
}

void TrajProcessDlg::slotButtonCancel()
{
	auto ret = QMessageBox::warning(
	    this, tr("Information"), tr("Confirm closing the window?"), QMessageBox::Yes | QMessageBox::No,
	    QMessageBox::No);
	if (ret == QMessageBox::No)
		return;

	reject();
}

void TrajProcessDlg::slotProcessThreadStarted()
{
	m_pProgressDlg->exec();
}

void TrajProcessDlg::slotProcessThreadFinished()
{
	QString strTime = m_pProgressDlg->GetTime();
	m_pProgressDlg->accept();

	if (!m_pProcessThread->GetStatus())
	{
		if (m_pProgressDlg->GetProgress()->IsCanceled())
			QMessageBox::information(this, tr("Information"), QString(tr("Canceled processing. %1")).arg(strTime));
		else
			QMessageBox::information(this, tr("Information"), QString(tr("Failed to process. %1")).arg(strTime));
	}
	else
	{
		QMessageBox::information(this, tr("Information"), QString(tr("Processed successfully. %1")).arg(strTime));
	}
}

void TrajProcessDlg::slotBoundaryThreadStarted()
{
	m_pProgressDlg->exec();
}

void TrajProcessDlg::slotBoundaryThreadFinished()
{
	QString strTime = m_pProgressDlg->GetTime();
	m_pProgressDlg->accept();

	if (!m_pBoundaryThread->GetStatus())
	{
		if (m_pProgressDlg->GetProgress()->IsCanceled())
			QMessageBox::information(this, tr("Information"), QString(tr("Canceled processing. %1")).arg(strTime));
		else
			QMessageBox::information(this, tr("Information"), QString(tr("Failed to process. %1")).arg(strTime));
	}
	else
	{
		QMessageBox::information(this, tr("Information"), QString(tr("Processed successfully. %1")).arg(strTime));
	}
}
