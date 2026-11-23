/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////////////////////////////////////////////////////////////////////////////////
//																																						//
//  (c) 2001-2003 Electronic Arts Inc.																				//
//																																						//
////////////////////////////////////////////////////////////////////////////////

//----------------------------------------------------------------------------
//
//                       Westwood Studios Pacific.
//
//                       Confidential Information
//                Copyright (C) 2001 - All Rights Reserved
//
//----------------------------------------------------------------------------
//
// Project:   Generals
//
// Module:    Game Engine Common
//
// File name: ArchiveFileSystem.cpp
//
// Created:   11/26/01 TR
//
//----------------------------------------------------------------------------

//----------------------------------------------------------------------------
//         Includes
//----------------------------------------------------------------------------

#include "PreRTS.h"
#include <vector>
#include "Common/ArchiveFile.h"
#include "Common/ArchiveFileSystem.h"
#include "Common/AsciiString.h"
#include "Common/LocalFileSystem.h"
#include "Common/PerfTimer.h"


//----------------------------------------------------------------------------
//         Externals
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Defines
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Private Types
//----------------------------------------------------------------------------


//----------------------------------------------------------------------------
//         Private Data
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Public Data
//----------------------------------------------------------------------------

ArchiveFileSystem *TheArchiveFileSystem = nullptr;


//----------------------------------------------------------------------------
//         Private Prototypes
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Private Functions
//----------------------------------------------------------------------------



//----------------------------------------------------------------------------
//         Public Functions
//----------------------------------------------------------------------------

//------------------------------------------------------
// ArchivedFileInfo
//------------------------------------------------------
ArchiveFileSystem::ArchiveFileSystem()
{
}

ArchiveFileSystem::~ArchiveFileSystem()
{
	ArchiveFileMap::iterator iter = m_archiveFileMap.begin();
	while (iter != m_archiveFileMap.end()) {
		ArchiveFile *file = iter->second;
		delete file;
		iter++;
	}
}

void ArchiveFileSystem::loadIntoDirectoryTree(ArchiveFile *archiveFile, Bool overwrite)
{

	FilenameList filenameList;

	archiveFile->getFileListInDirectory("", "", "*", filenameList, TRUE);

	FilenameListIter it = filenameList.begin();

	while (it != filenameList.end())
	{
		ArchivedDirectoryInfo *dirInfo = &m_rootDirectory;

		AsciiString path;
		AsciiString token;
		AsciiString tokenizer = *it;
		tokenizer.toLower();
		Bool infoInPath = tokenizer.nextToken(&token, "\\/");

		while (infoInPath && (!token.find('.') || tokenizer.find('.')))
		{
			path.concat(token);
			path.concat('\\');

			ArchivedDirectoryInfoMap::iterator tempiter = dirInfo->m_directories.find(token);
			if (tempiter == dirInfo->m_directories.end())
			{
				dirInfo = &(dirInfo->m_directories[token]);
				dirInfo->m_path = path;
				dirInfo->m_directoryName = token;
			}
			else
			{
				dirInfo = &tempiter->second;
			}

			infoInPath = tokenizer.nextToken(&token, "\\/");
		}

		if (overwrite)
		{
			// When overwriting, we want the new archiveFile to be the first matching element
			// for the given token in the multimap. Since std::multimap::insert inserts
			// equivalent keys at the end of the range, we can erase the existing entries,
			// insert the new one, and then re-insert the erased entries, so they follow the new one.
			std::vector<ArchiveFile*> existing;
			std::pair<ArchivedFileLocationMap::iterator, ArchivedFileLocationMap::iterator> overwriteRange = dirInfo->m_files.equal_range(token);
			for (ArchivedFileLocationMap::iterator mapIt = overwriteRange.first; mapIt != overwriteRange.second; ++mapIt)
			{
				existing.push_back(mapIt->second);
			}
			if (!existing.empty())
			{
				dirInfo->m_files.erase(overwriteRange.first, overwriteRange.second);
			}
			dirInfo->m_files.insert(std::make_pair(token, archiveFile));
			for (ArchiveFile* oldArchive : existing)
			{
				dirInfo->m_files.insert(std::make_pair(token, oldArchive));
			}
		}
		else
		{
			dirInfo->m_files.insert(dirInfo->m_files.end(), std::make_pair(token, archiveFile));
		}

#if defined(DEBUG_LOGGING) && ENABLE_FILESYSTEM_LOGGING
		{
			const stl::const_range<ArchivedFileLocationMap> range = stl::get_range(dirInfo->m_files, token, 0);
			if (range.distance() >= 2)
			{
				ArchivedFileLocationMap::const_iterator rangeIt0;
				ArchivedFileLocationMap::const_iterator rangeIt1;

				if (overwrite)
				{
					rangeIt0 = range.begin;
					rangeIt1 = std::next(rangeIt0);

					DEBUG_LOG(("ArchiveFileSystem::loadIntoDirectoryTree - adding file %s, archived in %s, overwriting same file in %s",
						it->str(),
						rangeIt0->second->getName().str(),
						rangeIt1->second->getName().str()
					));
				}
				else
				{
					rangeIt1 = std::prev(range.end);
					rangeIt0 = std::prev(rangeIt1);

					DEBUG_LOG(("ArchiveFileSystem::loadIntoDirectoryTree - adding file %s, archived in %s, overwritten by same file in %s",
						it->str(),
						rangeIt1->second->getName().str(),
						rangeIt0->second->getName().str()
					));
				}
			}
			else
			{
				DEBUG_LOG(("ArchiveFileSystem::loadIntoDirectoryTree - adding file %s, archived in %s", it->str(), archiveFile->getName().str()));
			}
		}
#endif

		it++;
	}
}

// GeneralsX @feature Claude 10/07/2026 Task 9 (D3): close path — the inverse of
// loadIntoDirectoryTree. Removes an archive's entries from the directory tree so
// closeArchiveFile can safely delete the ArchiveFile without dangling pointers.
void ArchiveFileSystem::removeArchiveFromDirInfo(ArchivedDirectoryInfo *dirInfo, ArchiveFile *archiveFile)
{
	for (ArchivedFileLocationMap::iterator it = dirInfo->m_files.begin(); it != dirInfo->m_files.end(); )
	{
		if (it->second == archiveFile)
			it = dirInfo->m_files.erase(it);
		else
			++it;
	}
	for (ArchivedDirectoryInfoMap::iterator it = dirInfo->m_directories.begin(); it != dirInfo->m_directories.end(); ++it)
	{
		removeArchiveFromDirInfo(&(it->second), archiveFile);
	}
}

void ArchiveFileSystem::removeArchiveFromTree(ArchiveFile *archiveFile)
{
	removeArchiveFromDirInfo(&m_rootDirectory, archiveFile);
}

Bool ArchiveFileSystem::unloadMod(const AsciiString& modPath)
{
	ArchiveFileMap::iterator it = m_archiveFileMap.find(modPath);
	if (it == m_archiveFileMap.end())
		return FALSE;
	ArchiveFile *archiveFile = it->second;
	removeArchiveFromTree(archiveFile);
	closeArchiveFile(modPath.str());
	return TRUE;
}

Int ArchiveFileSystem::getOpenArchiveCount() const
{
	return (Int)m_archiveFileMap.size();
}

// GeneralsX @feature Claude 10/07/2026 Task 11 (D6): evict the first mod archive found
// by map iteration order (alphabetical path), NOT true LRU — no access tracking exists.
// Thread safety: called from DynamicMemoryAllocator which on Android runs on the
// allocating thread (in practice the main game thread). Not safe to call from other threads.
Bool ArchiveFileSystem::evictColdestModArchive()
{
	for (ArchiveFileMap::iterator it = m_archiveFileMap.begin(); it != m_archiveFileMap.end(); ++it)
	{
		const char *path = it->first.str();
		if (strstr(path, "Mods/") || strstr(path, "mods/") ||
		    strstr(path, "Mods\\") || strstr(path, "mods\\"))
		{
			DEBUG_LOG(("ArchiveFileSystem::evictColdestModArchive - evicting '%s' (budget exceeded)", path));
			return unloadMod(it->first);
		}
	}
	return FALSE;
}

Bool ModRegistry::loadMod(const AsciiString& path)
{
	if (TheArchiveFileSystem == nullptr)
		return FALSE;
	m_activeMods.push_back(path);
	return TRUE;
}

Bool ModRegistry::unloadMod(const AsciiString& path)
{
	Bool ok = FALSE;
	if (TheArchiveFileSystem != nullptr)
		ok = TheArchiveFileSystem->unloadMod(path);
	// Always remove from tracking, even if the underlying unload failed — prevents
	// unloadAllMods from spinning forever on an orphaned entry (Oracle review finding).
	for (std::vector<AsciiString>::iterator it = m_activeMods.begin(); it != m_activeMods.end(); ++it)
	{
		if (*it == path)
		{
			m_activeMods.erase(it);
			break;
		}
	}
	return ok;
}

Bool ModRegistry::unloadAllMods()
{
	Bool allOk = TRUE;
	while (!m_activeMods.empty())
	{
		if (!unloadMod(m_activeMods.back()))
			allOk = FALSE;
	}
	return allOk;
}

void ArchiveFileSystem::loadMods()
{
	if (TheGlobalData->m_modBIG.isNotEmpty())
	{
		ArchiveFile *archiveFile = openArchiveFile(TheGlobalData->m_modBIG.str());

		if (archiveFile != nullptr) {
			DEBUG_LOG(("ArchiveFileSystem::loadMods - loading %s into the directory tree.", TheGlobalData->m_modBIG.str()));
			loadIntoDirectoryTree(archiveFile, TRUE);
			m_archiveFileMap[TheGlobalData->m_modBIG] = archiveFile;
			DEBUG_LOG(("ArchiveFileSystem::loadMods - %s inserted into the archive file map.", TheGlobalData->m_modBIG.str()));
		}
		else
		{
			DEBUG_LOG(("ArchiveFileSystem::loadMods - could not openArchiveFile(%s)", TheGlobalData->m_modBIG.str()));
		}
	}

	if (TheGlobalData->m_modDir.isNotEmpty())
	{
		// GeneralsX @feature Claude 31/07/2026 retailScan=FALSE: selected-mod sweep loads the
		// mod's archives in full (including a mod-provided INIZH.big), skipping nothing.
		Bool ret = loadBigFilesFromDirectory(TheGlobalData->m_modDir, "*.big", TRUE, /*retailScan=*/FALSE);

		// GeneralsX @feature OmO 22/11/2026 Also load "*.gib" from the mod directory.
		// Community mods do not ship .big files: Rise of the Reds and everything else
		// distributed through GenLauncher ships .gib, the same BIGF container under
		// another extension, chosen so the retail game does not auto-load it. With only
		// the *.big mask above, such a mod folder contained nothing this loader could
		// see and -mod silently did nothing. The archive parser validates the BIGF
		// header, not the file name, so the same call handles them.
		//
		// Order: after the mod's .big archives. A later load replaces an earlier file of
		// the same name (loadIntoDirectoryTree with overwrite), so a mod's .gib archives
		// take precedence over its .big archives. Among the .gib archives GenLauncher's
		// rule applies (more leading '!' marks means higher priority); see
		// StdBIGFileSystem::loadBigFilesFromDirectory. The .big archives keep the ascending
		// name order this fork always used, where a plainer name wins over a '!'-prefixed one.
		// Ported from l3ad3r1/GeneralsZH-Android@cbed49109.
		Bool retGib = loadBigFilesFromDirectory(TheGlobalData->m_modDir, "*.gib", TRUE, /*retailScan=*/FALSE);

		// GeneralsX @feature OmO 23/11/2026 Say so when the selected mod directory mounted nothing.
		// Before, a wrong path, an empty folder, or a folder whose archives live in a subfolder
		// (never mounted, see android.md section 11.2) failed silently. One line at load time; a
		// mod made of loose files only prints it too, which is correct: it mounted no archive.
		if (!ret && !retGib) {
			(void)fprintf(stderr, "[gxbig] mod directory mounted no archives: %s\n", TheGlobalData->m_modDir.str());
		}

		// GeneralsX @feature Claude 10/07/2026 Task 13 Oracle review: push mod dir as
		// loose-file fallback so unpacked assets (textures, INI) resolve without a .big.
		if (TheLocalFileSystem != nullptr)
		{
			std::vector<AsciiString> fallbackPaths;
			fallbackPaths.push_back(TheGlobalData->m_modDir);
			TheLocalFileSystem->setAssetFallbackPaths(fallbackPaths);
		}
	}
}

Bool ArchiveFileSystem::doesFileExist(const Char *filename, FileInstance instance) const
{
	ArchivedDirectoryInfoResult result = const_cast<ArchiveFileSystem*>(this)->getArchivedDirectoryInfo(filename);

	if (!result.valid())
		return false;

	stl::const_range<ArchivedFileLocationMap> range = stl::get_range(result.dirInfo->m_files, result.lastToken, instance);

	return range.valid();
}

ArchivedDirectoryInfo* ArchiveFileSystem::friend_getArchivedDirectoryInfo(const Char* directory)
{
	ArchivedDirectoryInfoResult result = getArchivedDirectoryInfo(directory);

	return result.dirInfo;
}

ArchiveFileSystem::ArchivedDirectoryInfoResult ArchiveFileSystem::getArchivedDirectoryInfo(const Char* directory)
{
	ArchivedDirectoryInfoResult result;
	ArchivedDirectoryInfo* dirInfo = &m_rootDirectory;

	AsciiString token;
	AsciiString tokenizer = directory;
	tokenizer.toLower();
	Bool infoInPath = tokenizer.nextToken(&token, "\\/");

	while (infoInPath && (!token.find('.') || tokenizer.find('.')))
	{
		ArchivedDirectoryInfoMap::iterator tempiter = dirInfo->m_directories.find(token);
		if (tempiter != dirInfo->m_directories.end())
		{
			dirInfo = &tempiter->second;
			infoInPath = tokenizer.nextToken(&token, "\\/");
		}
		else
		{
			// the directory doesn't exist
			result.dirInfo = nullptr;
			result.lastToken = AsciiString::TheEmptyString;
			return result;
		}
	}

	result.dirInfo = dirInfo;
	result.lastToken = token;
	return result;
}

File * ArchiveFileSystem::openFile(const Char *filename, Int access, FileInstance instance)
{
	ArchiveFile* archive = getArchiveFile(filename, instance);

	if (archive == nullptr)
		return nullptr;

	return archive->openFile(filename, access);
}

Bool ArchiveFileSystem::getFileInfo(const AsciiString& filename, FileInfo *fileInfo, FileInstance instance) const
{
	if (fileInfo == nullptr) {
		return FALSE;
	}

	if (filename.isEmpty()) {
		return FALSE;
	}

	ArchiveFile* archive = getArchiveFile(filename, instance);

	if (archive == nullptr)
		return FALSE;

	return archive->getFileInfo(filename, fileInfo);
}

ArchiveFile* ArchiveFileSystem::getArchiveFile(const AsciiString& filename, FileInstance instance) const
{
	ArchivedDirectoryInfoResult result = const_cast<ArchiveFileSystem*>(this)->getArchivedDirectoryInfo(filename.str());

	if (!result.valid())
		return nullptr;

	stl::const_range<ArchivedFileLocationMap> range = stl::get_range(result.dirInfo->m_files, result.lastToken, instance);

	if (!range.valid())
		return nullptr;
	
	return range.get()->second;
}

void ArchiveFileSystem::getFileListInDirectory(const AsciiString& currentDirectory, const AsciiString& originalDirectory, const AsciiString& searchName, FilenameList &filenameList, Bool searchSubdirectories) const
{
	ArchiveFileMap::const_iterator it = m_archiveFileMap.begin();
	while (it != m_archiveFileMap.end()) {
		it->second->getFileListInDirectory(currentDirectory, originalDirectory, searchName, filenameList, searchSubdirectories);
		it++;
	}
}
