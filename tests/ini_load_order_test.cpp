// GeneralsX @feature OmO 23/11/2026 INI parse-order test (ini_load_order_test.cpp). Runs the
// REAL INI::loadDirectory over a mixed tree (retail archive + GameData loose files + mod
// archive + mod loose files) with the REAL composite FileSystem and the REAL
// StdLocalFileSystem compiled -D__ANDROID__ (the android_fallback_test per-TU technique), so
// the Android loose listing path is live on the Linux host. Stubs stand in for the .big
// archives only: every archive "entry" is a file on disk with a TAG= first line.
//
// Locks the five contracts of the 23/11/2026 file-loading fix:
//   1. one listing entry per logical file: the loose listing emits canonical single-separator
//      keys (no "Data/INI/Object//name.ini") and the set folds '/' with '\', so the archive
//      spelling and the loose spelling of one file collapse instead of parsing twice;
//   2. the exact parse order of INI::loadDirectory: top-level files in set order, then
//      subdirectory files in set order (captured from the "[INI] load('...')" stderr lines);
//   3. resolution precedence for one logical name: GameData loose > mod loose > archives;
//   4. the exact extension spelling wins over a case twin (Twin.ini vs Twin.INI) regardless
//      of directory order;
//   5. FileSystem::clearFileExistCache() drops a "not found" answer cached before an archive
//      mount (a mod mounted after the first INI parses).
#define DOCTEST_CONFIG_IMPLEMENT
#include <Utility/CppMacros.h>
#include "PreRTS.h"

#include <fcntl.h>
#include <unistd.h>

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <doctest/doctest.h>

#include "Common/ArchiveFile.h"
#include "Common/ArchiveFileSystem.h"
#include "Common/AsciiString.h"
#include "Common/FileSystem.h"
#include "Common/GameMemory.h"
#include "Common/INI.h"
#include "StdDevice/Common/StdLocalFile.h"
#include "StdDevice/Common/StdLocalFileSystem.h"

// Stubs for symbols defined in the app Main layer (mirrors tests/android_fallback_test.cpp).
HWND ApplicationHWnd = nullptr;
const Char *g_csfFile = "";
const Char *g_strFile = "";
void OSDisplaySetBusyState(Bool, Bool) {}
struct SDL_Window;
SDL_Window *TheSDL3Window = nullptr;
int __argc = 0;
char **__argv = nullptr;

namespace fs = std::filesystem;

static void wf(const fs::path &p, const std::string &content)
{
	fs::create_directories(p.parent_path());
	std::ofstream f(p);
	f << content;
}

// Archive stand-in: no real .big I/O. Every entry's content is a file on disk under contentDir.
class StubArchiveFile : public ArchiveFile
{
	AsciiString m_name;

public:
	std::string contentDir;
	mutable std::vector<std::string> openLog;

	StubArchiveFile(const char *name, const std::string &dir) : m_name(name), contentDir(dir) {}
	Bool getFileInfo(const AsciiString &, FileInfo *) const override { return FALSE; }
	File *openFile(const Char *filename, Int) override
	{
		openLog.push_back(filename);
		std::string rel = filename;
		for (char &c : rel) {
			if (c == '\\')
				c = '/';
			else if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
		}
		const std::string p = contentDir + "/" + rel + ".txt";
		StdLocalFile *file = newInstance(StdLocalFile);
		if (file->open(p.c_str(), File::READ) == FALSE) {
			deleteInstance(file);
			return nullptr;
		}
		file->deleteOnClose();
		return file;
	}
	void closeAllFiles() override {}
	AsciiString getName() override { return m_name; }
	AsciiString getPath() override { return m_name; }
	void setSearchPriority(Int) override {}
	void close() override {}
	void add(const char *path)
	{
		// Mirrors StdBIGFileSystem: entry name lower-cased, directory lower-cased WITH its
		// trailing separator (ArchiveFile::addFile never terminates without it).
		ArchivedFileInfo info;
		info.m_archiveFilename = m_name;
		const std::string p(path);
		const size_t s = p.find_last_of("\\/");
		std::string name = (s == std::string::npos) ? p : p.substr(s + 1);
		std::string dir = (s == std::string::npos) ? std::string() : p.substr(0, s + 1);
		for (char &c : dir)
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
		for (char &c : name)
			if (c >= 'A' && c <= 'Z')
				c = static_cast<char>(c - 'A' + 'a');
		info.m_filename = name.c_str();
		addFile(AsciiString(dir.c_str()), &info);
	}
};

class StubArchiveFileSystem : public ArchiveFileSystem
{
public:
	ArchiveFile *openArchiveFile(const Char *) override { return nullptr; }
	void closeArchiveFile(const Char *) override {}
	void closeAllArchiveFiles() override {}
	void postProcessLoad() override {}
	void init() override {}
	void reset() override {}
	void update() override {}
	void closeAllFiles() override {}
	Bool loadBigFilesFromDirectory(AsciiString, AsciiString, Bool, Bool) override { return FALSE; }
	void mount(const char *name, StubArchiveFile *af, Bool overwrite)
	{
		loadIntoDirectoryTree(af, overwrite);
		m_archiveFileMap[AsciiString(name)] = af;
	}
};

// INI::load / INI::loadDirectory print "[INI] load('<file>') START" to stderr; capture it.
struct Capture
{
	int saved;
	explicit Capture(const std::string &path)
	{
		::fflush(stderr);
		saved = ::dup(2);
		const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		::dup2(fd, 2);
		::close(fd);
	}
	~Capture()
	{
		::fflush(stderr);
		::dup2(saved, 2);
		::close(saved);
	}
};

static std::vector<std::string> loadLines(const std::string &path)
{
	std::vector<std::string> out;
	std::ifstream in(path);
	std::string line;
	const std::string key = "[INI] load('";
	while (std::getline(in, line)) {
		const size_t p = line.find(key);
		const size_t e = line.find("') START");
		if (p != std::string::npos && e != std::string::npos && e > p)
			out.push_back(line.substr(p + key.size(), e - p - key.size()));
	}
	return out;
}

static std::string basenameOf(const std::string &key)
{
	const size_t s = key.find_last_of("\\/");
	return (s == std::string::npos) ? key : key.substr(s + 1);
}

static std::string tagOf(File *f)
{
	if (!f)
		return "(MISS)";
	char buf[96] = {0};
	Int n = f->read(buf, static_cast<Int>(sizeof(buf) - 1));
	if (n < 0)
		n = 0;
	buf[n] = '\0';
	std::string s(buf);
	const size_t e = s.find('\n');
	if (e != std::string::npos)
		s.erase(e);
	const size_t p = s.find("TAG=");
	return (p == std::string::npos) ? s : s.substr(p + 4);
}

struct Scenario
{
	fs::path base, gd, mod, cwd, arch, cap;
	StdLocalFileSystem *lfs = nullptr;
	StubArchiveFileSystem *afs = nullptr;
	FileSystem *composite = nullptr;
	StubArchiveFile *retail = nullptr, *modbig = nullptr, *late = nullptr;
	fs::path restoreCwd;
};

static void scenarioSetup(Scenario &s, const fs::path &root, const char *title, bool cwdIsGameData,
	bool gdHasAmerica, bool twinReversed)
{
	s.base = root / title;
	s.gd = s.base / "GameData";
	s.mod = s.gd / "Mods" / "Contra";
	s.cwd = cwdIsGameData ? s.gd : s.base / "cwd";
	s.arch = s.base / "archive";
	s.cap = s.base / "capture.txt";
	fs::create_directories(s.cwd);

	wf(s.gd / "Data/INI/Object/Plain.ini", "; TAG=GameData loose Plain\n");
	wf(s.gd / "Data/INI/Object/UPPER.INI", "; TAG=GameData loose UPPER.INI\n");
	if (twinReversed) {
		wf(s.gd / "Data/INI/Object/Twin.INI", "; TAG=GameData loose Twin.INI\n");
		wf(s.gd / "Data/INI/Object/Twin.ini", "; TAG=GameData loose Twin.ini\n");
	} else {
		wf(s.gd / "Data/INI/Object/Twin.ini", "; TAG=GameData loose Twin.ini\n");
		wf(s.gd / "Data/INI/Object/Twin.INI", "; TAG=GameData loose Twin.INI\n");
	}
	wf(s.gd / "Data/INI/Object/Sub/Nested.ini", "; TAG=GameData loose Sub/Nested\n");
	if (gdHasAmerica)
		wf(s.gd / "Data/INI/Object/America.ini", "; TAG=GameData loose America\n");
	// selected mod: loose files only
	wf(s.mod / "Data/INI/Object/America.ini", "; TAG=MOD loose America\n");
	wf(s.mod / "Data/INI/Object/ModOnly.ini", "; TAG=MOD loose ModOnly\n");
	wf(s.mod / "Data/INI/Object/Sub/ModNested.ini", "; TAG=MOD loose Sub/ModNested\n");
	// archive contents
	wf(s.arch / "retail/data/ini/object/america.ini.txt", "; TAG=RETAIL archive America\n");
	wf(s.arch / "retail/data/ini/object/airforcebase.ini.txt", "; TAG=RETAIL archive AirforceBase\n");
	wf(s.arch / "retail/data/ini/object/sub/archnested.ini.txt", "; TAG=RETAIL archive Sub/ArchNested\n");
	wf(s.arch / "mod/data/ini/object/america.ini.txt", "; TAG=MOD archive America\n");
	wf(s.arch / "mod/data/ini/object/bigonly.ini.txt", "; TAG=MOD archive BigOnly\n");
	wf(s.arch / "late/data/ini/object/laterbig.ini.txt", "; TAG=LATE archive LaterBig\n");

	s.retail = new StubArchiveFile("INIZH.big", (s.arch / "retail").string());
	s.retail->add("Data\\INI\\Object\\America.ini");
	s.retail->add("Data\\INI\\Object\\AirforceBase.ini");
	s.retail->add("Data\\INI\\Object\\Sub\\ArchNested.ini");
	s.modbig = new StubArchiveFile("Contra.gib", (s.arch / "mod").string());
	s.modbig->add("Data\\INI\\Object\\America.ini");
	s.modbig->add("Data\\INI\\Object\\BigOnly.ini");
	s.late = new StubArchiveFile("Later.big", (s.arch / "late").string());
	s.late->add("Data\\INI\\Object\\LaterBig.ini");

	s.lfs = new StdLocalFileSystem;
	s.afs = new StubArchiveFileSystem;
	s.composite = new FileSystem;
	s.afs->mount("INIZH.big", s.retail, FALSE);                          // retail: first come
	s.afs->mount((s.mod / "Contra.gib").string().c_str(), s.modbig, TRUE); // selected mod archive: wins
	s.lfs->setAssetRootPath(AsciiString(s.gd.string().c_str()));
	s.lfs->setAssetFallbackPaths(std::vector<AsciiString>{AsciiString(s.mod.string().c_str())});

	s.restoreCwd = fs::current_path();
	fs::current_path(s.cwd);
	TheFileSystem = s.composite;
	TheLocalFileSystem = s.lfs;
	TheArchiveFileSystem = s.afs;
}

static void scenarioTeardown(Scenario &s)
{
	fs::current_path(s.restoreCwd);
	TheFileSystem = nullptr;
	TheLocalFileSystem = nullptr;
	TheArchiveFileSystem = nullptr;
	std::error_code ec;
	fs::remove_all(s.base, ec);
}

// The ten logical files of Data\INI\Object in canonical FilenameList (set) order, and the
// copy each one must resolve to. americaWinner differs per scenario.
struct Expected
{
	const char *entry;
	const char *tag;
};

static const Expected kExpectedGameDataCopy[] = {
	{"Data\\INI\\Object\\airforcebase.ini", "RETAIL archive AirforceBase"},
	{"Data/INI/Object/America.ini", "GameData loose America"},
	{"Data\\INI\\Object\\bigonly.ini", "MOD archive BigOnly"},
	{"Data/INI/Object/ModOnly.ini", "MOD loose ModOnly"},
	{"Data/INI/Object/Plain.ini", "GameData loose Plain"},
	{"Data\\INI\\Object\\sub\\archnested.ini", "RETAIL archive Sub/ArchNested"},
	{"Data/INI/Object/Sub/ModNested.ini", "MOD loose Sub/ModNested"},
	{"Data/INI/Object/Sub/Nested.ini", "GameData loose Sub/Nested"},
	{"Data/INI/Object/Twin.ini", "GameData loose Twin.ini"},
	{"Data/INI/Object/UPPER.INI", "GameData loose UPPER.INI"},
};
static const size_t kExpectedCount = sizeof(kExpectedGameDataCopy) / sizeof(kExpectedGameDataCopy[0]);

static void runScenario(const fs::path &root, const char *title, bool cwdIsGameData, bool gdHasAmerica,
	bool twinReversed)
{
	Scenario s;
	scenarioSetup(s, root, title, cwdIsGameData, gdHasAmerica, twinReversed);

	// 1 + 3: one entry per logical file, in canonical order, resolving to the documented winner.
	// The directory is passed WITH its trailing separator, exactly as INI::loadDirectory does
	// (INI.cpp appends it; the archive listing's tokenizer needs it for its final token).
	FilenameList all;
	TheFileSystem->getFileListInDirectory(AsciiString("Data\\INI\\Object\\"), AsciiString("*.ini"), all, TRUE);
	REQUIRE(all.size() == kExpectedCount);
	size_t i = 0;
	for (FilenameList::const_iterator it = all.begin(); it != all.end(); ++it, ++i) {
		CAPTURE(i);
		CAPTURE(it->str());
		REQUIRE(std::string(it->str()) == kExpectedGameDataCopy[i].entry);
		File *f = TheFileSystem->openFile(it->str(), File::READ);
		const bool isAmericaNoGameDataCopy = (basenameOf(kExpectedGameDataCopy[i].entry) == "America.ini") && !gdHasAmerica;
		const std::string winner = isAmericaNoGameDataCopy ? std::string("MOD loose America") : kExpectedGameDataCopy[i].tag;
		REQUIRE(tagOf(f) == winner);
		if (f)
			f->close();
	}

	// 4: the exact-case twin wins regardless of directory order.
	bool sawTwinLower = false, sawTwinUpper = false;
	for (FilenameList::const_iterator it = all.begin(); it != all.end(); ++it) {
		const std::string n(it->str());
		if (basenameOf(n) == "Twin.ini")
			sawTwinLower = true;
		if (basenameOf(n) == "Twin.INI")
			sawTwinUpper = true;
	}
	CHECK(sawTwinLower);
	CHECK_FALSE(sawTwinUpper);

	// 2: the exact parse order of the real INI::loadDirectory: top-level files in set order,
	// then subdirectory files in set order.
	{
		Capture cap(s.cap.string());
		try {
			INI ini;
			ini.loadDirectory(AsciiString("Data\\INI\\Object"), INI_LOAD_OVERWRITE, nullptr, TRUE);
		} catch (...) {
			FAIL("INI::loadDirectory threw");
		}
	}
	const std::vector<std::string> seq = loadLines(s.cap.string());
	REQUIRE(seq.size() == kExpectedCount);
	static const char * const kParseOrder[] = {
		"airforcebase.ini", "America.ini", "bigonly.ini", "ModOnly.ini", "Plain.ini", "Twin.ini",
		"UPPER.INI", "archnested.ini", "ModNested.ini", "Nested.ini",
	};
	for (size_t k = 0; k < seq.size(); ++k) {
		CAPTURE(k);
		CAPTURE(seq[k]);
		REQUIRE(basenameOf(seq[k]) == kParseOrder[k]);
	}

	// 5: the existence-cache contract around an archive mounted late.
	CHECK_FALSE(TheFileSystem->doesFileExist("Data\\INI\\Object\\LaterBig.ini"));
	s.afs->mount("Later.big", s.late, TRUE);
	// The cached "not found" survives the mount: that is why GameEngine::init clears the cache.
	CHECK_FALSE(TheFileSystem->doesFileExist("Data\\INI\\Object\\LaterBig.ini"));
	TheFileSystem->clearFileExistCache();
	CHECK(TheFileSystem->doesFileExist("Data\\INI\\Object\\LaterBig.ini"));

	scenarioTeardown(s);
}

TEST_SUITE("INI parse order")
{
	TEST_CASE("mixed retail archive, GameData loose, mod archive and mod loose")
	{
		const fs::path root = fs::temp_directory_path() / "gx_ini_load_order";
		std::error_code ec;
		fs::create_directories(root, ec);

		// cwd is a clean directory: the listing comes from the Android loose listing + archives.
		runScenario(root, "A_cwd_clean__no_GameData_copy", false, false, false);
		runScenario(root, "B_cwd_clean__GameData_has_copy", false, true, false);
		// cwd is the GameData folder, as on device: the cwd directory_iterator lists the same
		// files a second time; they must still appear once.
		runScenario(root, "C_cwd_is_GameData__GameData_has_copy", true, true, false);
		// Twin.INI created before Twin.ini: the exact spelling must still win.
		runScenario(root, "D_twin_reversed_creation_order", false, true, true);

		fs::remove_all(root, ec);
	}
}

int main(int argc, char **argv)
{
	initMemoryManager();
	doctest::Context context(argc, argv);
	return context.run();
}
