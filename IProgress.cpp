/******************************************************************************
 *
 * Project: TrajProcess
 * Purpose: TrajProcess Project
 * Filename: IProgress.cpp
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

#include "IProgress.h"

void IProgress::Reset()
{
	m_bCancel   = false;
	m_dPosition = 0.0;
}

void IProgress::SetCancel()
{
	m_bCancel = true;
}

bool IProgress::IsCanceled()
{
	return m_bCancel;
}

double IProgress::Position() const
{
	return m_dPosition;
}

int AlgTermProgress(double dfComplete, const char* pszMessage, void* pProgressArg)
{
	if (pProgressArg == nullptr)
		return TRUE;

	IProgress* pProgress = static_cast<IProgress*>(pProgressArg);
	if (pProgress->IsCanceled())
		return FALSE;

	if (dfComplete >= 0)
		pProgress->SetPosition(dfComplete);

	if (pszMessage != nullptr && pszMessage[0] != '\0')
		pProgress->SetMessage(pszMessage);

	return TRUE;
}
