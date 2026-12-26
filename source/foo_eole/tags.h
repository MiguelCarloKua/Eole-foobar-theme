// Writes the info of songs. Every file is read at that moment, only the fields named by the theme are changed, and it is written back by
// foobar2000: lyrics, covers, ReplayGain and fields the theme knows nothing of stay as they are.
// <profile>\wsh-data\eole-tags.txt, UTF-8: for every song  path 1F number, then for every field  1F name 1F value (1E value)*  ; songs end with 1D.
// When it begins with 1C, what the fields said before is kept in eole-tags-old.txt, in the same form. Undo is to write that again.
extern "C" { WIN DWORD __stdcall GetFileSize(HANDLE, DWORD*); WIN int __stdcall WriteFile(HANDLE, const void*, DWORD, DWORD*, void*); }
struct ABSTRACT song_place : playable_location {
	virtual void set_path(const char*) = 0;
	virtual uint32_t get_subsong() const = 0;
	virtual void set_subsong(uint32_t) = 0;
};
struct ABSTRACT bit_array { virtual bool get(size_t) const = 0; virtual size_t find(bool, size_t, intptr_t) const = 0; };
struct one_bit final : bit_array { // one entry, or all of them
	size_t at; bool all;
	one_bit(size_t at, bool all) : at(at), all(all) {}
	bool get(size_t n) const override { return all || n == at; }
	size_t find(bool v, size_t start, intptr_t count) const override { intptr_t step = count < 0 ? -1 : 1, left = count < 0 ? -count : count; while (left > 0 && get(start) != v) { start += step; left--; } return start; }
};
struct ABSTRACT file_info {
	virtual double get_length() const = 0; virtual void set_length(double) = 0;
	virtual void set_replaygain(const void*) = 0; virtual void* get_replaygain(void*) const = 0;
	virtual size_t meta_get_count() const = 0;
	virtual const char* meta_enum_name(size_t) const = 0;
	virtual size_t meta_enum_value_count(size_t) const = 0;
	virtual const char* meta_enum_value(size_t, size_t) const = 0;
	virtual size_t meta_find_ex(const char*, size_t) const = 0;
	virtual size_t meta_set_ex(const char*, size_t, const char*, size_t) = 0;
	virtual void meta_insert_value_ex(size_t, size_t, const char*, size_t) = 0;
	virtual void meta_remove_mask(const bit_array&) = 0;
};
struct ABSTRACT info_filter : service_base { virtual bool apply_filter(service_ref* song, const void* stats, file_info& info) = 0; }; // passed by value there: the one who is called lets go of it
struct ABSTRACT song_list { virtual size_t get_count() const = 0; virtual void get_item_ex(service_ref& out, size_t) const = 0; };
struct ABSTRACT metadb : service_base { virtual void database_lock() = 0; virtual void database_unlock() = 0; virtual void handle_create(service_ref& out, const playable_location&) = 0; };
struct ABSTRACT metadb_io : service_base {
	virtual void unused1() = 0; virtual void unused2() = 0; virtual void unused3() = 0; virtual void unused4() = 0; virtual void unused5() = 0; virtual void unused6() = 0; virtual void unused7() = 0;
	virtual void unused8() = 0; virtual void unused9() = 0; virtual void unused10() = 0; virtual void unused11() = 0; virtual void unused12() = 0; virtual void unused13() = 0;
	virtual void load_info_async(const song_list&, int, HWND, uint32_t, service_ref*) = 0;
	virtual void update_info_async(const song_list&, service_ref* filter, HWND, uint32_t, service_ref* notify) = 0;
};
static constexpr GUID
	id_metadb = {0x609d48c8,0xc6a6,0x4784,{0x8b,0xbd,0xfd,0xd3,0x2b,0xf0,0x74,0x0e}},
	id_io     = {0x64d18b80,0x5e97,0x40e4,{0xa3,0x0c,0xa4,0x64,0x0c,0x60,0xbc,0xe5}},
	id_io2    = {0x265c4ece,0xffb2,0x4299,{0x91,0xb5,0x6c,0xa6,0x60,0x3d,0xa1,0x53}},
	id_filter = {0x45d0b800,0xde83,0x4a77,{0xad,0x34,0x3f,0x84,0x2d,0x40,0xe7,0x95}};
struct tag_job final : info_filter, song_list {
	volatile long refs = 1;
	char* text = nullptr; size_t n = 0, last = 0; HANDLE old = (HANDLE)-1; char* line = nullptr; size_t long_ = 0, room = 0; bool keep = false;
	struct song { const char* path; uint32_t number; char *fields, *end; service_ref handle; }* songs = nullptr;
	int service_add_ref() override { return __atomic_add_fetch(&refs, 1, __ATOMIC_SEQ_CST); }
	int service_release() override {
		int left = __atomic_sub_fetch(&refs, 1, __ATOMIC_SEQ_CST);
		if (!left) { if (old != (HANDLE)-1) CloseHandle(old); operator delete(line); operator delete(songs); operator delete(text); operator delete((void*)this); }
		return left;
	}
	bool service_query(service_ref& out, const GUID& id) override { if (!same(id, id_filter) && !same(id, id_base)) return false; service_add_ref(); out.p = (info_filter*)this; return true; }
	size_t get_count() const override { return n; }
	void get_item_ex(service_ref& out, size_t i) const override { service_base* old = out.p; out.p = songs[i].handle.p; if (out.p) out.p->service_add_ref(); if (old) old->service_release(); }
	static size_t len(const char* s) { size_t k = 0; while (s[k]) k++; return k; }
	static bool equal(const char* a, const char* b) { while (*a && *a == *b) a++, b++; return *a == *b; }
	static char* cut(char*& at, char* end, char mark) { char* from = at; while (at < end && *at != mark) at++; if (at < end) *at++ = 0; return from; }
	bool read() {
		static wchar_t path[1024];
		if (!profileFile(path, 1024, "\\wsh-data\\eole-tags.txt")) return false;
		HANDLE f = CreateFileW(path, 0x80000000u, 7, nullptr, 3, 0, nullptr);
		if (f == (HANDLE)-1) return false;
		DWORD size = GetFileSize(f, nullptr), got = 0;
		if (size && size < 256u << 20) text = (char*)operator new((size_t)size + 1);
		bool ok = text && ReadFile(f, text, size, &got, nullptr) && got == size;
		CloseHandle(f);
		if (!ok) return false;
		char *at = text, *end = text + size; size_t most = 0;
		if (size > 2 && (uint8_t)at[0] == 0xEF && (uint8_t)at[1] == 0xBB) at += 3;
		if (at < end && *at == 0x1C) { at++; keep = true; }
		for (char* c = at; c < end; c++) most += *c == 0x1D;
		if (!most || !(songs = (song*)operator new(most * sizeof(song)))) return false;
		while (at < end && n < most) {
			char* s = at; cut(at, end, 0x1D); char* stop = at - 1; // where the mark was
			song& it = songs[n];
			it.path = cut(s, stop, 0x1F); const char* number = cut(s, stop, 0x1F);
			it.number = 0; for (; *number >= '0' && *number <= '9'; number++) it.number = it.number * 10 + (*number - '0');
			it.fields = s; it.end = stop;
			if (*it.path && s < stop) n++;
		}
		return n > 0;
	}
	bool apply_filter(service_ref* which, const void*, file_info& info) override { // in a thread of its own, one song after the other
		bool done = false;
		if (which->p) {
			const song_place& place = (const song_place&)((metadb_handle*)which->p)->get_location();
			const char* path = place.get_path(); uint32_t number = place.get_subsong();
			for (size_t k = 0, i = last; k < n && !done; k++, i = i + 1 < n ? i + 1 : 0) if (songs[i].number == number && equal(songs[i].path, path)) { last = i; if (keep && !remember(songs[i], info)) break; change(songs[i], info); done = true; }
			which->p->service_release(); which->p = nullptr;
		}
		return done;
	}
	bool add(const char* p, size_t k) {
		if (long_ + k > room) {
			size_t want = (long_ + k) * 2 + 1024; char* bigger = (char*)operator new(want);
			if (!bigger) return false;
			if (line) memcpy(bigger, line, long_);
			operator delete(line); line = bigger; room = want;
		}
		memcpy(line + long_, p, k); long_ += k;
		return true;
	}
	bool remember(const song& it, const file_info& info) { // without this nothing is changed
		char digits[12]; int d = 12; uint32_t v = it.number; do digits[--d] = (char)('0' + v % 10); while (v /= 10);
		long_ = 0;
		bool ok = add(it.path, len(it.path)) && add("\x1F", 1) && add(digits + d, 12 - d);
		for (const char* at = it.fields; at < it.end && ok;) {
			const char* e = at; while (e < it.end && *e != 0x1F) e++;
			ok = add("\x1F", 1) && add(at, e - at) && add("\x1F", 1);
			size_t i = info.meta_find_ex(at, e - at);
			if (i < info.meta_get_count()) for (size_t k = 0, all = info.meta_enum_value_count(i); k < all && ok; k++) { const char* old1 = info.meta_enum_value(i, k); ok = (!k || add("\x1E", 1)) && add(old1, len(old1)); }
			at = e < it.end ? e + 1 : e; while (at < it.end && *at != 0x1F) at++; if (at < it.end) at++;
		}
		DWORD wrote = 0;
		return ok && add("\x1D", 1) && old != (HANDLE)-1 && WriteFile(old, line, (DWORD)long_, &wrote, nullptr) && wrote == long_;
	}
	static void change(const song& it, file_info& info) {
		// the text stays as it is, for the same song may come again: every piece is measured instead of cut
		for (const char* at = it.fields; at < it.end;) {
			auto until = [&](const char* p, char a, char b) { while (p < it.end && *p != a && *p != b) p++; return p; };
			const char *name = at, *e = until(at, 0x1F, 0x1F); size_t named = e - name; const char* v = e < it.end ? e + 1 : e; size_t where = SIZE_MAX, values = 0;
			for (;;) {
				const char* w = until(v, 0x1F, 0x1E);
				if (w > v) { if (!values) where = info.meta_set_ex(name, named, v, w - v); else info.meta_insert_value_ex(where, values, v, w - v); values++; }
				bool more = w < it.end && *w == 0x1E;
				v = w < it.end ? w + 1 : w;
				if (!more) break;
			}
			if (!values) { size_t old = info.meta_find_ex(name, named); if (old < info.meta_get_count()) info.meta_remove_mask(one_bit(old, false)); }
			at = v;
		}
	}
	static bool service(service_ref& out, const GUID& id) { class_ref c = g_api->find_class(id); return c && g_api->count(c) && g_api->create(out, c, 0) && out.p; }
	static void run() {
		service_ref base = {nullptr}, io = {nullptr}, db = {nullptr};
		void* room = operator new(sizeof(tag_job));
		if (!room) return;
		tag_job* job = new(room) tag_job;
		static wchar_t path[1024];
		if (job->read() && job->keep && profileFile(path, 1024, "\\wsh-data\\eole-tags-old.txt")) job->old = CreateFileW(path, 0x40000000u, 1, nullptr, 2, 0, nullptr);
		if (job->n && (!job->keep || job->old != (HANDLE)-1) && service(base, id_io) && base.p->service_query(io, id_io2) && service(db, id_metadb)) {
			struct place final : song_place {
				const song* s;
				const char* get_path() const override { return s->path; } void set_path(const char*) override {}
				uint32_t get_subsong() const override { return s->number; } void set_subsong(uint32_t) override {}
			} p;
			for (size_t i = 0; i < job->n; i++) { p.s = &job->songs[i]; job->songs[i].handle.p = nullptr; ((metadb*)db.p)->handle_create(job->songs[i].handle, p); }
			service_ref filter = {(info_filter*)job}, none = {nullptr};
			job->service_add_ref();
			((metadb_io*)io.p)->update_info_async(*job, &filter, g_api->main_window(), 4, &none); // the progress window only shows when it takes a while
			for (size_t i = 0; i < job->n; i++) if (job->songs[i].handle.p) { job->songs[i].handle.p->service_release(); job->songs[i].handle.p = nullptr; }
		}
		if (io.p) io.p->service_release();
		if (base.p) base.p->service_release();
		if (db.p) db.p->service_release();
		job->service_release();
	}
};
