// The visualizations that come with the Windows Media Player, for the backdrop behind the lyrics.
// They run in a process of their own (rundll32 foo_eole.dll,EoleVisual ...), started by the theme: whatever happens in them, the player goes on.
// The theme writes what is playing into sound.bin, 40 times a second at most; the pictures go back in picture0.bin and picture1.bin in turn.
// Interfaces as in effects.h of the Windows Media Player SDK.
#pragma once
extern "C" {
	WIN HANDLE __stdcall CreateFileMappingW(HANDLE, void*, DWORD, DWORD, DWORD, const wchar_t*); WIN void* __stdcall MapViewOfFile(HANDLE, DWORD, DWORD, DWORD, size_t); WIN int __stdcall UnmapViewOfFile(const void*);
	WIN HANDLE __stdcall CreateMutexW(void*, int, const wchar_t*); WIN DWORD __stdcall GetLastError(); WIN DWORD __stdcall SetErrorMode(DWORD); WIN DWORD __stdcall GetTickCount(); WIN void __stdcall Sleep(DWORD);
	WIN int __stdcall DeleteFileW(const wchar_t*); WIN int __stdcall WriteFile(HANDLE, const void*, DWORD, DWORD*, void*); WIN void __stdcall ExitProcess(unsigned); WIN int __stdcall IsWindow(HWND);
	WIN HANDLE __stdcall CreateDIBSection(HANDLE, const void*, unsigned, void**, HANDLE, DWORD); WIN HANDLE __stdcall CreateCompatibleDC(HANDLE); WIN HANDLE __stdcall SelectObject(HANDLE, HANDLE); WIN int __stdcall DeleteObject(HANDLE); WIN int __stdcall GdiFlush(); WIN int __stdcall BitBlt(HANDLE, int, int, int, int, HANDLE, int, int, DWORD);
	WIN HWND __stdcall CreateWindowExW(DWORD, const wchar_t*, const wchar_t*, DWORD, int, int, int, int, HWND, HANDLE, HANDLE, void*); WIN int __stdcall DestroyWindow(HWND); WIN int __stdcall ShowWindow(HWND, int);
	WIN int __stdcall PeekMessageW(void*, HWND, unsigned, unsigned, unsigned); WIN int __stdcall TranslateMessage(const void*); WIN LRESULT __stdcall DispatchMessageW(const void*); WIN int __stdcall WideCharToMultiByte(unsigned, DWORD, const wchar_t*, int, char*, int, const char*, int*);
}
namespace originals {
	struct guid { uint32_t a; uint16_t b, c; uint8_t d[8]; };
	struct levels { uint8_t frequency[2][1024], waveform[2][1024]; int state; int64_t time; };
	struct rect { int l, t, r, b; };
	struct effect { // IWMPEffects and IWMPEffects2
		virtual long __stdcall QueryInterface(const guid&, void**) = 0; virtual uint32_t __stdcall AddRef() = 0; virtual uint32_t __stdcall Release() = 0;
		virtual long __stdcall Render(levels*, HANDLE, rect*) = 0; virtual long __stdcall MediaInfo(int32_t channels, int32_t rate, wchar_t* title) = 0; virtual long __stdcall GetCapabilities(DWORD*) = 0;
		virtual long __stdcall GetTitle(wchar_t**) = 0; virtual long __stdcall GetPresetTitle(int32_t, wchar_t**) = 0; virtual long __stdcall GetPresetCount(int32_t*) = 0; virtual long __stdcall SetCurrentPreset(int32_t) = 0; virtual long __stdcall GetCurrentPreset(int32_t*) = 0;
		virtual long __stdcall DisplayPropertyPage(HWND) = 0; virtual long __stdcall GoFullscreen(int) = 0; virtual long __stdcall RenderFullScreen(levels*) = 0;
	};
	struct effect2 : effect {
		virtual long __stdcall SetCore(void*) = 0; virtual long __stdcall Create(HWND) = 0; virtual long __stdcall Destroy() = 0; virtual long __stdcall NotifyNewMedia(void*) = 0;
		virtual long __stdcall OnWindowMessage(unsigned, WPARAM, LRESULT, LRESULT*) = 0; virtual long __stdcall RenderWindowed(levels*, int) = 0;
	};
	static const guid is_effect = {0xD3984C13, 0xC3CB, 0x48E2, {0x8B, 0xE5, 0x51, 0x68, 0x34, 0x0B, 0x4F, 0x35}}, is_effect2 = {0x695386EC, 0xAA3C, 0x4618, {0xA5, 0xE1, 0xDD, 0x9A, 0x8B, 0x98, 0x76, 0x32}};
	static const guid classes[3] = {{0x0AA02E8D, 0xF851, 0x4CB0, {0x9F, 0x64, 0xBB, 0xA9, 0xBE, 0x7A, 0x98, 0x3D}}, // Alchemy, Bars, Battery
		{0x48501FF0, 0xF6A9, 0x11D2, {0x94, 0x35, 0x00, 0xA0, 0xC9, 0x2A, 0x2F, 0x2D}}, {0x8D2A317B, 0xD98B, 0x4EFA, {0x89, 0xD6, 0xE4, 0x9F, 0x0A, 0xCF, 0x98, 0xA1}}};
	enum { MAGIC = 0x534C5645, STEP = 25, MOST_W = 1280, MOST_H = 1024, HEAD = 64 };
	struct ask { uint32_t magic, turn; int32_t w, h, kind, preset, state, stop; int64_t time; uint8_t sound[4096]; }; // sound.bin
	struct answer { uint32_t magic, turn; int32_t w, h, kind, presets, preset, stage, result, way, lit, spare[5]; }; // the start of a picture
	static wchar_t g_dir[600];
	static long (__stdcall *g_make)(const guid&, void*, DWORD, const guid&, void**); static wchar_t* (__stdcall *g_text)(const wchar_t*); static void (__stdcall *g_untext)(wchar_t*); static int (__stdcall *g_print)(HWND, HANDLE, unsigned);
	static effect* g_now; static effect2* g_two; static HWND g_window; static answer g_answer; static HANDLE g_dc; static uint32_t* g_bits; static HANDLE g_picture;

	static void path(wchar_t* to, const wchar_t* name) { int i = 0; for (; g_dir[i]; i++) to[i] = g_dir[i]; to[i++] = '\\'; for (; (to[i] = *name); i++) name++; }
	static bool read(ask& a) {
		static wchar_t p[700]; path(p, L"sound.bin"); DWORD n = 0; ask t;
		HANDLE f = CreateFileW(p, 0x80000000, 7, nullptr, 3, 0, nullptr); if (f == (HANDLE)-1) return false;
		bool ok = ReadFile(f, &t, sizeof t, &n, nullptr) && n == sizeof t && t.magic == MAGIC; CloseHandle(f); if (ok) memcpy(&a, &t, sizeof t); return ok;
	}
	static uint8_t* map(const wchar_t* name) { // the file is closed again at once, or the theme could not open it
		static wchar_t p[700]; path(p, name); size_t size = HEAD + MOST_W * MOST_H * 4;
		HANDLE f = CreateFileW(p, 0xC0000000, 7, nullptr, 2, 0x100, nullptr); if (f == (HANDLE)-1) return nullptr; // only for a while: kept in memory where possible
		HANDLE m = CreateFileMappingW(f, nullptr, 4, 0, (DWORD)size, nullptr); void* v = m ? MapViewOfFile(m, 2, 0, 0, size) : nullptr;
		if (m) CloseHandle(m); CloseHandle(f); return (uint8_t*)v;
	}
	static void close() {
		if (g_two) { if (g_window) g_two->Destroy(); g_two->Release(); g_two = nullptr; }
		if (g_window) { DestroyWindow(g_window); g_window = nullptr; }
		if (g_now) { g_now->Release(); g_now = nullptr; }
	}
	static void names() { // title and looks of this visualization, one per line
		static wchar_t p[700]; path(p, L"looks.txt"); DWORD n; HANDLE f = CreateFileW(p, 0x40000000, 7, nullptr, 2, 0, nullptr); if (f == (HANDLE)-1) return;
		for (int i = -1; i < g_answer.presets && i < 60; i++) {
			wchar_t* t = nullptr; char line[400]; int l = 0; long r = i < 0 ? g_now->GetTitle(&t) : g_now->GetPresetTitle(i, &t);
			if (r >= 0 && t) { l = WideCharToMultiByte(65001, 0, t, -1, line, 390, nullptr, nullptr) - 1; if (l < 0) l = 0; g_untext(t); }
			line[l++] = '\n'; WriteFile(f, line, l, &n, nullptr);
		}
		CloseHandle(f);
	}
	static void open(int kind) {
		close(); g_answer.kind = kind; g_answer.presets = g_answer.lit = 0; g_answer.way = 0; g_answer.preset = -1; g_answer.stage = 1;
		if (kind < 0 || kind > 2) { g_answer.result = -1; return; }
		g_answer.result = g_make(classes[kind], nullptr, 1, is_effect, (void**)&g_now); if (g_answer.result < 0 || !g_now) { g_now = nullptr; return; }
		g_answer.stage = 2; if (g_now->QueryInterface(is_effect2, (void**)&g_two) < 0) g_two = nullptr;
		wchar_t* title = g_text(L"foobar2000"); g_now->MediaInfo(2, 44100, title); g_untext(title); // the visualization makes its own copy
		int32_t n = 0; if (g_now->GetPresetCount(&n) >= 0 && n > 0) g_answer.presets = n;
		DWORD can = 0; g_now->GetCapabilities(&can); if (can & 8 && g_two) g_answer.way = 1; // draws only into a window of its own
		names();
	}
	static bool canvas(int w, int h) {
		if (g_picture && g_answer.w == w && g_answer.h == h) return true;
		if (w < 16 || h < 16 || w > MOST_W || h > MOST_H) return false;
		struct { uint32_t size; int32_t w, h; uint16_t planes, bits; uint32_t rest[7]; } b = {40, w, -h, 1, 32, {}};
		if (!g_dc) g_dc = CreateCompatibleDC(nullptr); void* bits = nullptr; HANDLE p = CreateDIBSection(g_dc, &b, 0, &bits, nullptr, 0); if (!p) return false;
		SelectObject(g_dc, p); if (g_picture) DeleteObject(g_picture); g_picture = p; g_bits = (uint32_t*)bits; g_answer.w = w; g_answer.h = h;
		if (g_window) { g_two->Destroy(); DestroyWindow(g_window); g_window = nullptr; }
		return true;
	}
	static LRESULT __stdcall proc(HWND w, unsigned m, WPARAM a, LRESULT b) { LRESULT r = 0; if (g_two && w == g_window && g_two->OnWindowMessage(m, a, b, &r) == 0) return r; return DefWindowProcW(w, m, a, b); }
	static bool empty() { int n = g_answer.w * g_answer.h; uint32_t first = g_bits[0] & 0xFFFFFF; for (int i = 1; i < n; i += 7) if ((g_bits[i] & 0xFFFFFF) != first) return false; return true; }
	static bool draw(levels& l) {
		rect r = {0, 0, g_answer.w, g_answer.h}; g_answer.stage = 3;
		if (g_answer.way == 0) { g_answer.result = g_now->Render(&l, g_dc, &r); GdiFlush(); return g_answer.result >= 0; }
		if (!g_window) { // out of sight, its picture is copied
			static window_class c; c.size = sizeof c; c.proc = proc; c.name = L"EoleOriginal"; RegisterClassExW(&c);
			g_answer.stage = 4; g_window = CreateWindowExW(0x08000080, L"EoleOriginal", L"", 0x80000000, -8000, -8000, g_answer.w, g_answer.h, nullptr, nullptr, nullptr, nullptr); if (!g_window) { g_answer.result = -2; return false; }
			ShowWindow(g_window, 4); g_answer.result = g_two->Create(g_window); if (g_answer.result < 0) { DestroyWindow(g_window); g_window = nullptr; return false; }
		}
		g_answer.stage = 5; g_answer.result = g_two->RenderWindowed(&l, 1); if (g_answer.result < 0) return false;
		if (g_print) { g_print(g_window, g_dc, 2); GdiFlush(); } // also what was drawn by the graphics card
		if (!g_print || empty()) { HANDLE d = GetDC(g_window); BitBlt(g_dc, 0, 0, g_answer.w, g_answer.h, d, 0, 0, 0xCC0020); ReleaseDC(g_window, d); GdiFlush(); }
		return true;
	}
	static void run() {
		uint8_t* slot[2] = {map(L"picture0.bin"), map(L"picture1.bin")}; if (!slot[0] || !slot[1]) return;
		static ask a; static levels l; uint32_t turn = 0; int wrong = 0, dark = 0; DWORD seen = GetTickCount(), begun = seen - 1, next = seen; seen = begun; HWND player = nullptr;
		{ const wchar_t* c = g_dir; while (*c) c++; c++; uintptr_t n = 0; for (; *c >= '0' && *c <= '9'; c++) n = n * 10 + (*c - '0'); player = (HWND)n; } // stands behind the folder
		g_answer.kind = -1; uint32_t last = 0; if (read(a)) last = a.turn; a.stop = 0; // what is left there from the last time
		for (;;) {
			DWORD now = GetTickCount(); if (read(a) && a.turn != last) { last = a.turn; seen = now == begun ? now + 1 : now; }
			if (a.stop || now - seen > 20000 || (player && !IsWindow(player))) break;
			struct { HWND w; unsigned m; WPARAM a; LRESULT b; DWORD t; int x, y; } m; while (PeekMessageW(&m, nullptr, 0, 0, 1)) { TranslateMessage(&m); DispatchMessageW(&m); }
			if (a.magic && seen != begun && now - seen < 2000) {
				if (a.kind != g_answer.kind) { open(a.kind); wrong = dark = 0; }
				bool ok = false;
				if (g_now && canvas(a.w, a.h)) {
					if (g_answer.presets && a.preset >= 0 && a.preset % g_answer.presets != g_answer.preset) { g_answer.preset = a.preset % g_answer.presets; g_now->SetCurrentPreset(g_answer.preset); }
					memcpy(l.frequency, a.sound, 4096); l.state = a.state; l.time = a.time; ok = draw(l); wrong = ok ? 0 : wrong + 1;
				}
				answer* out = (answer*)slot[++turn & 1]; uint32_t* to = (uint32_t*)((uint8_t*)out + HEAD); int n = g_answer.w * g_answer.h; uint32_t any = 0;
				if (ok) for (int i = 0; i < n; i++) { any |= g_bits[i]; to[i] = g_bits[i] | 0xFF000000; }
				if (any & 0xFFFFFF) { g_answer.lit = 1; dark = 0; } else dark++;
				// nothing comes of it this way: try the other one
				if ((wrong > 10 || dark > 80) && g_two && g_answer.way == 0 && !g_answer.lit) { g_answer.way = 1; wrong = dark = 0; }
				g_answer.magic = MAGIC; g_answer.turn = turn; memcpy(out, &g_answer, sizeof(answer));
			}
			next += STEP; now = GetTickCount(); if ((int)(next - now) > 0) Sleep(next - now); else next = now;
		}
		close(); UnmapViewOfFile(slot[0]); UnmapViewOfFile(slot[1]);
		static wchar_t p[700]; path(p, L"picture0.bin"); DeleteFileW(p); path(p, L"picture1.bin"); DeleteFileW(p);
	}
	static void start(const wchar_t* c) { // "folder|window of the player"
		while (*c == ' ' || *c == '"') c++;
		int i = 0; for (; *c && *c != '|' && i < 580; c++) g_dir[i++] = *c; if (*c != '|') return; g_dir[i++] = 0; c++;
		for (; *c >= '0' && *c <= '9' && i < 599; c++) g_dir[i++] = *c; g_dir[i] = 0;
		CreateMutexW(nullptr, 1, L"Eole originals"); if (GetLastError() == 183) return; // one is enough
		SetErrorMode(0x8003);
		HANDLE ole = LoadLibraryA("ole32.dll"), text = LoadLibraryA("oleaut32.dll"), user = LoadLibraryA("user32.dll"), time = LoadLibraryA("winmm.dll");
		auto begin = (long (__stdcall *)(void*, DWORD))GetProcAddress(ole, "CoInitializeEx"); *(void**)&g_make = (void*)GetProcAddress(ole, "CoCreateInstance");
		*(void**)&g_text = (void*)GetProcAddress(text, "SysAllocString"); *(void**)&g_untext = (void*)GetProcAddress(text, "SysFreeString"); *(void**)&g_print = (void*)GetProcAddress(user, "PrintWindow");
		if (auto exact = time ? (unsigned (__stdcall *)(unsigned))GetProcAddress(time, "timeBeginPeriod") : nullptr) exact(1);
		if (!begin || !g_make || !g_text || !g_untext) return;
		begin(nullptr, 2); run();
	}
}
extern "C" __declspec(dllexport) void __stdcall EoleVisualW(HWND, HANDLE, const wchar_t* line, int) { originals::start(line); ExitProcess(0); }
