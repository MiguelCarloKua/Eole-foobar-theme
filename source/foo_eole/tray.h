// Icon next to the clock: click shows or hides the player, right click has the playback buttons.
#pragma once
struct tray_data { DWORD size; HWND window; unsigned id, flags, message; HANDLE icon; wchar_t tip[128]; DWORD state, mask; wchar_t info[256]; unsigned version; wchar_t title[64]; DWORD infoFlags; GUID guid; HANDLE balloon; };
static_assert(sizeof(tray_data) == 976);
struct window_class { unsigned size, style; void* proc; int a, b; HANDLE instance, icon, cursor, brush; const wchar_t *menu, *name; HANDLE small; };
extern "C" {
	WIN unsigned short __stdcall RegisterClassExW(const window_class*); WIN HWND __stdcall CreateWindowExW(DWORD, const wchar_t*, const wchar_t*, DWORD, int, int, int, int, HWND, HANDLE, HANDLE, void*);
	WIN LRESULT __stdcall DefWindowProcW(HWND, unsigned, WPARAM, LRESULT); WIN unsigned __stdcall RegisterWindowMessageW(const wchar_t*); WIN int __stdcall DestroyWindow(HWND); WIN HANDLE __stdcall GetModuleHandleW(const wchar_t*);
	WIN int __stdcall ShowWindow(HWND, int); WIN int __stdcall IsWindowVisible(HWND); WIN int __stdcall IsIconic(HWND); WIN int __stdcall SetForegroundWindow(HWND); WIN HWND __stdcall GetForegroundWindow(); WIN int __stdcall GetWindowTextW(HWND, wchar_t*, int);
	WIN HANDLE __stdcall CreatePopupMenu(); WIN int __stdcall AppendMenuW(HANDLE, unsigned, uintptr_t, const wchar_t*); WIN int __stdcall SetMenuDefaultItem(HANDLE, unsigned, unsigned); WIN int __stdcall DestroyMenu(HANDLE);
	WIN int __stdcall GetCursorPos(long*); WIN int __stdcall PostMessageW(HWND, unsigned, WPARAM, LRESULT); WIN DWORD __stdcall GetWindowThreadProcessId(HWND, DWORD*);
}
struct ABSTRACT playback_control : service_base {
	virtual bool get_now_playing(service_ref&) = 0;
	virtual void start(int command, bool paused) = 0; // 1 play, 2 next, 3 previous
	virtual void stop() = 0;
	virtual bool is_playing() = 0;
	virtual bool is_paused() = 0;
	virtual void pause(bool) = 0;
};
static constexpr GUID id_player = {0xbf803668,0x2977,0x4c71,{0xb9,0xab,0x5c,0x77,0xc3,0x38,0xc9,0x70}};

static constinit int (__stdcall *g_track)(HANDLE, unsigned, int, int, int, HWND, const void*) = nullptr; // our own look when there is one
struct tray_icon {
	HWND window = nullptr; bool shown = false, stay = false, notices = false, leaving = false, front = false, hooked = false; unsigned again = 0; HANDLE drawn = nullptr;
	int (__stdcall *notify)(DWORD, tray_data*) = nullptr;
	int (__stdcall *hook)(HWND, void*, uintptr_t, uintptr_t) = nullptr; int (__stdcall *unhook)(HWND, void*, uintptr_t) = nullptr; LRESULT (__stdcall *pass)(HWND, unsigned, WPARAM, LRESULT) = nullptr;
	wchar_t song[300] = {};

	static playback_control* player() { service_ref r = {nullptr}; class_ref c = g_api->find_class(id_player); return c && g_api->create(r, c, 0) ? (playback_control*)r.p : nullptr; }
	static bool playing() { playback_control* p = player(); if (!p) return false; bool on = p->is_playing() && !p->is_paused(); p->service_release(); return on; }
	static void command(int what) { // 1 play or pause, 2 next, 3 previous
		playback_control* p = player(); if (!p) return;
		if (what > 1) p->start(what, false); else if (p->is_playing()) p->pause(!p->is_paused()); else p->start(1, false);
		p->service_release();
	}
	void fill(tray_data& d) {
		memset(&d, 0, sizeof d); d.size = sizeof d; d.window = window; d.id = 1; d.flags = 7; d.message = 0x8001; drawn = d.icon = g_small ? g_small : g_big; if (!d.icon) d.icon = LoadImageW(nullptr, (const wchar_t*)32512, 1, 0, 0, 0x8000);
		const wchar_t* t = song[0] ? song : L"foobar2000"; int i = 0; for (; t[i] && i < 127; i++) d.tip[i] = t[i];
	}
	void show(bool on) {
		if (on == shown || (on && !open())) return;
		tray_data d; title(); fill(d);
		if (notify(on ? 0 : 2, &d) || !on) shown = on;
		HWND main = g_api->main_window();
		if (!on && main && !IsWindowVisible(main)) back(); // never leave a player nobody can reach
	}
	bool open() {
		if (window) return true;
		HANDLE shell = LoadLibraryA("shell32.dll"); if (shell) notify = (decltype(notify))GetProcAddress(shell, "Shell_NotifyIconW");
		if (!notify) return false;
		window_class c = {}; c.size = sizeof c; c.proc = (void*)proc; c.instance = GetModuleHandleW(nullptr); c.name = L"EoleTray";
		RegisterClassExW(&c); again = RegisterWindowMessageW(L"TaskbarCreated");
		window = CreateWindowExW(0x80, L"EoleTray", L"", 0x80000000u, 0, 0, 0, 0, nullptr, nullptr, c.instance, nullptr);
		if (window) SetTimer(window, 1, 300, nullptr);
		return window != nullptr;
	}
	void watch() { // the X of the window hides it, when that is wanted
		HWND main = g_api->main_window(); if (hooked || !main || !library()) return;
		hooked = hook(main, (void*)close, 0xE01E, (uintptr_t)this) != 0;
	}
	bool library() {
		if (pass) return true;
		HANDLE lib = LoadLibraryA("comctl32.dll"); if (!lib) return false;
		hook = (decltype(hook))GetProcAddress(lib, (const char*)410); unhook = (decltype(unhook))GetProcAddress(lib, (const char*)412); pass = (decltype(pass))GetProcAddress(lib, (const char*)413);
		if (!hook || !unhook) pass = nullptr;
		return pass != nullptr;
	}
	static LRESULT __stdcall close(HWND w, unsigned m, WPARAM a, LRESULT l, uintptr_t, uintptr_t self) {
		tray_icon* t = (tray_icon*)self;
		if (m == 0x11 || m == 0x16) t->leaving = m == 0x11 || a; // Windows is shutting down
		if (m == 0x10 && t->stay && t->shown && !t->leaving && !g_api->is_shutting_down()) { ShowWindow(w, 0); return 0; }
		return t->pass(w, m, a, l);
	}
	void hide() { HWND main = g_api->main_window(); if (main && shown) ShowWindow(main, 0); }
	void back() { HWND main = g_api->main_window(); if (!main) return; if (IsIconic(main)) ShowWindow(main, 9); else ShowWindow(main, 5); SetForegroundWindow(main); }
	void title() { // "Song [foobar2000]" without its ending
		HWND main = g_api->main_window(); song[0] = 0; if (!main) return;
		GetWindowTextW(main, song, 300);
		static const wchar_t tail[] = L"[foobar2000"; int cut = -1;
		for (int i = 0; song[i]; i++) { int k = 0; while (tail[k] && song[i + k] == tail[k]) k++; if (!tail[k]) cut = i; }
		if (cut >= 0) { while (cut > 0 && song[cut - 1] == ' ') cut--; song[cut] = 0; }
	}
	void tick() {
		HWND main = g_api->main_window(); front = main && GetForegroundWindow() == main;
		if (!shown) return;
		wchar_t old[300]; memcpy(old, song, sizeof song); title();
		int i = 0; while (old[i] && old[i] == song[i]) i++;
		bool same = old[i] == song[i];
		if (same && drawn == (g_small ? g_small : g_big)) return;
		tray_data d; fill(d);
		if (!same && notices && song[0] && playing() && !front) { d.flags |= 0x10; for (i = 0; song[i] && i < 255; i++) d.info[i] = song[i]; const wchar_t* t = L"Now playing"; for (i = 0; t[i]; i++) d.title[i] = t[i]; d.infoFlags = 0x14; } // own icon, no sound
		notify(1, &d);
	}
	void menu() {
		HANDLE m = CreatePopupMenu(); HWND main = g_api->main_window(); if (!m) return;
		bool there = main && IsWindowVisible(main) && !IsIconic(main);
		if (song[0]) { AppendMenuW(m, 3, 0, song); AppendMenuW(m, 0x800, 0, nullptr); }
		AppendMenuW(m, 0, 1, playing() ? L"Pause" : L"Play"); AppendMenuW(m, 0, 2, L"Next"); AppendMenuW(m, 0, 3, L"Previous"); AppendMenuW(m, 0x800, 0, nullptr);
		AppendMenuW(m, 0, 4, there ? L"Hide the player" : L"Show the player"); AppendMenuW(m, 0, 5, L"Exit"); SetMenuDefaultItem(m, 4, 0);
		long at[2] = {0, 0}; GetCursorPos(at);
		if (!g_track) g_track = (decltype(g_track))GetProcAddress(LoadLibraryA("user32.dll"), "TrackPopupMenu");
		SetForegroundWindow(window); // or the menu would stay open after a click elsewhere
		int n = g_track(m, 0x180, at[0], at[1], 0, window, nullptr); PostMessageW(window, 0, 0, 0); DestroyMenu(m);
		if (n > 0 && n < 4) command(n); else if (n == 4) { if (there) hide(); else back(); } else if (n == 5 && main) { leaving = true; PostMessageW(main, 0x10, 0, 0); }
	}
	static LRESULT __stdcall proc(HWND w, unsigned m, WPARAM a, LRESULT l);
	void end() {
		if (shown) { tray_data d; fill(d); notify(2, &d); shown = false; }
		HWND main = g_api->main_window(); if (hooked && main) unhook(main, (void*)close, 0xE01E);
		if (window) { KillTimer(window, 1); DestroyWindow(window); window = nullptr; }
	}
};
static constinit tray_icon g_tray;
LRESULT __stdcall tray_icon::proc(HWND w, unsigned m, WPARAM a, LRESULT l) {
	tray_icon& t = g_tray;
	if (m == 0x8001) {
		unsigned what = l & 0xFFFF;
		if (what == 0x202) { HWND main = g_api->main_window(); if (main && IsWindowVisible(main) && !IsIconic(main) && t.front) t.hide(); else t.back(); }
		else if (what == 0x205) t.menu();
		else if (what == 0x208) command(1); // middle button
		return 0;
	}
	if (m == 0x113) { t.tick(); return 0; }
	if (m == t.again && t.again && t.shown) { tray_data d; t.fill(d); t.notify(0, &d); return 0; } // the task bar started again
	return DefWindowProcW(w, m, a, l);
}
