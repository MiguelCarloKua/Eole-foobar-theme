// Labels: plain ones are dark with light text. One that starts with an invisible mark names a song and shows its cover:
// U+2063 the next song, U+2064 the previous one. The theme keeps both covers in wsh-data.
#pragma once
struct paint_box { HANDLE dc; int erase; int box[4]; int a, b; unsigned char c[32]; };
extern "C" {
	WIN HANDLE __stdcall BeginPaint(HWND, paint_box*); WIN int __stdcall EndPaint(HWND, const paint_box*); WIN int __stdcall GetClientRect(HWND, int*); WIN int __stdcall InvalidateRect(HWND, const int*, int);
	WIN HANDLE __stdcall CreateCompatibleDC(HANDLE); WIN int __stdcall DeleteDC(HANDLE); WIN int __stdcall StretchBlt(HANDLE, int, int, int, int, HANDLE, int, int, int, int, DWORD); WIN int __stdcall SetStretchBltMode(HANDLE, int);
}
static struct { HWND window; wchar_t text[400]; } g_song;
static void labelMargins(HWND w, bool song) {
	float v[3]; if (readNumbers("\\wsh-data\\eole-menu.dat", v, 3) != 3 || v[2] < .5 || v[2] > 4) v[2] = 1;
	auto px = [&](double x) { return (long)(x * v[2] + .5); };
	long m[4] = {px(song ? 46 : 9), px(song ? 11 : 5), px(song ? 14 : 9), px(song ? 12 : 6)};
	SendMessageW(w, 0x41A, 0, (LRESULT)m);
}
static LRESULT __stdcall label(HWND w, unsigned m, WPARAM a, LRESULT l, uintptr_t, uintptr_t) {
	if ((m == 0x439 || m == 0x436 || m == 0x432) && l) { // another text or tool
		const wchar_t* t = *(const wchar_t**)(l + 48);
		if ((uintptr_t)t > 0xFFFF && t != (const wchar_t*)-1) {
			bool song = *t == 0x2063 || *t == 0x2064, was = g_song.window == w;
			if (song) { int i = 0; for (; t[i] && i < 399; i++) g_song.text[i] = t[i]; g_song.text[i] = 0; g_song.window = w; } else if (was) g_song.window = nullptr;
			if (song != was) labelMargins(w, song);
			LRESULT got = g_tray.pass(w, m, a, l); if (song) InvalidateRect(w, nullptr, 0); return got;
		}
	}
	if (m == 0x14 && g_song.window == w) return 1;
	if (m == 0xF && g_song.window == w) {
		paint_box p; HANDLE dc = BeginPaint(w, &p); int box[4]; GetClientRect(w, box);
		HANDLE back = CreateSolidBrush(0x282828); FillRect(dc, box, back); DeleteObject(back);
		int size = box[3] - box[3] / 4, gap = (box[3] - size) / 2;
		static wchar_t path[1024];
		if (profileFile(path, 1024, g_song.text[0] == 0x2063 ? "\\wsh-data\\eole-next.bmp" : "\\wsh-data\\eole-prev.bmp")) {
			HANDLE picture = LoadImageW(nullptr, path, 0, 0, 0, 0x10);
			if (picture) { HANDLE from = CreateCompatibleDC(dc), old = SelectObject(from, picture); SetStretchBltMode(dc, 4); StretchBlt(dc, gap, gap, size, size, from, 0, 0, 64, 64, 0xCC0020); SelectObject(from, old); DeleteDC(from); DeleteObject(picture); }
		}
		HANDLE old = SelectObject(dc, (HANDLE)SendMessageW(w, 0x31, 0, 0)); SetBkMode(dc, 1);
		const wchar_t* t = g_song.text + 1; int cut = 0, all = 0; while (t[all]) { if (t[all] == 0x2022) cut = all; all++; } if (!cut) cut = all;
		int place[4] = {gap + size + gap * 2, 0, box[2] - gap, box[3]}, wide[4] = {0, 0, 4000, 100};
		SetTextColor(dc, 0xFFFFFF); DrawTextW(dc, t, cut, place, 0x8824); DrawTextW(dc, t, cut, wide, 0xC20);
		place[0] += wide[2]; if (place[0] < place[2]) { SetTextColor(dc, 0xB3B3B3); DrawTextW(dc, t + cut, all - cut, place, 0x8824); }
		SelectObject(dc, old); EndPaint(w, &p); return 0;
	}
	if (m == 0x82 && g_song.window == w) g_song.window = nullptr;
	return g_tray.pass(w, m, a, l);
}
