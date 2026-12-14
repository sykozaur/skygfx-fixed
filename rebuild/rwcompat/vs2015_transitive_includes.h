/*
 * skygfx 4.2b was built with VS2015 (toolset v140), whose <vector>/<map> transitively included
 * <stdexcept> -> <xstring> (std::string, std::wstring, std::pair). texdb.cpp and ModuleList.hpp
 * rely on that. Newer MSVC STLs dropped those transitive includes, so they are added here.
 * Pure declarations, no behaviour change. Included at the end of skygfx_rw_compat.h, i.e. through
 * skygfx.h, which every skygfx translation unit includes first.
 */
#pragma once
#ifdef __cplusplus
#include <string>
#include <utility>
#endif
