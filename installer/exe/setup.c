/* Eole-Setup.exe: installs foobar2000 (its own installer, from foobar2000.org) and the Eole theme (from GitHub),
   on this PC or as a portable copy in one folder. Settings that exist already are never replaced. Build with build.sh. */
#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <windowsx.h>
#include <wininet.h>
#include <shlobj.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>
#ifdef TEST
#define SITE L"http://127.0.0.1:8127"
#define EOLE L"http://127.0.0.1:8127/eole.zip"
#else
#define SITE L"https://www.foobar2000.org"
#define EOLE L"https://github.com/MiguelCarloKua/Eole-foobar-theme/archive/refs/heads/new-look.zip"
#endif
#define LAST_KNOWN L"/downloads/foobar2000-x64_v2.26.5.exe"
#define DONE (WM_APP + 1)
typedef wchar_t W;
enum page { START, WORK, END, FAILED };

/* ---- drawing with GDI+ ---- */
typedef struct { UINT32 version; void *callback; BOOL a, b; } gp_start; typedef struct { float x, y, w, h; } rectf;
int WINAPI GdiplusStartup(ULONG_PTR *, const gp_start *, void *); int WINAPI GdipCreateFromHDC(HDC, void **); int WINAPI GdipDeleteGraphics(void *); int WINAPI GdipSetSmoothingMode(void *, int); int WINAPI GdipCreateSolidFill(DWORD, void **); int WINAPI GdipDeleteBrush(void *);
int WINAPI GdipCreatePath(int, void **); int WINAPI GdipDeletePath(void *); int WINAPI GdipAddPathArc(void *, float, float, float, float, float, float); int WINAPI GdipClosePathFigure(void *); int WINAPI GdipFillPath(void *, void *, void *); int WINAPI GdipFillEllipse(void *, void *, float, float, float, float);

static HWND window; static HINSTANCE me; static enum page page = START; static int hot = -1, down = -1, focus = 0; static double scale = 1;
static struct { RECT r; int id; } spots[8]; static int spotCount;
static W step[300], why[700], more[900], player[MAX_PATH * 2], folder[MAX_PATH * 2]; static volatile int part = -1, portable; static volatile LONG stop;
static HFONT fonts[5];
static int px(double v) { return (int)(v * scale + .5); }
static void plate(void *g, double x, double y, double w, double h, double r, DWORD colour) {
	void *b, *p; float X = px(x), Y = px(y), A = px(w), B = px(h), d = 2 * px(r); GdipCreateSolidFill(colour, &b); GdipCreatePath(0, &p);
	GdipAddPathArc(p, X, Y, d, d, 180, 90); GdipAddPathArc(p, X + A - d, Y, d, d, 270, 90); GdipAddPathArc(p, X + A - d, Y + B - d, d, d, 0, 90); GdipAddPathArc(p, X, Y + B - d, d, d, 90, 90); GdipClosePathFigure(p); GdipFillPath(g, b, p); GdipDeletePath(p); GdipDeleteBrush(b);
}
static int put(HDC dc, const W *t, int font, COLORREF c, double x, double y, double w, double h, UINT flags) {
	RECT r = {px(x), px(y), px(x + w), px(y + h)}; SelectObject(dc, fonts[font]); SetTextColor(dc, c); return DrawTextW(dc, t, -1, &r, flags | DT_NOPREFIX);
}
static int spot(int id, double x, double y, double w, double h) { RECT r = {px(x), px(y), px(x + w), px(y + h)}; spots[spotCount].r = r; spots[spotCount++].id = id; return hot == id; }
static void button(HDC dc, void *g, int id, const W *t, double x, double y, double w, int strong) {
	int on = spot(id, x, y, w, 40); plate(g, x, y, w, 40, 20, strong ? on ? 0xFF3BE477 : 0xFF1ED760 : on ? 0xFF3A3A3A : 0xFF2A2A2A);
	if (focus == id) { plate(g, x - 3, y - 3, w + 6, 46, 23, 0x40FFFFFF); plate(g, x, y, w, 40, 20, strong ? 0xFF1ED760 : 0xFF3A3A3A); }
	put(dc, t, 1, strong ? 0 : 0xFFFFFF, x, y, w, 40, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
enum { HERE = 1, COPY, LICENSE, OPEN, CLOSE, AGAIN, BACK };
static void card(HDC dc, void *g, int id, double x, const W *title, const W *text, const W *label) {
	int on = spot(id, x, 118, 286, 196); if (focus == id) plate(g, x - 2, 116, 290, 200, 14, 0x60FFFFFF);
	plate(g, x, 118, 286, 196, 12, on ? 0xFF2A2A2A : 0xFF1C1C1C); put(dc, title, 2, 0xFFFFFF, x + 22, 138, 242, 30, DT_SINGLELINE); put(dc, text, 0, 0xB3B3B3, x + 22, 172, 242, 84, DT_WORDBREAK);
	int bw = lstrlenW(label) > 8 ? 134 : 110; plate(g, x + 22, 264, bw, 34, 17, on ? 0xFF3BE477 : 0xFF1ED760); put(dc, label, 1, 0, x + 22, 264, bw, 34, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}
static void paint(HDC dc, int w, int h) {
	void *g, *b; RECT all = {0, 0, w, h}; HBRUSH back = CreateSolidBrush(0x121212); FillRect(dc, &all, back); DeleteObject(back); SetBkMode(dc, TRANSPARENT); GdipCreateFromHDC(dc, &g); GdipSetSmoothingMode(g, 4); spotCount = 0;
	plate(g, 32, 30, 52, 52, 13, 0xFF1ED760); plate(g, 45, 43, 27, 7, 3, 0xFF121212); plate(g, 45, 53, 18, 7, 3, 0xFF121212); plate(g, 45, 63, 23, 7, 3, 0xFF121212);
	put(dc, L"Eole for foobar2000", 3, 0xFFFFFF, 100, 28, 500, 34, DT_SINGLELINE);
	put(dc, L"Your own music, in a look you know.", 0, 0xB3B3B3, 100, 61, 500, 22, DT_SINGLELINE);
	if (page == START) {
		card(dc, g, HERE, 32, L"On this PC", L"The usual choice. Installs foobar2000 if you do not have it yet, then Eole. Also updates an Eole you already have.", L"Install");
		card(dc, g, COPY, 334, L"Portable copy", L"The player, Eole and your settings in one folder. For another drive or a USB stick, nothing else changes on this PC.", L"Choose folder");
		int on = spot(LICENSE, 32, 334, 588, 22);
		put(dc, L"foobar2000 is downloaded from foobar2000.org. By installing it you accept its license, click here to read it.", 4, on ? 0xFFFFFF : 0x8A8A8A, 32, 334, 588, 22, DT_SINGLELINE);
	} else if (page == WORK) {
		put(dc, step, 2, 0xFFFFFF, 32, 150, 588, 30, DT_SINGLELINE | DT_END_ELLIPSIS); plate(g, 32, 198, 588, 8, 4, 0xFF3A3A3A);
		if (part >= 0) { double k = part / 1000.0; if (k > .014) plate(g, 32, 198, 588 * k, 8, 4, 0xFF1ED760); }
		else { double t = GetTickCount() % 1600 / 1600.0, a = t * 1.3 - .3, e = a + .3; if (a < 0) a = 0; if (e > 1) e = 1; if (e - a > .02) plate(g, 32 + 588 * a, 198, 588 * (e - a), 8, 4, 0xFF1ED760); }
		put(dc, L"This takes a minute or two. Your settings stay as they are.", 0, 0xB3B3B3, 32, 222, 588, 24, DT_SINGLELINE);
	} else if (page == END) {
		put(dc, L"Done", 3, 0xFFFFFF, 32, 116, 588, 36, DT_SINGLELINE); put(dc, more, 0, 0xB3B3B3, 32, 156, 588, 130, DT_WORDBREAK);
		button(dc, g, OPEN, L"Open foobar2000", 32, 300, 170, 1); button(dc, g, CLOSE, L"Close", 214, 300, 100, 0);
	} else {
		put(dc, L"That did not work", 3, 0xFFFFFF, 32, 116, 588, 36, DT_SINGLELINE); put(dc, why, 0, 0xB3B3B3, 32, 156, 588, 130, DT_WORDBREAK);
		button(dc, g, AGAIN, L"Try again", 32, 300, 120, 1); button(dc, g, BACK, L"Back", 164, 300, 100, 0);
	}
	GdipDeleteGraphics(g); (void)b;
}

/* ---- the work, in a thread of its own ---- */
static void say(const W *t, int p) { lstrcpynW(step, t, 299); part = p; InvalidateRect(window, 0, 0); }
static int fail(const W *t) { lstrcpynW(why, t, 699); return 0; }
static int there(const W *p) { return GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES; }
static void join(W *to, const W *a, const W *b) { _snwprintf(to, MAX_PATH * 2 - 1, L"%ls\\%ls", a, b); to[MAX_PATH * 2 - 1] = 0; }
static int is64(const W *exe) { // read from the program itself
	BYTE b[4096] = {0}; DWORD n = 0; HANDLE f = CreateFileW(exe, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0); if (f == INVALID_HANDLE_VALUE) return 0;
	ReadFile(f, b, sizeof b, &n, 0); CloseHandle(f); DWORD at = *(DWORD *)(b + 60); return n > 200 && b[0] == 'M' && at < 4000 && *(WORD *)(b + at + 4) == 0x8664;
}
static int isRunning(void) {
	PROCESSENTRY32W e = {sizeof e}; int found = 0; HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0); if (s == INVALID_HANDLE_VALUE) return 0;
	if (Process32FirstW(s, &e)) do if (!lstrcmpiW(e.szExeFile, L"foobar2000.exe")) found = 1; while (Process32NextW(s, &e)); CloseHandle(s); return found;
}
static int waitClosed(void) { while (isRunning()) if (MessageBoxW(window, L"foobar2000 is open. Close it with File > Exit, then press OK.", L"Eole", MB_OKCANCEL | MB_ICONINFORMATION) != IDOK) return fail(L"foobar2000 has to be closed first."); return 1; }
static int fetch(const W *url, const W *file, char *text, int room, DWORD usual) { // into a file, or into text
	HINTERNET net = InternetOpenW(L"Eole Setup", INTERNET_OPEN_TYPE_PRECONFIG, 0, 0, 0), from = net ? InternetOpenUrlW(net, url, 0, 0, INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE | INTERNET_FLAG_NO_UI, 0) : 0;
	DWORD code = 0, n = sizeof code, all = 0, sum = 0; static BYTE b[65536]; int ok = 0; HANDLE f = INVALID_HANDLE_VALUE;
	if (from && HttpQueryInfoW(from, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER, &code, &n, 0) && code == 200) {
		n = sizeof all; if (!HttpQueryInfoW(from, HTTP_QUERY_CONTENT_LENGTH | HTTP_QUERY_FLAG_NUMBER, &all, &n, 0)) all = 0;
		if (file) f = CreateFileW(file, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0);
		if (!file || f != INVALID_HANDLE_VALUE) for (;;) {
			DWORD out; if (!InternetReadFile(from, b, sizeof b, &n)) break; if (!n) { ok = !all || sum == all; break; }
			if (file) { if (!WriteFile(f, b, n, &out, 0) || out != n) break; } else { if ((int)(sum + n) >= room) n = room - 1 - sum; memcpy(text + sum, b, n); text[sum + n] = 0; if (!n) { ok = 1; break; } }
			sum += n; if (file) { DWORD t = all ? all : usual; part = t ? (int)(sum >= t ? 990 : (double)sum / t * 1000) : -1; InvalidateRect(window, 0, 0); }
		}
	}
	if (f != INVALID_HANDLE_VALUE) CloseHandle(f); if (from) InternetCloseHandle(from); if (net) InternetCloseHandle(net); return ok && sum > 0;
}
static int run(W *line, const W *in) { // without a window; 1 when it went well
	STARTUPINFOW s = {sizeof s}; PROCESS_INFORMATION p; DWORD code = 1; s.dwFlags = STARTF_USESHOWWINDOW; s.wShowWindow = SW_HIDE;
	if (!CreateProcessW(0, line, 0, 0, 0, CREATE_NO_WINDOW, 0, in, &s, &p)) return 0; WaitForSingleObject(p.hProcess, INFINITE); GetExitCodeProcess(p.hProcess, &code); CloseHandle(p.hProcess); CloseHandle(p.hThread); return code == 0;
}
static int tree(const W *from, const W *to, int keep) { // a folder with everything in it; keep = what is there stays
	W a[MAX_PATH * 2], b[MAX_PATH * 2]; WIN32_FIND_DATAW d; int ok = 1; join(a, from, L"*"); HANDLE h = FindFirstFileW(a, &d); if (h == INVALID_HANDLE_VALUE) return 0; SHCreateDirectoryExW(0, to, 0);
	do { if (!lstrcmpW(d.cFileName, L".") || !lstrcmpW(d.cFileName, L"..")) continue; join(a, from, d.cFileName); join(b, to, d.cFileName);
		if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok = tree(a, b, keep); else if (!keep || !there(b)) { SetFileAttributesW(b, FILE_ATTRIBUTE_NORMAL); ok = CopyFileW(a, b, FALSE); if (!ok) { _snwprintf(why, 699, L"This file could not be written:\n%ls", b); } }
	} while (ok && FindNextFileW(h, &d)); FindClose(h); return ok;
}
static void away(const W *dir) { W t[MAX_PATH * 2 + 1] = {0}; lstrcpynW(t, dir, MAX_PATH * 2 - 1); SHFILEOPSTRUCTW o = {0, FO_DELETE, t, 0, FOF_NO_UI, 0, 0, 0}; SHFileOperationW(&o); }
static int getPlayer(const W *temp, W *exe) {
	static char html[400000]; W url[400] = SITE LAST_KNOWN; say(L"Downloading foobar2000", 0);
	if (fetch(SITE L"/download", 0, html, sizeof html, 0)) { char *p = strstr(html, "/downloads/foobar2000-x64_v"), *e = p ? strstr(p, ".exe") : 0; if (e && e - p < 60) { int i = 0, ok = 1; W name[80]; for (char *c = p; c < e + 4; c++) { if (!(*c >= '0' && *c <= '9') && !(*c >= 'a' && *c <= 'z') && *c != '/' && *c != '-' && *c != '_' && *c != '.') ok = 0; name[i++] = *c; } name[i] = 0; if (ok) _snwprintf(url, 399, L"%ls%ls", SITE, name); } }
	join(exe, temp, L"foobar2000-setup.exe"); return fetch(url, exe, 0, 0, 8300000) ? 1 : fail(L"foobar2000 could not be downloaded. Please check your internet connection and try again.");
}
static int getEole(const W *temp, W *from) {
	W zip[MAX_PATH * 2], dir[MAX_PATH * 2], line[MAX_PATH * 3], sys[MAX_PATH]; WIN32_FIND_DATAW d; say(L"Downloading Eole", 0); join(zip, temp, L"eole.zip");
	if (!fetch(EOLE, zip, 0, 0, 34900000)) return fail(L"Eole could not be downloaded. Please check your internet connection and try again.");
	say(L"Unpacking", -1); join(dir, temp, L"x"); CreateDirectoryW(dir, 0); GetSystemDirectoryW(sys, MAX_PATH); _snwprintf(line, MAX_PATH * 3 - 1, L"\"%ls\\tar.exe\" -xf ..\\eole.zip", sys); // part of Windows 10 and 11
	if (!run(line, dir)) return fail(L"The download could not be unpacked. This needs Windows 10 (1803) or newer.");
	join(zip, dir, L"*"); HANDLE h = FindFirstFileW(zip, &d); from[0] = 0; if (h != INVALID_HANDLE_VALUE) { do if (d.cFileName[0] != '.' && d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) join(from, dir, d.cFileName); while (FindNextFileW(h, &d)); FindClose(h); }
	const W *need[] = {L"themes\\eole\\js\\JSdrawer.js", L"user-components-x64\\foo_uie_jsplitter\\foo_uie_jsplitter.dll", L"installer\\starter\\config.sqlite"};
	for (int i = 0; i < 3; i++) { join(zip, from, need[i]); if (!from[0] || !there(zip)) return fail(L"The download of Eole is not complete. Please try again."); } return 1;
}
static int putEole(const W *from, const W *to, int unused, int *ready) { /* unused = there were no settings before foobar2000 was installed just now; its installer leaves a first settings file */
	W a[MAX_PATH * 2], b[MAX_PATH * 2], old[MAX_PATH * 2], name[60]; SYSTEMTIME t; say(L"Copying the files", -1); SHCreateDirectoryExW(0, to, 0);
	join(b, to, L"themes\\eole\\js"); int had = there(b); join(b, to, L"config.sqlite"); int fresh = !had && (unused || !there(b)); join(b, to, L"themes\\eole");
	if (there(b)) { GetLocalTime(&t); _snwprintf(name, 59, L"themes\\eole-backup-%04d%02d%02d-%02d%02d%02d", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond); join(old, to, name); if (!tree(b, old, 0)) return why[0] ? 0 : fail(L"Your previous version could not be backed up. Nothing was changed."); }
	const W *parts[] = {L"themes", L"user-components-x64", L"milkdrop2"}; for (int i = 0; i < 3; i++) { join(a, from, parts[i]); join(b, to, parts[i]); if (!tree(a, b, 0)) return why[0] ? 0 : fail(L"The files could not be copied."); }
	/* a setup that exists already is never touched */
	join(a, from, L"installer\\starter\\config.sqlite"); join(b, to, L"config.sqlite"); if (fresh) CopyFileW(a, b, FALSE);
	join(b, to, L"configuration\\foo_ui_columns.dll.cfg"); if (!there(b)) { join(a, from, L"installer\\starter\\configuration"); join(b, to, L"configuration"); tree(a, b, 1); join(b, to, L"wsh-data"); if (!there(b)) { join(a, from, L"installer\\starter\\wsh-data"); tree(a, b, 1); } }
	*ready = fresh || had; return 1;
}
static int installed(W *exe) { // where its installer has put it, on any drive; portable copies do not count
	const W *keys[] = {L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\foobar2000 (x64)", L"SOFTWARE\\foobar2000"}, *names[] = {L"InstallLocation", L"InstallDir"}; HKEY roots[] = {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER};
	for (int i = 0; i < 4; i++) { W dir[MAX_PATH], sign[MAX_PATH * 2]; DWORD n = sizeof dir; if (RegGetValueW(roots[i & 1], keys[i >> 1], names[i >> 1], RRF_RT_REG_SZ | RRF_SUBKEY_WOW6464KEY, 0, dir, &n)) continue; join(exe, dir, L"foobar2000.exe"); join(sign, dir, L"portable_mode_enabled"); if (is64(exe) && !there(sign)) return 1; }
	return 0;
}
static int work(const W *temp) {
	W exe[MAX_PATH * 2], from[MAX_PATH * 2], to[MAX_PATH * 2], line[MAX_PATH * 3]; int ready = 0; why[0] = 0; if (!waitClosed()) return 0;
	if (portable) {
		W sign[MAX_PATH * 2]; join(player, folder, L"foobar2000.exe"); join(sign, folder, L"portable_mode_enabled");
		if (!there(player)) {
			if (!getPlayer(temp, exe)) return 0; say(L"Setting up foobar2000", -1); if (SHCreateDirectoryExW(0, folder, 0) && !there(folder)) return fail(L"This folder could not be created. Please choose another one.");
			_snwprintf(line, MAX_PATH * 3 - 1, L"\"%ls\" /S /PORTABLE /D=%ls", exe, folder); run(line, temp); /* the folder comes last and without quotes, as its installer wants it */
			for (int i = 0; i < 60 && !(there(player) && there(sign)); i++) Sleep(500); if (!there(player) || !there(sign)) return fail(L"foobar2000 could not be set up in this folder. Please choose another one.");
		} else if (!there(sign)) return fail(L"There is a foobar2000 in this folder that is not portable. Please choose another folder.");
		join(to, folder, L"profile"); if (!getEole(temp, from) || !putEole(from, to, 0, &ready)) return 0;
		_snwprintf(more, 899, L"Everything is in this folder, you can move or copy it as a whole:\n%ls\n\nTo start it later, open foobar2000.exe there.", folder); return 1;
	}
	W *path = 0; if (SHGetKnownFolderPath(&FOLDERID_ProgramFiles, 0, 0, &path) != S_OK) return fail(L"Windows did not say where programs are kept."); _snwprintf(player, MAX_PATH * 2 - 1, L"%ls\\foobar2000\\foobar2000.exe", path); CoTaskMemFree(path);
	if (SHGetKnownFolderPath(&FOLDERID_RoamingAppData, 0, 0, &path) != S_OK) return fail(L"Windows did not say where settings are kept."); join(to, path, L"foobar2000-v2"); CoTaskMemFree(path);
	W usual[MAX_PATH * 2]; join(usual, to, L"config.sqlite"); int unused = !there(usual); lstrcpyW(usual, player); if (!is64(player) && !installed(player)) {
		lstrcpyW(player, usual);
		if (!getPlayer(temp, exe)) return 0; say(L"Installing foobar2000, Windows asks for your permission", -1);
		SHELLEXECUTEINFOW s = {sizeof s}; s.fMask = SEE_MASK_NOCLOSEPROCESS; s.hwnd = window; s.lpVerb = L"runas"; s.lpFile = exe; W how[MAX_PATH * 2], *cut = wcsrchr(usual, '\\'); if (cut) *cut = 0; _snwprintf(how, MAX_PATH * 2 - 1, L"/S /D=%ls", usual); s.lpParameters = how; s.nShow = SW_SHOWNORMAL;
		if (!ShellExecuteExW(&s)) return fail(L"foobar2000 was not installed, because Windows did not get your permission."); if (s.hProcess) { WaitForSingleObject(s.hProcess, INFINITE); CloseHandle(s.hProcess); }
		for (int i = 0; i < 60 && !is64(player); i++) Sleep(500); if (!is64(player)) return fail(L"foobar2000 was not installed in the usual place. Please install the 64-bit version from foobar2000.org, then try again."); if (!waitClosed()) return 0;
	}
	if (!getEole(temp, from) || !putEole(from, to, unused, &ready)) return 0;
	if (ready) lstrcpyW(more, L"Open foobar2000 and choose the folder with your music. After that, new versions of Eole show up in the player by themselves.");
	else _snwprintf(more, 899, L"This foobar2000 had settings already, so two steps are left for you:\n1. Open it. If it asks, choose Columns UI. Otherwise: File > Preferences > Display.\n2. Preferences > Display > Columns UI > Import configuration, and choose\n%ls\\themes\\eole\\columnsUI_eole.fcl", to);
	return 1;
}
static DWORD WINAPI worker(void *x) {
	W temp[MAX_PATH * 2], name[60]; GetTempPathW(MAX_PATH, temp); _snwprintf(name, 59, L"eole-setup-%08lx", GetTickCount() ^ GetCurrentProcessId()); lstrcatW(temp, name); CreateDirectoryW(temp, 0);
	CoInitializeEx(0, COINIT_APARTMENTTHREADED); int ok = work(temp); away(temp); PostMessageW(window, DONE, ok, 0); (void)x; return 0;
}
static void begin(void) { page = WORK; say(L"Starting", -1); SetTimer(window, 1, 40, 0); CloseHandle(CreateThread(0, 0, worker, 0, 0, 0)); }
static int emptyFolder(const W *p) { W t[MAX_PATH * 2]; WIN32_FIND_DATAW d; join(t, p, L"*"); HANDLE h = FindFirstFileW(t, &d); int n = 0; if (h == INVALID_HANDLE_VALUE) return 1; do if (lstrcmpW(d.cFileName, L".") && lstrcmpW(d.cFileName, L"..")) n++; while (!n && FindNextFileW(h, &d)); FindClose(h); return !n; }
static int chooseFolder(void) {
	W t[MAX_PATH * 2]; BROWSEINFOW b = {0}; b.hwndOwner = window; b.lpszTitle = L"Where should the portable copy go? A new folder \"foobar2000 Eole\" is made there. To update a copy, choose its folder."; b.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
	LPITEMIDLIST l = SHBrowseForFolderW(&b); if (!l) return 0; int ok = SHGetPathFromIDListW(l, t); CoTaskMemFree(l); if (!ok) return 0; int n = lstrlenW(t); if (n && t[n - 1] == '\\') t[n - 1] = 0;
	W sign[MAX_PATH * 2]; join(sign, t, L"portable_mode_enabled"); if (there(sign)) { lstrcpynW(folder, t, MAX_PATH); return 1; } join(folder, t, L"foobar2000 Eole"); join(sign, folder, L"portable_mode_enabled");
	if (!there(sign) && !emptyFolder(folder)) { MessageBoxW(window, L"There is a folder \"foobar2000 Eole\" already that holds something else. Please choose another place.", L"Eole", MB_ICONINFORMATION); return 0; } return 1;
}
static void press(int id) {
	if (page == WORK) return;
	if (id == HERE) { portable = 0; begin(); } else if (id == COPY) { if (chooseFolder()) { portable = 1; begin(); } } else if (id == LICENSE) ShellExecuteW(window, L"open", L"https://www.foobar2000.org/license", 0, 0, SW_SHOWNORMAL);
	else if (id == OPEN) { ShellExecuteW(0, L"open", player, 0, 0, SW_SHOWNORMAL); DestroyWindow(window); return; } else if (id == CLOSE) { DestroyWindow(window); return; } else if (id == AGAIN) begin(); else if (id == BACK) { page = START; focus = 0; }
	InvalidateRect(window, 0, 0);
}
static int at(LPARAM l) { POINT p = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; for (int i = 0; i < spotCount; i++) if (PtInRect(&spots[i].r, p)) return spots[i].id; return -1; }
static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM a, LPARAM l) {
	if (m == WM_PAINT) { PAINTSTRUCT p; HDC dc = BeginPaint(w, &p); RECT r; GetClientRect(w, &r); HDC t = CreateCompatibleDC(dc); HBITMAP b = CreateCompatibleBitmap(dc, r.right, r.bottom); SelectObject(t, b); paint(t, r.right, r.bottom); BitBlt(dc, 0, 0, r.right, r.bottom, t, 0, 0, SRCCOPY); DeleteDC(t); DeleteObject(b); EndPaint(w, &p); return 0; }
	if (m == WM_ERASEBKGND) return 1;
	if (m == WM_MOUSEMOVE) { int h = at(l); if (h != hot) { hot = h; InvalidateRect(w, 0, 0); TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, w, 0}; TrackMouseEvent(&t); } return 0; }
	if (m == WM_MOUSELEAVE) { hot = -1; InvalidateRect(w, 0, 0); return 0; }
	if (m == WM_SETCURSOR && LOWORD(l) == HTCLIENT) { SetCursor(LoadCursorW(0, hot > 0 ? (LPCWSTR)IDC_HAND : (LPCWSTR)IDC_ARROW)); return 1; }
	if (m == WM_LBUTTONDOWN) { down = at(l); focus = 0; return 0; }
	if (m == WM_LBUTTONUP) { int h = at(l); if (h > 0 && h == down) press(h); down = -1; return 0; }
	if (m == WM_KEYDOWN) {
		if (a == VK_TAB && spotCount) { int i, k = GetKeyState(VK_SHIFT) < 0 ? spotCount - 1 : 1; for (i = 0; i < spotCount && spots[i].id != focus; i++); focus = spots[i == spotCount ? (k == 1 ? 0 : spotCount - 1) : (i + k) % spotCount].id; InvalidateRect(w, 0, 0); }
		else if ((a == VK_RETURN || a == VK_SPACE) && focus) press(focus); else if (a == VK_ESCAPE && page != WORK) DestroyWindow(w); return 0; }
	if (m == WM_TIMER) { if (page == WORK) InvalidateRect(w, 0, 0); else KillTimer(w, 1); return 0; }
	if (m == DONE) { page = a ? END : FAILED; focus = 0; hot = -1; SetForegroundWindow(w); InvalidateRect(w, 0, 0); return 0; }
	if (m == WM_CLOSE && page == WORK) { if (MessageBoxW(w, L"Stop now? The installation is not finished.", L"Eole", MB_YESNO | MB_ICONQUESTION) != IDYES) return 0; }
	if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
	return DefWindowProcW(w, m, a, l);
}
int WINAPI wWinMain(HINSTANCE i, HINSTANCE p, LPWSTR c, int show) {
	gp_start s = {1}; ULONG_PTR token; GdiplusStartup(&token, &s, 0); CoInitializeEx(0, COINIT_APARTMENTTHREADED); me = i; (void)p; (void)c;
	HDC dc = GetDC(0); scale = GetDeviceCaps(dc, LOGPIXELSX) / 96.0; ReleaseDC(0, dc);
	int sizes[5] = {14, 14, 19, 25, 12}, weight[5] = {400, 600, 600, 700, 400}; for (int k = 0; k < 5; k++) fonts[k] = CreateFontW(-px(sizes[k]), 0, 0, 0, weight[k], 0, 0, 0, 1, 0, 0, 5, 0, L"Segoe UI");
	WNDCLASSEXW k = {sizeof k}; k.lpfnWndProc = proc; k.hInstance = i; k.hIcon = LoadIconW(i, (LPCWSTR)1); k.hIconSm = k.hIcon; k.lpszClassName = L"EoleSetup"; RegisterClassExW(&k);
	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX; RECT r = {0, 0, px(652), px(372)}; AdjustWindowRect(&r, style, 0); int w = r.right - r.left, h = r.bottom - r.top;
	window = CreateWindowExW(0, L"EoleSetup", L"Eole Setup", style, (GetSystemMetrics(SM_CXSCREEN) - w) / 2, (GetSystemMetrics(SM_CYSCREEN) - h) / 2, w, h, 0, 0, i, 0);
	HMODULE d = LoadLibraryW(L"dwmapi.dll"); HRESULT (WINAPI *set)(HWND, DWORD, const void *, DWORD) = d ? (void *)GetProcAddress(d, "DwmSetWindowAttribute") : 0; BOOL on = TRUE; if (set) set(window, 20, &on, sizeof on); // dark title bar
	ShowWindow(window, show); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } return 0;
}
