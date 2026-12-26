// foo_eole: companion component for the Eole theme.
//  * "Karaoke" DSP that takes the center (lead vocal) out of stereo music
//  * Playback menu commands "Karaoke on" / "Karaoke off", used by the theme's microphone button
//  * "Equalizer" DSP: parametric, set by the theme through <profile>\\wsh-data\\eole-eq.dat
//  * "Song transitions" DSP: crossfade or DJ style mix between songs, set by the theme through hidden Playback menu commands
//  * "Spatial audio" DSP for headphones or speakers
//  * icon next to the clock
//  * look of the popup menus
//  * runs the visualizations of the Windows Media Player in a process of its own (originals.h)
//  * writes the info of songs for the theme, without touching anything else in the files (tags.h)
//  * window icon from <profile>\themes\eole\img\eole.ico
// The interface declarations below follow the foobar2000 SDK (c) Peter Pawlowski, see sdk-license.txt.
// Built with clang for the MSVC C++ ABI, without a C++ runtime: no exceptions, no RTTI, no static constructors.
#include <stdint.h>
#include <stddef.h>
#define WIN __declspec(dllimport)
typedef void* HANDLE; typedef unsigned long DWORD; typedef HANDLE HWND; typedef intptr_t LRESULT; typedef uintptr_t WPARAM;
extern "C" {
	WIN HANDLE __stdcall GetProcessHeap(); WIN void* __stdcall HeapAlloc(HANDLE, DWORD, size_t); WIN int __stdcall HeapFree(HANDLE, DWORD, void*);
	WIN int __stdcall MultiByteToWideChar(unsigned, DWORD, const char*, int, wchar_t*, int);
	WIN HANDLE __stdcall LoadImageW(HANDLE, const wchar_t*, unsigned, int, int, unsigned); WIN int __stdcall GetSystemMetrics(int);
	WIN LRESULT __stdcall SendMessageW(HWND, unsigned, WPARAM, LRESULT); WIN uintptr_t __stdcall SetTimer(HWND, uintptr_t, unsigned, void*); WIN int __stdcall KillTimer(HWND, uintptr_t);
	WIN HANDLE __stdcall LoadLibraryA(const char*); WIN void* __stdcall GetProcAddress(HANDLE, const char*); WIN DWORD __stdcall GetCurrentThreadId();
	WIN HANDLE __stdcall SetWindowsHookExW(int, void*, HANDLE, DWORD); WIN int __stdcall UnhookWindowsHookEx(HANDLE); WIN LRESULT __stdcall CallNextHookEx(HANDLE, int, WPARAM, LRESULT);
	WIN int __stdcall GetClassNameW(HWND, wchar_t*, int); WIN int __stdcall GetWindowRect(HWND, long*); WIN int __stdcall SetWindowRgn(HWND, HANDLE, int); WIN HANDLE __stdcall CreateRoundRectRgn(int, int, int, int, int, int);
	WIN HANDLE __stdcall CreateFileW(const wchar_t*, DWORD, DWORD, void*, DWORD, DWORD, HANDLE); WIN int __stdcall ReadFile(HANDLE, void*, DWORD, DWORD*, void*); WIN int __stdcall CloseHandle(HANDLE);
	WIN HWND __stdcall GetParent(HWND);
	WIN intptr_t __stdcall GetWindowLongPtrW(HWND, int); WIN intptr_t __stdcall SetWindowLongPtrW(HWND, int, intptr_t);
	void* memcpy(void*, const void*, size_t); void* memset(void*, int, size_t);
	int _fltused = 0;
}
void* operator new(size_t n) { return HeapAlloc(GetProcessHeap(), 8, n); }
void operator delete(void* p) { if (p) HeapFree(GetProcessHeap(), 0, p); }
void operator delete(void* p, size_t) { operator delete(p); }
inline void* operator new(size_t, void* p) { return p; }

#include "center_remover.h"
#include "song_mixer.h"
#include "equalizer.h"
#include "spatial.h"

struct GUID { uint32_t a; uint16_t b, c; uint8_t d[8]; };
static bool same(const GUID& x, const GUID& y) { const uint32_t *p = (const uint32_t*)&x, *q = (const uint32_t*)&y; return p[0] == q[0] && p[1] == q[1] && p[2] == q[2] && p[3] == q[3]; }

/* ---------- SDK interfaces, in vtable order ---------- */
#define ABSTRACT __declspec(novtable)
struct service_base;
// Same layout as service_ptr_t<>; only used by reference, so nothing here owns anything.
struct service_ref { service_base* p; };
struct ABSTRACT string_base {
	virtual void add_string(const char*, size_t = SIZE_MAX) = 0;
	virtual const char* get_ptr() const = 0;
	virtual void set_string(const char*, size_t = SIZE_MAX) = 0;
};
static void put(string_base& out, const char* text) { size_t n = 0; while (text[n]) n++; out.set_string(text, n); }
struct ABSTRACT service_base {
	virtual int service_release() = 0;
	virtual int service_add_ref() = 0;
	virtual bool service_query(service_ref& out, const GUID& id) = 0;
};
struct ABSTRACT factory_base {
	constexpr factory_base(const GUID& id, factory_base* next) : next(next), id(id) {}
	virtual void instance_create(service_ref& out) = 0;
	factory_base* next; const GUID& id;
};
typedef const void* class_ref;
struct ABSTRACT foobar2000_api {
	virtual class_ref find_class(const GUID&) = 0;
	virtual bool create(service_ref& out, class_ref, size_t) = 0;
	virtual size_t count(class_ref) = 0;
	virtual HWND main_window() = 0;
	virtual bool assert_main_thread() = 0;
	virtual bool is_main_thread() = 0;
	virtual bool is_shutting_down() = 0;
	virtual const char* profile_path() = 0;
};
struct ABSTRACT foobar2000_client {
	virtual uint32_t get_version() = 0;
	virtual factory_base* get_service_list() = 0;
	virtual void get_config(void*, void*) = 0;
	virtual void set_config(void*, void*) = 0;
	virtual void set_library_path(const char* path, const char* name) = 0;
	virtual void services_init(bool) = 0;
	virtual bool is_debug() = 0;
};
typedef double audio_sample; // 64-bit foobar2000
struct ABSTRACT audio_chunk {
	virtual audio_sample* get_data() = 0;              // overloads are laid out in reverse by this ABI,
	virtual const audio_sample* get_data() const = 0;  // the compiler takes care of it
	virtual size_t get_data_size() const = 0;
	virtual void set_data_size(size_t) = 0;
	virtual unsigned get_srate() const = 0;
	virtual void set_srate(unsigned) = 0;
	virtual unsigned get_channels() const = 0;
	virtual unsigned get_channel_config() const = 0;
	virtual void set_channels(unsigned, unsigned) = 0;
	virtual size_t get_sample_count() const = 0;
	virtual void set_sample_count(size_t) = 0;
};
struct ABSTRACT dsp_chunk_list {
	virtual size_t get_count() const = 0;
	virtual audio_chunk* get_item(size_t) const = 0;
	virtual void remove_by_idx(size_t) = 0;
	virtual void remove_mask(const void*) = 0;
	virtual audio_chunk* insert_item(size_t, size_t = 0) = 0;
};
struct ABSTRACT dsp_v2 : service_base {
	virtual void run(dsp_chunk_list*, const service_ref&, int) = 0;
	virtual void flush() = 0;
	virtual double get_latency() = 0;
	virtual bool need_track_change_mark() = 0;
	virtual void run_v2(dsp_chunk_list*, const service_ref&, int, void* abort) = 0;
};
struct ABSTRACT dsp_preset;
struct ABSTRACT dsp_v3 : dsp_v2 { virtual bool apply_preset(const dsp_preset&) = 0; };
struct ABSTRACT playable_location { virtual const char* get_path() const = 0; };
struct ABSTRACT metadb_handle : service_base { virtual const playable_location& get_location() const = 0; };
struct ABSTRACT dsp_preset {
	virtual GUID get_owner() const = 0;
	virtual void set_owner(const GUID&) = 0;
	virtual const void* get_data() const = 0;
	virtual size_t get_data_size() const = 0;
	virtual void set_data(const void*, size_t) = 0;
	virtual void set_data_from_stream(void*, size_t, void*) = 0;
};
struct ABSTRACT dsp_entry : service_base {
	virtual void get_name(string_base&) = 0;
	virtual bool get_default_preset(dsp_preset&) = 0;
	virtual bool instantiate(service_ref& out, const dsp_preset&) = 0;
	virtual GUID get_guid() = 0;
	virtual bool have_config_popup() = 0;
	virtual bool show_config_popup(dsp_preset&, HWND) = 0;
};
struct ABSTRACT dsp_chain_config {
	virtual size_t get_count() const = 0;
	virtual const dsp_preset& get_item(size_t) const = 0;
	virtual void replace_item(const dsp_preset&, size_t) = 0;
	virtual void insert_item(const dsp_preset&, size_t) = 0;
	virtual void remove_mask(const void*) = 0;
};
struct ABSTRACT dsp_config_manager : service_base {
	virtual void get_core_settings(dsp_chain_config&) = 0;
	virtual void set_core_settings(const dsp_chain_config&) = 0;
};
struct ABSTRACT mainmenu_commands : service_base {
	virtual uint32_t get_command_count() = 0;
	virtual GUID get_command(uint32_t) = 0;
	virtual void get_name(uint32_t, string_base&) = 0;
	virtual bool get_description(uint32_t, string_base&) = 0;
	virtual GUID get_parent() = 0;
	virtual uint32_t get_sort_priority() = 0;
	virtual bool get_display(uint32_t, string_base&, uint32_t& flags) = 0;
	virtual void execute(uint32_t, void* context) = 0;
};
struct ABSTRACT componentversion : service_base {
	virtual void get_file_name(string_base&) = 0;
	virtual void get_component_name(string_base&) = 0;
	virtual void get_component_version(string_base&) = 0;
	virtual void get_about_message(string_base&) = 0;
};
struct ABSTRACT initquit : service_base { virtual void on_init() = 0; virtual void on_quit() = 0; };

static constexpr GUID
	id_base      = {0,0,0,{0}},
	id_version   = {0x10bb3ebd,0xddf7,0x4975,{0xa3,0xcc,0x23,0x08,0x48,0x29,0x45,0x3e}},
	id_menu      = {0x35077b8c,0x6e70,0x47ba,{0xb9,0xdd,0xd5,0x15,0x00,0xe1,0x2f,0x2e}},
	id_playback  = {0x1169b3eb,0x81b5,0x4199,{0x89,0x29,0x7d,0x3e,0xaf,0xd4,0x80,0x9f}}, // mainmenu_groups::playback_etc
	id_entry     = {0x0d048731,0x8aa8,0x4704,{0x8a,0xd6,0x18,0x9e,0x24,0xd4,0x8c,0x88}},
	id_dsp       = {0x2a42afea,0x940b,0x455b,{0xae,0xff,0xcf,0xda,0xca,0xf5,0x2a,0xff}},
	id_dsp2      = {0x9fb1da49,0xaf6f,0x4fd2,{0x9c,0x73,0x48,0xa8,0xa1,0x09,0x00,0x3b}},
	id_manager   = {0xee65d408,0x70d6,0x40f6,{0x94,0x0d,0xd9,0xf5,0x37,0xf1,0xbe,0xf1}},
	id_initquit  = {0x113773c4,0xb387,0x4b48,{0x8b,0xdf,0xab,0x58,0xbc,0x6c,0xe5,0x38}},
	id_karaoke   = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x35}},
	id_dsp3      = { 0x3743c03a, 0xae20, 0x40e3, { 0x90, 0xc5, 0x2, 0xfb, 0x60, 0x7f, 0xfa, 0xf9 } },
	id_mixer     = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x40}},
	id_eq        = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x41}},
	id_spatial   = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x42}},
	id_cmd_mix   = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x50}}, // the last byte counts on
	id_cmd_on    = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x36}},
	id_cmd_off   = {0x5c1f0a7e,0x3d42,0x4b9b,{0x9e,0x61,0x7a,0x2c,0x84,0xd0,0x1f,0x37}};

static foobar2000_api* g_api;
static const char* g_file = "foo_eole";

// Services that live as long as the DLL.
#define STATIC_SERVICE(ID) \
	int service_release() override { return 1; } int service_add_ref() override { return 1; } \
	bool service_query(service_ref& out, const GUID& id) override { if (!same(id, ID)) return false; out.p = this; return true; }

/* ---------- the effect ---------- */
struct karaoke_dsp final : dsp_v2 {
	volatile long refs = 1;
	CenterRemover core;
	audio_sample* buffer = nullptr; size_t room = 0;
	int service_add_ref() override { return __atomic_add_fetch(&refs, 1, __ATOMIC_SEQ_CST); }
	int service_release() override { int left = __atomic_sub_fetch(&refs, 1, __ATOMIC_SEQ_CST); if (!left) { operator delete(core.mem); operator delete(buffer); operator delete(this); } return left; }
	bool service_query(service_ref& out, const GUID& id) override { if (!same(id, id_dsp) && !same(id, id_dsp2)) return false; service_add_ref(); out.p = this; return true; }
	bool reserve(size_t samples) {
		if (samples * 2 <= room) return true;
		operator delete(buffer);
		buffer = (audio_sample*)operator new(samples * 2 * sizeof(audio_sample));
		room = buffer ? samples * 2 : 0;
		return buffer != nullptr;
	}
	static void fill(audio_chunk* c, const audio_sample* from, int samples, int rate) {
		c->set_data_size(samples * 2);
		if (samples) memcpy(c->get_data(), from, samples * 2 * sizeof(audio_sample));
		c->set_sample_count(samples); c->set_srate(rate); c->set_channels(2, 3);
	}
	// What is still inside goes in front of chunk "at".
	bool drain(dsp_chunk_list* list, size_t at) {
		if (!core.rate || core.fed == core.given || !reserve(core.n * 2)) return false;
		int made = core.drain(buffer);
		if (!made) return false;
		audio_chunk* c = list->insert_item(at, made * 2);
		if (c) fill(c, buffer, made, core.rate);
		return c != nullptr;
	}
	void run_v2(dsp_chunk_list* list, const service_ref&, int flags, void*) override {
		for (size_t i = 0; i < list->get_count();) {
			audio_chunk* c = list->get_item(i);
			int count = (int)c->get_sample_count(), rate = (int)c->get_srate();
			bool ours = c->get_channels() == 2 && rate >= 8000 && count > 0;
			if (core.rate && (!ours || core.rate != rate)) { if (drain(list, i)) i++; core.rate = 0; c = list->get_item(i); }
			if (ours && !core.mem) core.mem = (double*)operator new(CenterRemover::doubles() * sizeof(double));
			if (!ours || !core.mem) { i++; continue; }
			if (!core.rate) core.setup(rate);
			if (!reserve((size_t)count + core.n)) { i++; continue; }
			int made = core.process(c->get_data(), count, buffer);
			if (made) { fill(c, buffer, made, rate); i++; } else list->remove_by_idx(i);
		}
		if (flags & 2) drain(list, list->get_count());
	}
	void run(dsp_chunk_list* list, const service_ref& file, int flags) override { run_v2(list, file, flags, nullptr); }
	void flush() override { if (core.rate) core.reset(); }
	double get_latency() override { return core.latency(); }
	bool need_track_change_mark() override { return false; }
};
struct karaoke_entry final : dsp_entry {
	STATIC_SERVICE(id_entry)
	void get_name(string_base& out) override { put(out, "Karaoke (vocal remover)"); }
	bool get_default_preset(dsp_preset& out) override { out.set_owner(id_karaoke); out.set_data(nullptr, 0); return true; }
	bool instantiate(service_ref& out, const dsp_preset& preset) override {
		if (!same(preset.get_owner(), id_karaoke)) return false;
		void* room = operator new(sizeof(karaoke_dsp));
		if (!room) return false;
		service_base* old = out.p; out.p = new(room) karaoke_dsp; if (old) old->service_release();
		return true;
	}
	GUID get_guid() override { return id_karaoke; }
	bool have_config_popup() override { return false; }
	bool show_config_popup(dsp_preset&, HWND) override { return false; }
};

/* ---------- song transitions ---------- */
struct mix_settings { uint32_t style, seconds; };
static mix_settings readMix(const dsp_preset& p) {
	mix_settings m = {1, 6};
	if (p.get_data_size() == sizeof m) memcpy(&m, p.get_data(), sizeof m);
	if (m.style != 2) m.style = 1;
	if (m.seconds < 1 || m.seconds > 15) m.seconds = 6;
	return m;
}
struct mixer_dsp final : dsp_v3 {
	volatile long refs = 1;
	SongMixer core;
	uint32_t folder = 0, lastFolder = 0;
	int service_add_ref() override { return __atomic_add_fetch(&refs, 1, __ATOMIC_SEQ_CST); }
	int service_release() override { int left = __atomic_sub_fetch(&refs, 1, __ATOMIC_SEQ_CST); if (!left) { core.release(); operator delete(this); } return left; }
	bool service_query(service_ref& out, const GUID& id) override { if (!same(id, id_dsp) && !same(id, id_dsp2) && !same(id, id_dsp3)) return false; service_add_ref(); out.p = this; return true; }
	static uint32_t folderOf(const service_ref& file) {
		if (!file.p) return 0;
		const char* path = ((metadb_handle*)file.p)->get_location().get_path();
		uint32_t hash = 5381, kept = 0;
		for (; *path; path++) { hash = hash * 33 ^ (unsigned char)*path; if (*path == '\\' || *path == '/' || *path == '|') kept = hash; }
		return kept;
	}
	void run_v2(dsp_chunk_list* list, const service_ref& file, int flags, void*) override {
		size_t count = list->get_count(), at = 0;
		if (count) folder = folderOf(file);
		core.sameAlbum = folder && folder == lastFolder;
		// In pieces of a quarter second, as other components expect.
		auto out = [&](const double* x, size_t frames, unsigned rate) {
			unsigned ch = core.held.ch;
			while (frames) {
				size_t n = rate / 4 < frames ? rate / 4 : frames;
				audio_chunk* c = list->insert_item(at, n * ch);
				if (!c) return;
				c->set_data_size(n * ch); memcpy(c->get_data(), x, n * ch * sizeof(double)); c->set_sample_count(n); c->set_srate(rate); c->set_channels(ch, layout);
				at++; x += n * ch; frames -= n;
			}
		};
		for (size_t i = 0; i < count; i++) { // what comes out is put in front of the chunk that is read
			audio_chunk* c = list->get_item(at);
			unsigned nextLayout = c->get_channel_config();
			if (nextLayout != layout && core.held.count == 0) layout = nextLayout;
			// copied, because inserting may move the chunks
			size_t n = c->get_sample_count(); unsigned rate = c->get_srate(), ch = c->get_channels();
			double* x = ch && ch <= 8 && rate >= 8000 ? (double*)operator new(n * ch * sizeof(double) + 8) : nullptr;
			if (!x) { at++; continue; }
			memcpy(x, c->get_data(), n * ch * sizeof(double));
			core.push(x, n, rate, ch, out);
			layout = nextLayout;
			operator delete(x);
			list->remove_by_idx(at);
		}
		if (flags & 1) { core.songEnded(out); lastFolder = folder; }
		if (flags & 2) core.finish(out);
	}
	unsigned layout = 3;
	void run(dsp_chunk_list* list, const service_ref& file, int flags) override { run_v2(list, file, flags, nullptr); }
	void flush() override { core.reset(); }
	double get_latency() override { return core.latency(); }
	bool need_track_change_mark() override { return true; }
	void take(const dsp_preset& p) { mix_settings m = readMix(p); core.style = (int)m.style; core.seconds = m.seconds; }
	bool apply_preset(const dsp_preset& p) override { if (!same(p.get_owner(), id_mixer)) return false; take(p); return true; }
};
struct mixer_entry final : dsp_entry {
	STATIC_SERVICE(id_entry)
	void get_name(string_base& out) override { put(out, "Song transitions (crossfade / DJ mix)"); }
	bool get_default_preset(dsp_preset& out) override { mix_settings m = {1, 6}; out.set_owner(id_mixer); out.set_data(&m, sizeof m); return true; }
	bool instantiate(service_ref& out, const dsp_preset& preset) override {
		if (!same(preset.get_owner(), id_mixer)) return false;
		void* room = operator new(sizeof(mixer_dsp));
		if (!room) return false;
		mixer_dsp* made = new(room) mixer_dsp; made->take(preset);
		service_base* old = out.p; out.p = made; if (old) old->service_release();
		return true;
	}
	GUID get_guid() override { return id_mixer; }
	bool have_config_popup() override { return false; }
	bool show_config_popup(dsp_preset&, HWND) override { return false; }
};

/* ---------- equalizer ---------- */
struct eq_dsp final : dsp_v3 {
	volatile long refs = 1;
	Equalizer core;
	int service_add_ref() override { return __atomic_add_fetch(&refs, 1, __ATOMIC_SEQ_CST); }
	int service_release() override { int left = __atomic_sub_fetch(&refs, 1, __ATOMIC_SEQ_CST); if (!left) operator delete(this); return left; }
	bool service_query(service_ref& out, const GUID& id) override { if (!same(id, id_dsp) && !same(id, id_dsp2) && !same(id, id_dsp3)) return false; service_add_ref(); out.p = this; return true; }
	void run_v2(dsp_chunk_list* list, const service_ref&, int, void*) override {
		for (size_t i = 0; i < list->get_count(); i++) { audio_chunk* c = list->get_item(i); core.process(c->get_data(), c->get_sample_count(), c->get_channels(), c->get_srate()); }
	}
	void run(dsp_chunk_list* list, const service_ref& file, int flags) override { run_v2(list, file, flags, nullptr); }
	void flush() override { core.forget(); }
	double get_latency() override { return 0; }
	bool need_track_change_mark() override { return false; }
	bool apply_preset(const dsp_preset& p) override {
		if (!same(p.get_owner(), id_eq)) return false;
		EqSettings s = {};
		if (p.get_data_size() == sizeof s) memcpy(&s, p.get_data(), sizeof s);
		core.take(s);
		return true;
	}
};
struct eq_entry final : dsp_entry {
	STATIC_SERVICE(id_entry)
	void get_name(string_base& out) override { put(out, "Equalizer (Eole theme)"); }
	bool get_default_preset(dsp_preset& out) override { EqSettings s = {}; out.set_owner(id_eq); out.set_data(&s, sizeof s); return true; }
	bool instantiate(service_ref& out, const dsp_preset& preset) override {
		if (!same(preset.get_owner(), id_eq)) return false;
		void* room = operator new(sizeof(eq_dsp));
		if (!room) return false;
		eq_dsp* made = new(room) eq_dsp; made->apply_preset(preset);
		service_base* old = out.p; out.p = made; if (old) old->service_release();
		return true;
	}
	GUID get_guid() override { return id_eq; }
	bool have_config_popup() override { return false; }
	bool show_config_popup(dsp_preset&, HWND) override { return false; }
};
/* ---------- spatial audio ---------- */
struct spatial_dsp final : dsp_v3 {
	volatile long refs = 1;
	Spatial core;
	int service_add_ref() override { return __atomic_add_fetch(&refs, 1, __ATOMIC_SEQ_CST); }
	int service_release() override { int left = __atomic_sub_fetch(&refs, 1, __ATOMIC_SEQ_CST); if (!left) operator delete(this); return left; }
	bool service_query(service_ref& out, const GUID& id) override { if (!same(id, id_dsp) && !same(id, id_dsp2) && !same(id, id_dsp3)) return false; service_add_ref(); out.p = this; return true; }
	void run_v2(dsp_chunk_list* list, const service_ref&, int, void*) override {
		for (size_t i = 0; i < list->get_count(); i++) {
			audio_chunk* c = list->get_item(i); unsigned ch = c->get_channels(), rate = c->get_srate(); size_t n = c->get_sample_count();
			if (ch >= 5 && ch <= 8 && core.set.on && !core.set.speakers && Spatial::good(rate) && n) { // surround files become headphone sound
				double* out = (double*)operator new(n * 2 * sizeof(double)); if (!out) continue;
				core.fold(c->get_data(), out, n, ch, c->get_channel_config(), rate);
				c->set_data_size(n * 2); memcpy(c->get_data(), out, n * 2 * sizeof(double)); c->set_sample_count(n); c->set_channels(2, 3); operator delete(out); ch = 2;
			}
			if (ch == 2) core.process(c->get_data(), n, rate);
		}
	}
	void run(dsp_chunk_list* list, const service_ref& file, int flags) override { run_v2(list, file, flags, nullptr); }
	void flush() override { core.forget(); }
	double get_latency() override { return 0; }
	bool need_track_change_mark() override { return false; }
	bool apply_preset(const dsp_preset& p) override {
		if (!same(p.get_owner(), id_spatial)) return false;
		SpatialSettings s = {1, 0, 1};
		if (p.get_data_size() == sizeof s) memcpy(&s, p.get_data(), sizeof s);
		core.take(s);
		return true;
	}
};
struct spatial_entry final : dsp_entry {
	STATIC_SERVICE(id_entry)
	void get_name(string_base& out) override { put(out, "Spatial audio (Eole theme)"); }
	bool get_default_preset(dsp_preset& out) override { SpatialSettings s = {1, 0, 1}; out.set_owner(id_spatial); out.set_data(&s, sizeof s); return true; }
	bool instantiate(service_ref& out, const dsp_preset& preset) override {
		if (!same(preset.get_owner(), id_spatial)) return false;
		void* room = operator new(sizeof(spatial_dsp));
		if (!room) return false;
		spatial_dsp* made = new(room) spatial_dsp; made->apply_preset(preset);
		service_base* old = out.p; out.p = made; if (old) old->service_release();
		return true;
	}
	GUID get_guid() override { return id_spatial; }
	bool have_config_popup() override { return false; }
	bool show_config_popup(dsp_preset&, HWND) override { return false; }
};
// Turns a place inside the profile folder into a Windows path.
static int profileFile(wchar_t* path, int room, const char* tail) {
	const char* profile = g_api->profile_path();
	if (profile[0] == 'f' && profile[4] == ':' && profile[5] == '/' && profile[6] == '/') profile += 7; // file://
	int n = MultiByteToWideChar(65001, 0, profile, -1, path, room - 64);
	if (n <= 0) return 0;
	n--;
	do path[n++] = (wchar_t)*tail; while (*tail++);
	return n;
}
// Plain numbers: preamp, number of bands, then type, frequency, gain, Q and side of each.
static int readNumbers(const char* file, float* v, int most) {
	static wchar_t path[1024]; static char text[8192];
	if (!profileFile(path, 1024, file)) return 0;
	HANDLE f = CreateFileW(path, 0x80000000u, 7, nullptr, 3, 0, nullptr);
	if (f == (HANDLE)-1) return 0;
	DWORD got = 0; ReadFile(f, text, sizeof text - 1, &got, nullptr); CloseHandle(f); text[got] = 0;
	int n = 0;
	for (const char* p = text; *p && n < most;) {
		if (*p != '-' && (*p < '0' || *p > '9')) { p++; continue; }
		double sign = 1, x = 0, part = 1;
		if (*p == '-') { sign = -1; p++; }
		while (*p >= '0' && *p <= '9') x = x * 10 + (*p++ - '0');
		if (*p == '.') for (p++; *p >= '0' && *p <= '9'; p++) x += (*p - '0') * (part /= 10);
		v[n++] = (float)(sign * x);
	}
	return n;
}
static bool readEq(EqSettings& out) {
	float v[2 + 5 * EqSettings::MOST] = {}; int n = readNumbers("\\wsh-data\\eole-eq.dat", v, 2 + 5 * EqSettings::MOST);
	if (n < 2) return false;
	out.preamp = v[0]; out.count = (int)v[1];
	if (out.count > (n - 2) / 5) out.count = (n - 2) / 5;
	for (int i = 0; i < out.count; i++) { const float* b = v + 2 + 5 * i; out.band[i] = {b[0], b[1], b[2], b[3], b[4]}; }
	return true;
}

/* ---------- switching them in the playback chain ---------- */
struct preset final : dsp_preset {
	GUID owner = id_base; void* data = nullptr; size_t size = 0;
	~preset() { operator delete(data); }
	GUID get_owner() const override { return owner; }
	void set_owner(const GUID& id) override { owner = id; }
	const void* get_data() const override { return data; }
	size_t get_data_size() const override { return size; }
	void set_data(const void* from, size_t n) override {
		void* copy = n ? operator new(n) : nullptr;
		if (copy) memcpy(copy, from, n);
		operator delete(data); data = copy; size = copy ? n : 0;
	}
	void set_data_from_stream(void*, size_t, void*) override {}
};
struct chain final : dsp_chain_config {
	enum { MAX = 64 };
	preset* items[MAX]; size_t n = 0;
	~chain() { while (n) delete items[--n]; }
	size_t get_count() const override { return n; }
	const dsp_preset& get_item(size_t i) const override { return *items[i]; }
	void replace_item(const dsp_preset& p, size_t i) override { items[i]->set_owner(p.get_owner()); items[i]->set_data(p.get_data(), p.get_data_size()); }
	void insert_item(const dsp_preset& p, size_t at) override {
		if (n == MAX) return;
		if (at > n) at = n;
		for (size_t i = n; i > at; i--) items[i] = items[i - 1];
		items[at] = new preset; n++;
		replace_item(p, at);
	}
	struct ABSTRACT bits { virtual bool get(size_t) const = 0; };
	void remove_mask(const void* mask) override {
		size_t kept = 0;
		for (size_t i = 0; i < n; i++) if (((const bits*)mask)->get(i)) delete items[i]; else items[kept++] = items[i];
		n = kept;
	}
	int find(const GUID& id) const { for (size_t i = 0; i < n; i++) if (same(items[i]->owner, id)) return (int)i; return -1; }
	void remove(size_t at) { delete items[at]; n--; for (size_t i = at; i < n; i++) items[i] = items[i + 1]; }
};
static dsp_config_manager* manager() {
	service_ref ref = {nullptr};
	class_ref c = g_api ? g_api->find_class(id_manager) : nullptr;
	return c && g_api->create(ref, c, 0) ? (dsp_config_manager*)ref.p : nullptr;
}
static bool karaoke(int wanted) { // 1 on, 0 off, -1 only asks
	dsp_config_manager* m = manager();
	if (!m) return false;
	chain now; m->get_core_settings(now);
	int at = now.find(id_karaoke); bool on = at >= 0;
	if (wanted >= 0 && on != (wanted == 1) && now.n < chain::MAX) {
		if (on) while ((at = now.find(id_karaoke)) >= 0) now.remove(at);
		else { preset p; p.owner = id_karaoke; now.insert_item(p, 0); }
		m->set_core_settings(now);
		on = !on;
	}
	m->service_release();
	return on;
}
static void transitions(uint32_t style, uint32_t seconds) { // style 0 takes it out
	dsp_config_manager* m = manager();
	if (!m) return;
	chain now; m->get_core_settings(now);
	preset p; mix_settings set = {style, seconds}; p.owner = id_mixer; p.set_data(&set, sizeof set);
	int at = now.find(id_mixer);
	if (style && at >= 0) now.replace_item(p, at);
	else if (style) { int k = now.find(id_karaoke); if (now.n < chain::MAX) now.insert_item(p, k < 0 ? 0 : k + 1); }
	else while ((at = now.find(id_mixer)) >= 0) now.remove(at);
	m->set_core_settings(now);
	m->service_release();
}
static void equalizer(bool on) {
	EqSettings set = {};
	if (on && !readEq(set)) return;
	dsp_config_manager* m = manager();
	if (!m) return;
	chain now; m->get_core_settings(now);
	int at = now.find(id_eq);
	if (on) {
		preset p; p.owner = id_eq; p.set_data(&set, sizeof set);
		if (at >= 0) now.replace_item(p, at); else if (now.n < chain::MAX) { int room = now.find(id_spatial); now.insert_item(p, room < 0 ? now.n : room); }
	} else while ((at = now.find(id_eq)) >= 0) now.remove(at);
	m->set_core_settings(now);
	m->service_release();
}
static void spatial(int choice) { // 0 off, 1 to 3 headphones, 4 to 6 speakers. It comes last, after the equalizer.
	dsp_config_manager* m = manager();
	if (!m) return;
	chain now; m->get_core_settings(now);
	int at = now.find(id_spatial);
	if (choice) {
		preset p; SpatialSettings set = {1, choice > 3, (unsigned)(choice - 1) % 3}; p.owner = id_spatial; p.set_data(&set, sizeof set);
		if (at >= 0) now.replace_item(p, at); else if (now.n < chain::MAX) now.insert_item(p, now.n);
	} else while ((at = now.find(id_spatial)) >= 0) now.remove(at);
	m->set_core_settings(now);
	m->service_release();
}
/* ---------- window icon ---------- */
static int g_tries;
static HANDLE g_big, g_small;
static void __stdcall applyIcon(HWND, unsigned, uintptr_t timer, DWORD) {
	HWND window = g_api->main_window();
	if (window && !g_big) { // first the one the theme has made to match its colours, then the fixed one
		static wchar_t path[1024]; static const char* const files[2] = {"\\wsh-data\\eole-icon.ico", "\\themes\\eole\\img\\eole.ico"};
		for (int i = 0; i < 2 && !g_big; i++) if (profileFile(path, 1024, files[i]) > 0) {
			g_big = LoadImageW(nullptr, path, 1, GetSystemMetrics(11), GetSystemMetrics(12), 0x10);
			g_small = LoadImageW(nullptr, path, 1, GetSystemMetrics(49), GetSystemMetrics(50), 0x10); }
		if (!g_big) { KillTimer(nullptr, timer); return; } // no icon file, keep foobar2000's own
	}
	// The user interface may set its own icon while starting.
	if (window) { SendMessageW(window, 0x80, 1, (LRESULT)g_big); SendMessageW(window, 0x80, 0, (LRESULT)(g_small ? g_small : g_big)); }
	if (++g_tries > 12) KillTimer(nullptr, timer);
}
#include "tray.h"
#include "menus.h"
#include "tips.h"
#include "originals.h"
#include "tags.h"

struct commands final : mainmenu_commands {
	STATIC_SERVICE(id_menu)
	// 0, 1: karaoke. 2: transitions off. 3 to 8: crossfade of 2 to 12 seconds. 9 to 14: the same for the DJ mix. 15, 16: equalizer. From 17: the list below.
	uint32_t get_command_count() override { return 17 + 18; }
	static const char* extra(uint32_t i) {
		static const char* const names[18] = {"Eole spatial audio off", "Eole spatial audio headphones light", "Eole spatial audio headphones normal", "Eole spatial audio headphones wide", "Eole spatial audio speakers light", "Eole spatial audio speakers normal", "Eole spatial audio speakers wide",
			"Eole tray icon on", "Eole tray icon off", "Eole close to tray on", "Eole close to tray off", "Eole song notices on", "Eole song notices off", "Eole hide to tray", "Eole voice play", "Eole voice stop", "Eole icon again", "Eole write tags"};
		return names[i - 17];
	}
	GUID get_command(uint32_t i) override { if (i < 2) return i ? id_cmd_off : id_cmd_on; GUID g = id_cmd_mix; g.d[7] = (uint8_t)(g.d[7] + i); return g; }
	static uint32_t length(uint32_t i) { return ((i - 3) % 6 + 1) * 2; }
	void get_name(uint32_t i, string_base& out) override {
		if (i > 16) { put(out, extra(i)); return; }
		if (i > 14) { put(out, i == 15 ? "Eole equalizer on" : "Eole equalizer off"); return; }
		if (i < 3) { put(out, i == 2 ? "Song transitions off" : i ? "Karaoke off" : "Karaoke on"); return; }
		out.set_string(i < 9 ? "Crossfade " : "DJ mix ");
		uint32_t n = length(i); char digits[3] = {n >= 10 ? '1' : (char)('0' + n), (char)('0' + n % 10), 0};
		out.add_string(digits, n >= 10 ? 2 : 1); out.add_string(" seconds");
	}
	bool get_description(uint32_t i, string_base& out) override { put(out, i > 16 ? "Used by the settings of the Eole theme." : i > 14 ? "The equalizer of the Eole theme." : i > 2 ? "Mixes the end of a song with the start of the next one." : i == 2 ? "Songs follow each other without mixing." : i ? "Brings the vocals back." : "Takes the lead vocal out of stereo music."); return true; }
	GUID get_parent() override { return id_playback; }
	uint32_t get_sort_priority() override { return 0x80000000u; }
	bool get_display(uint32_t i, string_base& out, uint32_t& flags) override { get_name(i, out); flags = i > 1 ? 8 : karaoke(-1) == (i == 0) ? 4 : 0; return true; }
	// The voice of the DJ: a sound file the theme has prepared, played by Windows beside the music. Windows knows nothing of the
	// volume in foobar2000, so the theme leaves the loudness it wants (in thousandths) and the number of the file in say.txt.
	static void voice(bool play) {
		static int (__stdcall *sound)(const wchar_t*, HANDLE, DWORD); static wchar_t path[1024]; static unsigned char* held;
		if (!sound) { HANDLE lib = LoadLibraryA("winmm.dll"); if (lib) sound = (decltype(sound))GetProcAddress(lib, "PlaySoundW"); }
		if (!sound) return;
		sound(nullptr, nullptr, 0);
		if (held) { HeapFree(GetProcessHeap(), 0, held); held = nullptr; }
		float what[3] = {1000, 0, 0}; // loudness, file, and from where on, in milliseconds
		 char name[] = "\\wsh-data\\eole-voice\\set0.wav";
		if (!play || readNumbers("\\wsh-data\\eole-voice\\say.txt", what, 3) < 2) return;
		name[sizeof name - 6] = (char)('0' + (what[1] > 0 && what[1] < 10 ? (int)what[1] : 0));
		if (!profileFile(path, 1024, name)) return;
		HANDLE f = CreateFileW(path, 0x80000000u, 7, nullptr, 3, 0, nullptr);
		if (f == (HANDLE)-1) return;
		const DWORD most = 16 << 20; DWORD got = 0;
		held = (unsigned char*)HeapAlloc(GetProcessHeap(), 8, most);
		if (held) ReadFile(f, held + 44, most - 44, &got, nullptr);
		CloseHandle(f);
		if (held && got > 46 && held[44] == 'R' && held[45] == 'I' && held[46] == 'F' && held[47] == 'F') memmove(held, held + 44, got);
		else if (held) { // bare samples from ElevenLabs, 24 kHz mono: give them the header Windows wants
			DWORD h[11] = {0x46464952, got + 36, 0x45564157, 0x20746D66, 16, 0x10001, 24000, 48000, 0x100002, 0x61746164, got & ~1u};
			memcpy(held, h, 44); got += 44;
		}
		if (!held || got < 46 || got >= most - 44 || held[0] != 'R' || held[8] != 'W' || held[34] != 16 || held[36] != 'd') return; // plain 16 bit only
		float level = what[0];
		short* x = (short*)(held + 44); DWORD n = (got - 44) / 2; int peak = 1;
		for (DWORD i = 0; i < n; i++) { int v = x[i] < 0 ? -x[i] : x[i]; if (v > peak) peak = v; }
		double by = 29000.0 / peak * (level < 0 ? 0 : level > 1000 ? 1 : level / 1000);
		for (DWORD i = 0; i < n; i++) x[i] = (short)(x[i] * by);
		DWORD begin = what[2] > 0 ? (DWORD)(*(DWORD*)(held + 24) * (double)what[2] / 1000) * (held[22] ? held[22] : 1) : 0; // goes on after a pause
		if (begin) { if (begin + 100 >= n) return; memmove(x, x + begin, (n - begin) * 2); n -= begin; for (DWORD i = 0; i < 400 && i < n; i++) x[i] = (short)(x[i] * (int)i / 400); *(DWORD*)(held + 40) = n * 2; *(DWORD*)(held + 4) = n * 2 + 36; }
		sound((const wchar_t*)held, nullptr, 7); // from memory, at once, no other sound instead
	}
	// The look has changed. The old pictures are left to the system, windows may still be showing them.
	static void newIcon() {
		g_big = g_small = nullptr; applyIcon(nullptr, 0, 0, 0); // the tray sees the change by itself
	}
	static void more(uint32_t i) {
		if (i < 7) spatial((int)i);
		else if (i < 9) g_tray.show(i == 7);
		else if (i < 11) { g_tray.stay = i == 9; if (g_tray.stay) g_tray.watch(); }
		else if (i < 13) g_tray.notices = i == 11;
		else if (i == 13) g_tray.hide();
		else if (i < 16) voice(i == 14);
		else if (i == 16) newIcon();
		else tag_job::run();
	}
	void execute(uint32_t i, void*) override { if (i > 16) more(i - 17); else if (i < 2) karaoke(i == 0); else if (i > 14) equalizer(i == 15); else transitions(i == 2 ? 0 : i < 9 ? 1 : 2, i == 2 ? 0 : length(i)); }
};

/* ---------- rounded menus and tooltips ---------- */
// Windows 11 rounds them itself when asked. Before that the corners are cut off.
static HANDLE g_created, g_moved;
static long (__stdcall *g_attribute)(HWND, DWORD, const void*, DWORD);
static bool g_cut;
static long (__stdcall *g_theme)(HWND, const wchar_t*, const wchar_t*);
static int isPopup(HWND w) { // 1 menu, 2 tooltip
	wchar_t name[20]; int n = GetClassNameW(w, name, 20);
	auto is = [&](const wchar_t* want) { int i = 0; while (want[i] && i < n && name[i] == want[i]) i++; return i == n && !want[i]; };
	return n <= 0 ? 0 : is(L"#32768") ? 1 : is(L"tooltips_class32") ? 2 : 0;
}
static LRESULT __stdcall created(int code, WPARAM w, LRESULT l) {
	int kind = code == 3 ? isPopup((HWND)w) : 0; // HCBT_CREATEWND
	if (kind) {
		DWORD round = kind == 1 ? 2 : 3, none = 0xFFFFFFFE; // DWMWA_WINDOW_CORNER_PREFERENCE: round, or a little for tooltips; DWMWA_BORDER_COLOR
		if (kind == 2) { round = 1; if (g_attribute) { g_attribute((HWND)w, 33, &round, sizeof round); g_attribute((HWND)w, 34, &none, sizeof none); } } // Windows draws a line around what it rounds, so labels are cut out below
		else if (!g_attribute || g_attribute((HWND)w, 33, &round, sizeof round) != 0) g_cut = true;
	}
	return CallNextHookEx(g_created, code, w, l);
}
struct returned { LRESULT result, l; WPARAM w; unsigned message; HWND window; };
struct placed_at { HWND window, after; int x, y, w, h; unsigned flags; };
static LRESULT __stdcall moved(int code, WPARAM w, LRESULT l) {
	const returned* r = (const returned*)l;
	if (code == 0 && r->message == 1 && isPopup(r->window) == 2) { // WM_CREATE: a plain dark label like Spotify's
		if (g_theme) g_theme(r->window, L"", L"");
		SetWindowLongPtrW(r->window, -16, GetWindowLongPtrW(r->window, -16) & ~(intptr_t)0x00800000); // no WS_BORDER
		SendMessageW(r->window, 0x413, 0x282828, 0); SendMessageW(r->window, 0x414, 0xFFFFFF, 0); labelMargins(r->window, false); // background, text, margins
		if (g_tray.library()) g_tray.hook(r->window, (void*)label, 0xE020, 0);
	}
	int kind = code == 0 && r->message == 0x47 ? isPopup(r->window) : 0; // WM_WINDOWPOSCHANGED
	if (kind == 2 || (kind == 1 && g_cut)) {
		const placed_at* p = (const placed_at*)r->l;
		if (!(p->flags & 1) || p->flags & 0x40) { // a new size, or just shown
			long box[4]; int in = kind == 2, curve = kind == 2 ? 8 : 12; // a label loses its outermost line, whoever drew it
			if (GetWindowRect(r->window, box)) SetWindowRgn(r->window, CreateRoundRectRgn(in, in, box[2] - box[0] + 1 - in, box[3] - box[1] + 1 - in, curve, curve), 1);
		}
	}
	return CallNextHookEx(g_moved, code, w, l);
}
// The side buttons of a mouse. Left alone, Windows turns them into "browser back" and "browser forward", which foobar2000 takes for
// previous and next track. Over the theme they go back and forward between its pages instead; the outermost panel gets them as keys.
static HANDLE g_read;
static bool isPanel(HWND w) {
	static const wchar_t want[] = L"foo_uie_jsplitter_class"; wchar_t name[40]; int n = GetClassNameW(w, name, 40);
	if (n != (int)(sizeof want / sizeof *want) - 1) return false;
	for (int i = 0; i < n; i++) if (name[i] != want[i]) return false;
	return true;
}
struct queued { HWND window; unsigned message; WPARAM w; LRESULT l; DWORD time; long x, y; };
static LRESULT __stdcall readMessage(int code, WPARAM w, LRESULT l) {
	queued* m = (queued*)l;
	if (code == 0 && m && ((m->message >= 0x20B && m->message <= 0x20D) || (m->message >= 0xAB && m->message <= 0xAD))) { // WM_(NC)XBUTTON down, up, double
		HWND root = nullptr;
		for (HWND at = m->window; at; at = GetParent(at)) if (isPanel(at)) root = at;
		if (root) {
			unsigned kind = m->message, button = (unsigned)(m->w >> 16 & 0xFFFF);
			m->message = 0; m->w = 0; m->l = 0;
			if (w == 1 && kind != 0x20C && kind != 0xAC) SendMessageW(root, 0x100, button == 1 ? 0x88 : 0x89, 1); // once, when it is taken from the queue
		}
	}
	return CallNextHookEx(g_read, code, w, l);
}
static void roundPopups() {
	HANDLE dwm = LoadLibraryA("dwmapi.dll");
	if (dwm) g_attribute = (decltype(g_attribute))GetProcAddress(dwm, "DwmSetWindowAttribute");
	HANDLE look = LoadLibraryA("uxtheme.dll");
	if (look) g_theme = (decltype(g_theme))GetProcAddress(look, "SetWindowTheme");
	g_created = SetWindowsHookExW(5, (void*)created, nullptr, GetCurrentThreadId());
	g_read = SetWindowsHookExW(3, (void*)readMessage, nullptr, GetCurrentThreadId());
	g_moved = SetWindowsHookExW(12, (void*)moved, nullptr, GetCurrentThreadId());
}
struct startup final : initquit {
	STATIC_SERVICE(id_initquit)
	void on_init() override { karaoke(0); roundPopups(); g_menus.lead(); SetTimer(nullptr, 0, 500, (void*)applyIcon); } // music always starts with its vocals
	void on_quit() override { g_tray.end(); if (g_created) UnhookWindowsHookEx(g_created); if (g_moved) UnhookWindowsHookEx(g_moved); if (g_read) UnhookWindowsHookEx(g_read); }
};
struct about final : componentversion {
	STATIC_SERVICE(id_version)
	void get_file_name(string_base& out) override { put(out, g_file); }
	void get_component_name(string_base& out) override { put(out, "Eole companion"); }
	void get_component_version(string_base& out) override { put(out, "1.11"); }
	void get_about_message(string_base& out) override { put(out, "Karaoke, song transitions, equalizer, spatial audio, menus, tray and window icon for the Eole theme.\nKaraoke removes what both speakers share, so it needs stereo music. Backing vocals and echo stay."); }
};

/* ---------- registration ---------- */
template<class T> struct single final : factory_base {
	T object;
	constexpr single(const GUID& id, factory_base* next) : factory_base(id, next), object() {}
	void instance_create(service_ref& out) override { service_base* old = out.p; out.p = &object; if (old) old->service_release(); }
};
static constinit single<about> s1(id_version, nullptr);
static constinit single<karaoke_entry> s2(id_entry, &s1);
static constinit single<mixer_entry> s2b(id_entry, &s2);
static constinit single<eq_entry> s2c(id_entry, &s2b);
static constinit single<spatial_entry> s2d(id_entry, &s2c);
static constinit single<commands> s3(id_menu, &s2d);
static constinit single<startup> s4(id_initquit, &s3);
struct client final : foobar2000_client {
	uint32_t get_version() override { return 81; }
	factory_base* get_service_list() override { return &s4; }
	void get_config(void*, void*) override {}
	void set_config(void*, void*) override {}
	void set_library_path(const char*, const char* name) override { if (name) { size_t n = 0; while (name[n]) n++; char* copy = (char*)operator new(n + 1); if (copy) { memcpy(copy, name, n + 1); g_file = copy; } } }
	void services_init(bool) override {}
	bool is_debug() override { return false; }
};
static constinit client g_client;
extern "C" __declspec(dllexport) foobar2000_client* foobar2000_get_interface(foobar2000_api* api, HANDLE) { g_api = api; return &g_client; }
extern "C" int __stdcall _DllMainCRTStartup(HANDLE, DWORD, void*) { return 1; }
