/***************************************************************************
 *
 * Time: 2018-1-1
 * Project: 遥感平台
 * Purpose: 核心库
 * Author:  李民录
 * Copyright (c) 2018, liminlu0314 at 163.com
 * Describe:版本号信息，必须使用ASNI(GB2312)编码，CRLF换行
 *
 ****************************************************************************/
#ifndef VERSION_H
#define VERSION_H

/*! 是否重新编译 */
#define REBUILD

/*! 提交日期 2025/06/11 16:27:28 */

/*! 算法库版本号定义，使用年.月.日.svn版本号 */
#ifndef IMG_VERSION_MAJOR
#define IMG_VERSION_MAJOR 2025   // 主版本号
#define IMG_VERSION_MINOR 6  // 副版本号
#define IMG_VERSION_REV 11      // 发布类型
#define IMG_VERSION_BUILD 2504  // 编译版本，从SVN获取代码的版本号
#endif

/*! 算法库版本号 */
#ifndef IMG_VERSION_NUM
#define IMG_VERSION_NUM (IMG_VERSION_MAJOR * 1000 + IMG_VERSION_MINOR * 100 + IMG_VERSION_REV * 10 + IMG_VERSION_BUILD)
#endif

/*! 算法库发布时间 */
#ifndef IMG_RELEASE_DATE
#define IMG_RELEASE_DATE (IMG_VERSION_MAJOR * 10000 + IMG_VERSION_MINOR * 100 + IMG_VERSION_REV)  // 发布时间
#endif

/*! 公司名称 */
#ifndef IMG_COMPANY_NAME
#define IMG_COMPANY_NAME "cvox.com"
#endif

/*! 版权信息 */
#ifndef IMG_COPYRIGHT_DATE
#define IMG_COPYRIGHT_DATE "Copyright (C) 2025"
#endif

#ifndef IMG_VERSION_SHORT
#define IMG_VERSION_SHORT "1.2"
#define IMG_VERSION_NUMBER 102
#endif

/*! 发布版本号 */
#ifndef IMG_RELEASE_NAME
#define IMG_RELEASE_NAME "1.2.6.2504"  // 发布版本号
#endif

#endif /*VERSION_H*/
