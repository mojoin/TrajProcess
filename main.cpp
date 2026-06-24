#include <QApplication>

#include "TrajCommon.h"
#include "TrajHeader.h"
#include "TrajProcessDlg.h"

#include "gdal_alg.h"
#include "gdal_priv.h"
#include "ogrsf_frmts.h"

// #define HAVE_VLD

#include "../../UseVld.h"

void Usage()
{
	printf("Version string :(compiled on %s %s)", __DATE__, __TIME__);
	printf("输入参数错误, must be >= 5!\n");
	printf("[-type] 0清洗筛选全部(默认) 1仅清洗 2仅筛选[in]\n"
	       "<-traj> D:\\traj.shp 轨迹矢量路径[in]\n"
	       "<-land> D:\\land.shp 耕地矢量文件路径[in]\n"
	       "<-landdir> D:\\land\\ 耕地矢量文件夹，耕地文件和耕地文件只能同时指定一个[in]\n"
	       "<-farm> D:\\farm.shp 耕地完成矢量路径[out]\n"
	       "[-clean] D:\\clean.shp 清洗后轨迹矢量路径[out]\n"
	       "[-vector 是否启用矢量算法，指定为矢量，不指定为栅格算法]\n"
	       "[-area] 15.0 面积筛选阈值[>=1]，若指定值小于1，按1处理\n"
	       "[-length] 100.0 长度筛选阈值[>=10]，若指定值小于10，按10处理\n"
	       "[-percent] 0.3 耕地筛选阈值[0-1]，若指定值小于0或大于1，按0处理\n"
	       "[-continuos] 5 连续线段个数[3-99]，若指定值小于3或大于99，按5处理\n"
	       "[-of] Shapefile 输出文件格式[ESRI Shapefile|FileGDB|OpenFileGDB]\n"
	       "[-res] 5.0 删格化分辨率[>=1.0]，若指定值小于1，按1处理\n"
	       "[-encoding UTF-8]矢量文件字符编码，默认为utf-8，中文为CP936\n"
	       "[-debug]输出临时图像便于排查问题\n"
	       "\n");

	printf("Usage:\n"
	       "TrajProcess -cmd -traj D:\\traj.shp -land D:\\land.shp "
	       "-fram D:\\fram.shp -clean D:\\clean.gdb "
	       "-area 15 -length 100 -percent 0.3 -of FileGDB\n\n");
}

void InstallConfig(const char* pszEncoding, bool bUseUtf8Path)
{
	// 设置GDAL库配置项
	char exe_path[300] = { 0 };
	CPLGetExecPath(exe_path, 300);

	std::string exec_dir = CPLGetDirname(exe_path);
	std::string data_dir = CPLFormFilename(exec_dir.c_str(), "data", nullptr);
	std::string proj_dir = CPLFormFilename(exec_dir.c_str(), "proj", nullptr);
	std::string plug_dir = CPLFormFilename(exec_dir.c_str(), "gdalplugins", nullptr);
	std::string dump_dir = CPLFormFilename(exec_dir.c_str(), "dump", nullptr);
	std::string logs_dir = CPLFormFilename(exec_dir.c_str(), "log", nullptr);
	std::string log_file = CPLFormFilename(logs_dir.c_str(), "traj_log", "txt");

	std::filesystem::path log_path(logs_dir);
	if (!std::filesystem::exists(log_path))
		std::filesystem::create_directories(log_path);

#if GDAL_VERSION_MAJOR >= 3
	char** papszProjDir = nullptr;

	papszProjDir = CSLAddString(papszProjDir, data_dir.c_str());
	papszProjDir = CSLAddString(papszProjDir, proj_dir.c_str());

	OSRSetPROJSearchPaths(papszProjDir);
	CSLDestroy(papszProjDir);
#endif

	CPLSetConfigOption("CPL_LOG", log_file.c_str());  // 设置日志文件路径
	CPLSetConfigOption("CPL_LOG_ERRORS", "ON");       // 设置错误信息输出到日志
	CPLSetConfigOption("CPL_TIMESTAMP", "ON");        // 设置日志显示时间戳
	CPLSetConfigOption("GDAL_DRIVER_PATH", plug_dir.c_str());
	CPLSetConfigOption("GDAL_FILENAME_IS_UTF8", bUseUtf8Path ? "YES" : "NO");
	CPLSetConfigOption("GDAL_DATA", data_dir.c_str());
	CPLSetConfigOption("GDAL_CACHEMAX", "2000");
	CPLSetConfigOption("CPL_LOG_ERRORS", "ON");
	CPLSetConfigOption("CPL_TIMESTAMP", "ON");
	CPLSetConfigOption("SHAPE_ENCODING", pszEncoding);
#if GDAL_VERSION_NUM >= 3100000
	// GDAL3.10开始因为内存安全原因默认不能使用MEM:::DATAPOINTER开头的数据集
	// 需要设置GDAL_MEM_ENABLE_OPEN=YES打开
	CPLSetConfigOption("GDAL_MEM_ENABLE_OPEN", "YES");
#endif

#ifdef _DEBUG
	CPLSetConfigOption("CPL_DEBUG", "ON");
#else
	CPLSetConfigOption("CPL_DEBUG", "INFO");
#endif

	// 注册GDAL驱动
	if (GDALGetDriverCount() <= 0)
	{
		GDALAllRegister();
		OGRRegisterAll();
	}

#ifdef HAVE_BREAKPAD
	std::filesystem::path dump_path(dump_dir);
	if (!std::filesystem::exists(dump_path))
		std::filesystem::create_directories(dump_path);

#if defined(_WIN32)

	google_breakpad::ExceptionHandler eh(
	    s2ws(dump_dir), nullptr, DumpCallback, nullptr, google_breakpad::ExceptionHandler::HANDLER_ALL);
#elif defined(__APPLE__)
	google_breakpad::ExceptionHandler eh(dump_dir, nullptr, DumpCallback, nullptr, true, nullptr);
#else
	google_breakpad::MinidumpDescriptor descr(dump_dir);
	google_breakpad::ExceptionHandler   eh(descr, nullptr, DumpCallback, nullptr, true, -1);
#endif
#endif
}

void InstallTranslator(QApplication* poApp, const QString& strDir, QList<QTranslator*>& vTranslator)
{
	// 加上语言后缀locale获取国际化qm文件
	QStringList listFilters;
	listFilters.append("*.qm");

	QDir dir(strDir);
	dir.setFilter(QDir::Files | QDir::NoSymLinks);
	dir.setNameFilters(listFilters);

	QFileInfoList listQmInfos = dir.entryInfoList();
	for (auto& oQmInfo : listQmInfos)
	{
		QTranslator* poTranslator = new QTranslator();
		if (poTranslator->load(oQmInfo.filePath()))
		{
			poApp->installTranslator(poTranslator);
			vTranslator.push_back(poTranslator);
		}
		else
		{
			delete poTranslator;
			qDebug() << QString(QObject::tr("Loading translate file %1 failed ...")).arg(oQmInfo.filePath());
		}
	}
}

int mianCmd(int argc, char** argv)
{
	const char* pszTrajFile = nullptr;  // 轨迹矢量
	const char* pszLandFile = nullptr;  // 耕地图斑
	const char* pszLandDir  = nullptr;  // 耕地图斑
	const char* pszClenFile = nullptr;  // 清理后轨迹矢量
	const char* pszFarmFile = nullptr;  // 筛选后耕地矢量
	const char* pszFormat   = "ESRI Shapefile";
	const char* pszEncoding = "UTF-8";

	double dfAreaThreshold    = 15.0;   // m/m^2
	double dfLengthThreshold  = 100.0;  // m
	double dfPercentThreshold = 0.3;    // 筛选耕地图斑百分比
	double dfRasterizeRes     = 5.0;    // 删格化分辨率

	int nContinuosCount = 5;  // 连续点数阈值，判断是否为散点集，大于该值认为不是散点集

	int  nProcess = 0;
	bool bVector  = false;
	bool bDebug   = false;

	for (int i = 0; i < argc; i++)
	{
		if (EQUAL(argv[i], "-type"))
			nProcess = atoi(argv[++i]);
		else if (EQUAL(argv[i], "-traj"))
			pszTrajFile = argv[++i];
		else if (EQUAL(argv[i], "-land"))
			pszLandFile = argv[++i];
		else if (EQUAL(argv[i], "-landdir"))
			pszLandDir = argv[++i];
		else if (EQUAL(argv[i], "-farm"))
			pszFarmFile = argv[++i];
		else if (EQUAL(argv[i], "-area"))
			dfAreaThreshold = atof(argv[++i]);
		else if (EQUAL(argv[i], "-length"))
			dfLengthThreshold = atof(argv[++i]);
		else if (EQUAL(argv[i], "-percent"))
			dfPercentThreshold = atof(argv[++i]);
		else if (EQUAL(argv[i], "-continuos"))
			nContinuosCount = atoi(argv[++i]);
		else if (EQUAL(argv[i], "-clean"))
			pszClenFile = argv[++i];
		else if (EQUAL(argv[i], "-of"))
			pszFormat = argv[++i];
		else if (EQUAL(argv[i], "-encoding"))
			pszEncoding = argv[++i];
		else if (EQUAL(argv[i], "-res"))
			dfRasterizeRes = atof(argv[++i]);
		else if (EQUAL(argv[i], "-vector"))
			bVector = true;
		else if (EQUAL(argv[i], "-debug"))
			bDebug = true;
	}

	if (nProcess > 3 || nProcess < 0)
	{
		printf("WARNNING: 输入处理类型错误，使用默认.\n");
		nProcess = 0;
	}

	if (pszTrajFile == nullptr)
	{
		printf("ERROR: Input trajectory file path is null.\n");
		Usage();
		return EXIT_FAILURE;
	}

	if (dfLengthThreshold < 10.0)  // 限制最小值为10m
		dfLengthThreshold = 10.0;

	InstallConfig(pszEncoding, false);

	if (nProcess != 1)  // 只做清洗时不对图斑进行判断
	{
		if (pszLandFile == nullptr && pszLandDir == nullptr)
		{
			printf("ERROR: Input land file path or land file directory is null.\n");
			Usage();
			return EXIT_FAILURE;
		}

		if (pszFarmFile == nullptr)
		{
			printf("ERROR: Output land file path is null.\n");
			Usage();
			return EXIT_FAILURE;
		}

		if (dfAreaThreshold < 1.0)  // 限制最小值为1
			dfAreaThreshold = 1.0;

		if (dfPercentThreshold < 0 || dfPercentThreshold >= 1)  // 耕地筛选比例
			dfPercentThreshold = 0.0;

		if (dfRasterizeRes < 1.0)  // 删格化分辨率
			dfRasterizeRes = 1.0;
	}

	std::string strTrajFile = ToUtf8(pszTrajFile);
	std::string strClenFile = ToUtf8(pszClenFile);
	std::string strFarmFile = ToUtf8(pszFarmFile);
	std::string strLandFile = pszLandFile != nullptr ? ToUtf8(pszLandFile) : "";
	std::string strLandDir  = pszLandDir != nullptr ? ToUtf8(pszLandDir) : "";

	std::string strSrcFile = strTrajFile;
	if (!strClenFile.empty())
	{
		printf("Starting Data cleaning...\n");
		if (DataCleaning(
		        strTrajFile.c_str(), strClenFile.c_str(), dfLengthThreshold, dfAreaThreshold, nContinuosCount,
		        pszFormat, pszEncoding))
		{
			strSrcFile = std::move(strClenFile);
			printf("Data cleaning DONE.\n");
		}
		else
		{
			printf("Data cleaning FAILED.\n");
			return EXIT_FAILURE;
		}

		if (nProcess == 1)  // 只做清洗时
		{
			printf("Process DONE.\n");
			return EXIT_SUCCESS;
		}
	}

	if (!strLandDir.empty() && !strLandFile.empty())
	{
		printf("WARNNING: Simultaneously inputted farmland file and farmland folder, ignored farmland file, used "
		       "farmland folder for processing.\n");
		strLandFile.clear();
	}

	if (!strLandFile.empty())
	{
		printf("Starting process status use FILE ...\n");
		bool flag = false;
		if (bVector)
			flag = SelectFarmLandFileVector(
			    strSrcFile.c_str(), strLandFile.c_str(), pszFarmFile, dfAreaThreshold, dfPercentThreshold, pszFormat,
			    pszEncoding);
		else
			flag = SelectFarmLandFileRaster(
			    strSrcFile.c_str(), strLandFile.c_str(), pszFarmFile, dfRasterizeRes, dfPercentThreshold, pszFormat,
			    pszEncoding, bDebug);

		if (flag)
		{
			printf("Process DONE.\n");
			return EXIT_SUCCESS;
		}
		else
		{
			printf("Process FAILED.\n");
			return EXIT_FAILURE;
		}
	}

	if (!strLandDir.empty())
	{
		printf("Starting process status use FOLDER ...\n");
		bool flag = false;

		if (bVector)
			flag = SelectFarmLandFolderVector(
			    strSrcFile.c_str(), strLandDir.c_str(), pszFarmFile, dfAreaThreshold, dfPercentThreshold, pszFormat,
			    pszEncoding);
		else
			flag = SelectFarmLandFolderRaster(
			    strSrcFile.c_str(), strLandDir.c_str(), pszFarmFile, dfRasterizeRes, dfPercentThreshold, pszFormat,
			    pszEncoding, bDebug);

		if (flag)
		{
			printf("Process DONE.\n");
			return EXIT_SUCCESS;
		}
		else
		{
			printf("Process FAILED.\n");
			return EXIT_FAILURE;
		}
	}

	return EXIT_FAILURE;
}

int mainGui(int argc, char** argv)
{
#ifdef Debug_Vld_Enable
	VLD_UINT deftMsk = VLDGetOptions();
	deftMsk |= VLD_OPT_UNICODE_REPORT;
	VLDSetOptions(deftMsk, 1000, 100);
#endif

#if (QT_VERSION >= QT_VERSION_CHECK(5, 6, 0))
	QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
	QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

	QApplication app(argc, argv);
	app.setOrganizationName("CVOXTech");
	app.setOrganizationDomain("www.cvoxtech.com");
	app.setApplicationName("TrajProcess");

	QTextCodec* codec = QTextCodec::codecForName("system");
	if (codec == nullptr)
		codec = QTextCodec::codecForLocale();

	if (codec != nullptr)
		QTextCodec::setCodecForLocale(codec);

	// 获取软件所在目录和配置项目录
	QString strExePath = QApplication::applicationDirPath();
	QString strI18NDir = strExePath + "/i18n";
	// 添加翻译
	QList<QTranslator*> vTranslator;
	InstallTranslator(&app, strI18NDir, vTranslator);

	// 设置系统所需的配置项
	InstallConfig("UTF-8", true);

	// DataCleaning(
	//     "F:\\Code\\SmartX\\trunk\\Doc\\TestData\\1725205.shp",
	//     "F:\\Code\\SmartX\\trunk\\Doc\\TestData\\1725205_c.shp", 5, 15, 20, "ESRI Shapefile", "UTF-8", nullptr,
	//     nullptr);
	// ExtractPolygon(
	//    "F:\\Code\\SmartX\\trunk\\Doc\\TestData\\1226_c.shp", "F:\\Code\\SmartX\\trunk\\Doc\\TestData\\1226_b_30.shp",
	//    "ESRI Shapefile", false, 0, 30, "UTF-8");

	TrajProcessDlg oDlg;
	oDlg.show();

	int rst = app.exec();

	// 卸载翻译文件
	for (auto& pTranslator : vTranslator)
	{
		delete pTranslator;
		pTranslator = nullptr;
	}

	vTranslator.clear();

	return rst;
}

int main(int argc, char** argv)
{
	if (argc >= 2 && EQUAL(argv[1], "-cmd"))
	{
		return mianCmd(argc, argv);
	}
	else
	{
		return mainGui(argc, argv);
	}
}
