// The popup menus of the JSplitter panels, drawn like Spotify's: large rows, a rounded highlight, icons and the accent colour.
// JSplitter opens every menu through one imported function. That import is led through styledMenu(), which draws the items
// itself while the menu is open and puts everything back afterwards. When anything looks unfamiliar the menus stay as they were.
#pragma once
struct item_info { unsigned size, mask, type, state, id; HANDLE sub, checked, unchecked; uintptr_t data; wchar_t* text; unsigned length; HANDLE picture; };
static_assert(sizeof(item_info) == 80);
struct menu_look { DWORD size, mask, style; unsigned max; HANDLE back; DWORD help; uintptr_t data; };
struct measure_item { unsigned kind, control, id, width, height; uintptr_t data; };
struct draw_item { unsigned kind, control, id, action, state; HWND window; HANDLE dc; int left, top, right, bottom; uintptr_t data; };
extern "C" {
	WIN int __stdcall GetMenuItemCount(HANDLE); WIN int __stdcall GetMenuItemInfoW(HANDLE, unsigned, int, item_info*); WIN int __stdcall SetMenuItemInfoW(HANDLE, unsigned, int, const item_info*); WIN int __stdcall SetMenuInfo(HANDLE, const menu_look*);
	WIN HANDLE __stdcall CreateFontW(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, const wchar_t*); WIN int __stdcall GetTextFaceW(HANDLE, int, wchar_t*); WIN HANDLE __stdcall SelectObject(HANDLE, HANDLE); WIN int __stdcall DeleteObject(HANDLE);
	WIN HANDLE __stdcall CreateSolidBrush(DWORD); WIN HANDLE __stdcall GetStockObject(int); WIN int __stdcall FillRect(HANDLE, const int*, HANDLE); WIN int __stdcall RoundRect(HANDLE, int, int, int, int, int, int); WIN int __stdcall Polygon(HANDLE, const int*, int);
	WIN DWORD __stdcall SetTextColor(HANDLE, DWORD); WIN int __stdcall SetBkMode(HANDLE, int); WIN int __stdcall DrawTextW(HANDLE, const wchar_t*, int, int*, unsigned); WIN int __stdcall ExcludeClipRect(HANDLE, int, int, int, int);
	WIN HANDLE __stdcall GetDC(HWND); WIN int __stdcall ReleaseDC(HWND, HANDLE); WIN int __stdcall VirtualProtect(void*, size_t, DWORD, DWORD*);
}
struct menu_row { menu_row* next; HANDLE menu; int at; unsigned type; uintptr_t data; wchar_t* text; bool line, sub, icons; wchar_t icon; };
struct menu_style {
	typedef int (__stdcall *track)(HANDLE, unsigned, int, int, int, HWND, const void*);
	track real = nullptr; menu_row* rows = nullptr; bool open = false, glyphs = false;
	float set[3] = {1, 0x2FCB6E, 1}; // dark, accent (0xRRGGBB), size
	HANDLE font = nullptr, signs = nullptr, back = nullptr, hover = nullptr, rule = nullptr;
	int px(double v) const { return (int)(v * set[2] + .5); }
	static DWORD bgr(DWORD c) { return (c & 255) << 16 | (c & 0xFF00) | (c >> 16 & 255); }

	static bool begins(const wchar_t* text, const char* word) { // ignores capitals and the & of shortcuts
		for (; *word; text++) { if (*text == '&') continue; wchar_t c = *text >= 'A' && *text <= 'Z' ? *text + 32 : *text; if (c != (wchar_t)*word++) return false; }
		return true;
	}
	static wchar_t sign(const wchar_t* t) { // from the icon font of Windows
		static const struct { const char* word; wchar_t sign; } list[] = {
			{"play next", 0xE893}, {"play all", 0xE768}, {"playlists", 0xE90B}, {"playback stat", 0xE9D2}, {"playback order", 0xE8B1}, {"playback", 0xE768}, {"play", 0xE768}, {"pause", 0xE769}, {"stop", 0xE71A}, {"next", 0xE893}, {"previous", 0xE892}, {"random", 0xE8B1},
			{"add to", 0xE710}, {"new", 0xE710}, {"send to", 0xE8DE}, {"settings", 0xE713}, {"preferences", 0xE713}, {"properties", 0xE946}, {"equalizer", 0xE9E9}, {"dark theme", 0xE708}, {"lyrics", 0xE8BD}, {"now playing", 0xE7F6}, {"show now playing", 0xE7F6},
			{"visual", 0xE9D9}, {"right sidebar", 0xE8A0}, {"compact player", 0xE73F}, {"fullscreen", 0xE740}, {"full player", 0xE740}, {"full screen", 0xE740}, {"file op", 0xE8B7}, {"file", 0xE8A5}, {"edit", 0xE70F}, {"view", 0xE890}, {"library", 0xE8F1}, {"help", 0xE897},
			{"quick search", 0xE721}, {"search", 0xE721}, {"refresh", 0xE72C}, {"reset", 0xE72C}, {"open containing", 0xE838}, {"tagging", 0xE8EC}, {"convert", 0xE8AB}, {"utilities", 0xE90F}, {"replaygain", 0xE767}, {"sort by", 0xE8CB}, {"group by", 0xF168},
			{"covers", 0xE8B9}, {"list", 0xE8FD}, {"cover wall", 0xE80A}, {"larger", 0xE8A3}, {"smaller", 0xE71F}, {"delete", 0xE74D}, {"remove", 0xE74D}, {"cut", 0xE8C6}, {"copy", 0xE8C8}, {"paste", 0xE77F}, {"rename", 0xE8AC}, {"keep on top", 0xE718}, {"scheduler", 0xE823}, {"exit", 0xE8BB}};
		for (auto& e : list) if (begins(t, e.word)) return e.sign;
		return 0;
	}
	void take(HANDLE menu, int depth) {
		int n = GetMenuItemCount(menu); if (n <= 0 || n > 2000 || depth > 8) return;
		menu_row* before = rows; bool icons = false;
		for (int i = 0; i < n; i++) {
			wchar_t text[512]; text[0] = 0;
			item_info m = {}; m.size = sizeof m; m.mask = 0x100 | 0x40 | 0x20 | 0x4 | 0x1; m.text = text; m.length = 511; // type, string, data, submenu, state
			if (!GetMenuItemInfoW(menu, i, 1, &m)) continue;
			if (m.sub) take(m.sub, depth + 1);
			if (m.type & 0x104 || m.type & 0x60) continue; // drawn by somebody else already, a picture, or columns
			int len = 0; while (text[len]) len++;
			menu_row* r = (menu_row*)operator new(sizeof(menu_row) + (len + 1) * sizeof(wchar_t)); if (!r) continue;
			r->next = rows; r->menu = menu; r->at = i; r->type = m.type; r->data = m.data; r->text = (wchar_t*)(r + 1); memcpy(r->text, text, (len + 1) * sizeof(wchar_t));
			r->line = (m.type & 0x800) != 0; r->sub = m.sub != nullptr; r->icon = r->line || !glyphs ? 0 : sign(text);
			if (r->icon || m.state & 8) icons = true;
			rows = r;
			item_info s = {}; s.size = sizeof s; s.mask = 0x100 | 0x20; s.type = m.type | 0x100; s.data = (uintptr_t)r; SetMenuItemInfoW(menu, i, 1, &s);
		}
		for (menu_row* r = rows; r && r != before; r = r->next) if (r->menu == menu) r->icons = icons;
		menu_look k = {}; k.size = sizeof k; k.mask = 2; k.back = back; SetMenuInfo(menu, &k);
	}
	void giveBack() {
		while (rows) {
			menu_row* r = rows; rows = r->next;
			item_info s = {}; s.size = sizeof s; s.mask = 0x100 | 0x20 | (r->line ? 0 : 0x40); s.type = r->type; s.data = r->data; s.text = r->text; SetMenuItemInfoW(r->menu, r->at, 1, &s);
			menu_look k = {}; k.size = sizeof k; k.mask = 2; SetMenuInfo(r->menu, &k);
			operator delete(r);
		}
	}
	bool ours(uintptr_t data) const { for (menu_row* r = rows; r; r = r->next) if ((uintptr_t)r == data) return true; return false; }
	static int tab(const wchar_t* t) { int i = 0; while (t[i] && t[i] != '\t') i++; return i; }
	int wide(HANDLE dc, const wchar_t* t, int n) { int box[4] = {0, 0, 4000, 100}; DrawTextW(dc, t, n, box, 0x100420); return box[2]; } // calculate, one line, hide prefix
	void measure(HWND w, measure_item* m) {
		menu_row* r = (menu_row*)m->data;
		if (r->line) { m->width = 10; m->height = px(11); return; }
		HANDLE dc = GetDC(w), old = SelectObject(dc, font); int cut = tab(r->text), a = wide(dc, r->text, cut), b = r->text[cut] ? wide(dc, r->text + cut + 1, -1) + px(28) : 0;
		SelectObject(dc, old); ReleaseDC(w, dc);
		int all = px(r->icons ? 46 : 18) + a + b + px(r->sub ? 40 : 20) - 16; // Windows adds the width of a check mark
		m->width = all < px(180) ? px(180) : all; m->height = px(34);
	}
	void draw(const draw_item* d) {
		menu_row* r = (menu_row*)d->data; HANDLE dc = d->dc; bool dark = set[0] != 0, off = (d->state & 6) != 0, on = d->state & 1 && !off, ticked = (d->state & 8) != 0;
		int box[4] = {d->left, d->top, d->right, d->bottom}, mid = (d->top + d->bottom) / 2; DWORD accent = bgr((DWORD)set[1]);
		FillRect(dc, box, back);
		if (r->line) { int line[4] = {box[0] + px(12), mid, box[2] - px(12), mid + 1}; FillRect(dc, line, rule); ExcludeClipRect(dc, box[0], box[1], box[2], box[3]); return; }
		if (on) { HANDLE b = SelectObject(dc, hover), p = SelectObject(dc, GetStockObject(8)); RoundRect(dc, box[0] + px(4), box[1], box[2] - px(3), box[3] + 1, px(8), px(8)); SelectObject(dc, b); SelectObject(dc, p); }
		DWORD ink = off ? dark ? 0x787878 : 0xA0A0A0 : dark ? 0xFFFFFF : 0x141414, soft = off ? ink : dark ? 0xB3B3B3 : 0x646464;
		SetBkMode(dc, 1);
		HANDLE old = SelectObject(dc, font); int left = box[0] + px(r->icons ? 46 : 18), cut = tab(r->text);
		int place[4] = {left, box[1], box[2] - px(16), box[3]};
		SetTextColor(dc, ticked && !off ? accent : ink); DrawTextW(dc, r->text, cut, place, 0x100024);
		if (r->text[cut]) { SetTextColor(dc, soft); DrawTextW(dc, r->text + cut + 1, -1, place, 0x100026); }
		if (ticked || r->icon) {
			int at[4] = {box[0] + px(14), box[1], box[0] + px(36), box[3]}; SetTextColor(dc, ticked ? accent : on ? ink : soft);
			if (glyphs) { SelectObject(dc, signs); wchar_t s = ticked ? 0xE73E : r->icon; DrawTextW(dc, &s, 1, at, 0x825); }
			else { HANDLE b = CreateSolidBrush(accent), ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(8)); int x = at[0] + px(3), y = mid, t = px(2) + 1, p[12] = {x, y, x + px(4), y + px(4), x + px(12), y - px(5), x + px(12), y - px(5) + t, x + px(4), y + px(4) + t, x, y + t}; Polygon(dc, p, 6); SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b); }
		}
		if (r->sub) {
			HANDLE b = CreateSolidBrush(on ? ink : soft), ob = SelectObject(dc, b), op = SelectObject(dc, GetStockObject(8)); int x = box[2] - px(20), h = px(5), p[6] = {x, mid - h, x + h, mid, x, mid + h}; Polygon(dc, p, 3);
			SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b);
		}
		SelectObject(dc, old);
		ExcludeClipRect(dc, box[0], box[1], box[2], box[3]); // or Windows adds its own arrow
	}
	static LRESULT __stdcall owner(HWND w, unsigned m, WPARAM a, LRESULT l, uintptr_t, uintptr_t self) {
		menu_style* s = (menu_style*)self;
		if (m == 0x2C && ((measure_item*)l)->kind == 1 && s->ours(((measure_item*)l)->data)) { s->measure(w, (measure_item*)l); return 1; }
		if (m == 0x2B && ((draw_item*)l)->kind == 1 && s->ours(((draw_item*)l)->data)) { s->draw((draw_item*)l); return 1; }
		if (m == 0x120) { // a letter was pressed: the one on the right of a row, or the underlined one of the original menu
			wchar_t c = a & 0xFFFF; if (c >= 'a' && c <= 'z') c -= 32;
			for (int way = 0; way < 2; way++) for (menu_row* r = s->rows; r; r = r->next) {
				if (r->menu != (HANDLE)l || r->line) continue;
				const wchar_t* t = r->text; int cut = tab(t); wchar_t k = 0;
				if (!way) { if (t[cut] && t[cut + 1] && !t[cut + 2]) k = t[cut + 1]; } else for (int i = 0; i < cut; i++) if (t[i] == '&' && t[i + 1] != '&') { k = t[i + 1]; break; }
				if (k >= 'a' && k <= 'z') k -= 32;
				if (k && k == c) return (LRESULT)((r->sub ? 3 : 2) << 16 | r->at);
			}
		}
		return g_tray.pass(w, m, a, l);
	}
	HANDLE write(const wchar_t* name, double size, int weight, bool& found) {
		HANDLE f = CreateFontW(-px(size), 0, 0, 0, weight, 0, 0, 0, 1, 0, 0, 5, 0, name), dc = GetDC(nullptr), old = SelectObject(dc, f); wchar_t got[64] = {}; GetTextFaceW(dc, 64, got);
		int i = 0; while (name[i] && name[i] == got[i]) i++; found = name[i] == got[i];
		SelectObject(dc, old); ReleaseDC(nullptr, dc); return f;
	}
	static int __stdcall styledMenu(HANDLE menu, unsigned flags, int x, int y, int zero, HWND w, const void* box);
	void lead() { // finds the import in the loaded panel component
		char* m = (char*)GetModuleHandleW(L"foo_uie_jsplitter.dll");
		if (real || !m || !g_tray.library()) return;
		char* pe = m + *(int*)(m + 60); if (*(int*)pe != 0x4550 || *(unsigned short*)(pe + 24) != 0x20B) return;
		unsigned at = *(unsigned*)(pe + 24 + 120); if (!at) return;
		for (unsigned* d = (unsigned*)(m + at); d[3]; d += 5) {
			uintptr_t *names = (uintptr_t*)(m + (d[0] ? d[0] : d[4])), *cells = (uintptr_t*)(m + d[4]);
			if (!d[0]) continue;
			for (; *names; names++, cells++) {
				if (*names >> 63) continue;
				const char *n = m + *names + 2, *want = "TrackPopupMenu"; int i = 0; while (want[i] && n[i] == want[i]) i++;
				if (want[i] || n[i]) continue;
				DWORD was; if (!VirtualProtect(cells, 8, 4, &was)) return;
				real = (track)*cells; *cells = (uintptr_t)styledMenu; g_track = styledMenu; VirtualProtect(cells, 8, was, &was); return;
			}
		}
	}
};
static constinit menu_style g_menus;
int __stdcall menu_style::styledMenu(HANDLE menu, unsigned flags, int x, int y, int zero, HWND w, const void* box) {
	menu_style& s = g_menus;
	if (s.open || !w) return s.real(menu, flags, x, y, zero, w, box);
	s.open = true;
	float v[3]; if (readNumbers("\\wsh-data\\eole-menu.dat", v, 3) == 3 && v[2] >= .5 && v[2] <= 4) for (int i = 0; i < 3; i++) s.set[i] = v[i];
	bool found, dark = s.set[0] != 0;
	s.font = s.write(L"Figtree", 13.5, 500, found); if (!found) { DeleteObject(s.font); s.font = s.write(L"Segoe UI", 13.5, 400, found); }
	s.signs = s.write(L"Segoe Fluent Icons", 15, 400, s.glyphs); if (!s.glyphs) { DeleteObject(s.signs); s.signs = s.write(L"Segoe MDL2 Assets", 15, 400, s.glyphs); }
	s.back = CreateSolidBrush(dark ? 0x2B2B2B : 0xF9F9F9); s.hover = CreateSolidBrush(dark ? 0x434343 : 0xE8E8E8); s.rule = CreateSolidBrush(dark ? 0x454545 : 0xDCDCDC);
	s.take(menu, 0);
	bool hooked = g_tray.hook(w, (void*)owner, 0xE01F, (uintptr_t)&s) != 0;
	if (!hooked) s.giveBack();
	int got = s.real(menu, flags, x, y, zero, w, box);
	if (hooked) { g_tray.unhook(w, (void*)owner, 0xE01F); s.giveBack(); }
	DeleteObject(s.font); DeleteObject(s.signs); DeleteObject(s.back); DeleteObject(s.hover); DeleteObject(s.rule);
	s.open = false;
	return got;
}
