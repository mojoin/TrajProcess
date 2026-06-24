#include "TrajCommon.h"

#include <iostream>

// 程序崩溃回调函数
#ifdef HAVE_BREAKPAD
#if defined(_WIN32)
bool DumpCallback(
    const wchar_t* dump_path, const wchar_t* id, void* context, EXCEPTION_POINTERS* exinfo,
    MDRawAssertionInfo* assertion, bool succeeded)
{
	std::cout << "Dump path:" << dump_path;
	if (succeeded)
		std::cout << "Create dump file success";
	else
		std::cout << "Failed to create dump file";

	return succeeded;
}
#elif defined(__APPLE__)
bool DumpCallback(const char* dump_path, const char* id, void* context, bool succeeded)
{
	std::cout << "Dump path:" << dump_path;
	if (succeeded)
		std::cout << "Create dump file success";
	else
		std::cout << "Failed to create dump file";

	return succeeded;
}
#else
bool DumpCallback(const google_breakpad::MinidumpDescriptor& descr, void* context, bool succeeded)
{
	std::cout << "Dump path:" << descr.path();
	if (succeeded)
		std::cout << "Create dump file success";
	else
		std::cout << "Failed to create dump file";

	return succeeded;
}
#endif
#endif
