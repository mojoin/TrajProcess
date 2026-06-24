/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: IProgress.h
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
#include "cpl_progress.h"

#include <string>

/*!
 * \class IProgress
 *
 * \brief 进度条接口
 *
 * \author zhugh
 */
class IProgress
{
public:
	IProgress()  = default;
	~IProgress() = default;

	/**
	 * @brief		设置当前位置
	 * @Method		SetPosition
	 * @param		dPosition
	 * @Returns		void
	 */
	virtual void SetPosition(const double dPosition) = 0;

	/**
	 * @brief		设置信息
	 * @Method		SetMessage
	 * @param		strMsg
	 * @Returns		void
	 */
	virtual void SetMessage(const std::string& strMsg) = 0;

	/**
	 * @brief     设置风格
	 * @Method    SetStyle
	 * @param     bMarquee
	 * @Returns   void
	 */
	virtual void SetStyle(bool bMarquee) = 0;

	/**
	 * @brief		重置
	 * @Method		Reset
	 * @Returns		void
	 */
	virtual void Reset();

	/**
	 * @brief		取消
	 * @Method		SetCancel
	 * @Returns		void
	 */
	virtual void SetCancel();

	/**
	 * @brief		是否取消
	 * @Method		IsCanceled
	 * @Returns		bool
	 */
	virtual bool IsCanceled();

	/**
	 * @brief		当前进度
	 * @Method		Position
	 * @Returns		double
	 */
	double Position() const;

protected:
	// 是否取消
	bool m_bCancel = false;

	// 当前进度
	double m_dPosition = 0.0;
};

/**
 * @brief     将IProgress进度条转换为gdal能识别的进度条
 * @Method    AlgTermProgress
 * @param     dfComplete
 * @param     pszMessage
 * @param     pProgressArg
 * @Returns   int CC_API
 */
int AlgTermProgress(double dfComplete, const char* pszMessage, void* pProgressArg);
