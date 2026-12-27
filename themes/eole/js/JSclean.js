// Tidying up names of songs, artists and albums. No panel functions in here, so it can be tried out without the player.
var EoleClean = (function() {
	var SMALL = /^(a|an|the|and|or|but|of|in|on|at|to|for|by|with|from|vs|n|ng|sa|ang|na|ni|si|de|la|el|y|du|le)$/i;
	var EXTRA = "(?:\\d{4}\\s+)?(?:digital(?:ly)?\\s+)?(?:re-?master(?:ed)?|explicit|clean|album version|single version|original version|original mix|bonus track(?: version)?|radio edit|(?:official )?(?:music )?(?:video|audio)|(?:official )?lyrics?(?: video)?|mono|stereo|hd|hq|4k|visuali[sz]er)(?:\\s+(?:version|edition|\\d{4}))?(?:\\s*[-\\/,]\\s*[^()\\[\\]]*)?";
	var EDITION = "(?:\\d{4}\\s+)?(?:super\\s+)?(?:deluxe|expanded|special|limited|anniversary|collector'?s|bonus track|international|\\d+(?:st|nd|rd|th) anniversary)[^()\\[\\]]*";
	function spaces(v) { return String(v).replace(/[\u00a0\u2000-\u200b\u3000\t\r\n]+/g, " ").replace(/ {2,}/g, " ").replace(/\s+([,;:!?)\]])/g, "$1").replace(/([(\[])\s+/g, "$1").trim(); }
	function capital(v) { // every word begins with a capital; what is written in its own way (AC/DC, iPhone, McFly) stays
		var shout = v === v.toUpperCase() && v !== v.toLowerCase() && v.replace(/[^\p{L}]/gu, "").length > 4, parts = v.split(/(\s+|[-\/(\[&+.\u2013\u2014"\u201C])/), words = parts.filter(function(p) { return /\p{L}/u.test(p); }), n = 0;
		return parts.map(function(p) {
			if(!/\p{L}/u.test(p)) return p;
			n++;
			var low = p.toLowerCase(), first = n == 1 || n == words.length;
			if(shout) p = low; else if(p !== low) return p;
			if(SMALL.test(p) && !first) return p;
			return p.replace(/\p{L}/u, function(c) { return c.toUpperCase(); });
		}).join("");
	}
	function without(v, what) {
		var out = v.replace(new RegExp("\\s*[(\\[]\\s*" + what + "\\s*[)\\]]", "gi"), "").replace(new RegExp("\\s+[-\u2013]\\s+" + what + "\\s*$", "i"), "");
		return spaces(out) || v;
	}
	function extras(v) { return without(v, EXTRA); } // (Remastered 2011), [Explicit], - 2009 Remaster; (Live) and (Acoustic) are other recordings and stay
	function editions(v) { return without(without(v, EDITION), EXTRA); }
	function split(title) { var m = /^(.{1,80}?)\s+[-\u2013\u2014]\s+(.+)$/.exec(spaces(title)); return m ? {artist: m[1].replace(/^\d{1,3}[. ]\s*/, ""), title: m[2]} : null; }
	function fromFile(path, artist) { // "03. Oasis - Wonderwall.flac", "1-05 Wonderwall.mp3"
		var name = spaces(String(path).split(/[\\\/]/).pop().replace(/\.\w{2,5}$/, "").replace(/_/g, " ")), out = {}, m = /^(?:(\d)[-.])?(\d{1,3})(?:\s*[-.)]\s*|\s+)(?=\D)(.+)$/.exec(name);
		if(m && !m[1] && /^\d+\s+[^\s.)-]/.test(name) && (Number(m[2]) > 40 || m[2].length < 2)) m = null; // "99 Luftballons" is not number 99
		if(m && Number(m[2]) > 0) { if(m[1]) out.disc = m[1]; out.track = String(Number(m[2])); name = m[3]; }
		var s = split(name);
		if(s) { if(!artist) out.artist = s.artist; name = !artist || key(s.artist) == key(artist) ? s.title : name; }
		out.title = name;
		return out;
	}
	// The same name written in another way has the same key.
	function key(v) { return String(v).normalize("NFD").replace(/[\u0300-\u036f]/g, "").toLowerCase().replace(/\s*[&+]\s*|\s+and\s+/g, "&").replace(/^the\s+/, "").replace(/,\s*the$/, "").replace(/[^a-z0-9&\u0100-\uffff]+/g, ""); }
	/* Everyone who is on a song. values: the artist tag, one or more; title: for "(feat. ...)"; known: Map from key() to a name that also occurs alone.
	   "feat.", ";" and separate values always part names. A comma, "&", "x" or "with" may belong to a band (Earth, Wind & Fire), so they
	   part names only when at least one of them is known on its own. */
	var SURE = /\s*;\s*|\s+\/\s+|\s*[(\[]\s*(?:feat|ft|featuring)\b\.?\s*|\s+(?:feat|ft|featuring)\b\.?\s+/i, MAYBE = /(\s*,\s+|\s+(?:&|\+|x|\u00d7|and|with|vs\.?)\s+)/i;
	var BAND = /^(the|his|her|their|los|las|friends|co\.?|company|orchestra|sons|band|jr\.?|sr\.?|others|more)\b/i;
	function trimName(v) { v = v.trim(); if(/[)\]]$/.test(v) && !/[(\[]/.test(v)) v = v.slice(0, -1).trim(); return v; }
	function sure(v) { return String(v).split(SURE).map(trimName).filter(Boolean); }
	function alone(v) { return !MAYBE.test(v); }
	function parts(name, known, guests) { // guests: the text stood after "feat.", there a list is a list
		if(alone(name)) return [name];
		if(known.has(key(name)) && known.get(key(name)).whole) return [name];
		var bits = name.split(MAYBE), out = [bits[0]];
		for(var i = 1; i < bits.length; i += 2) { if(!bits[i + 1]) continue; if(BAND.test(bits[i + 1]) && !known.has(key(bits[i + 1]))) out[out.length - 1] += bits[i] + bits[i + 1]; else out.push(bits[i + 1]); }
		out = out.map(function(v) { return v.trim(); }).filter(Boolean);
		return out.length > 1 && (guests || out.some(function(v) { return known.has(key(v)); })) ? out : [name];
	}
	function people(values, title, known) {
		var out = [], seen = {}, add = function(v) { var k = key(v) || v; if(!v || seen[k]) return; seen[k] = true; out.push(known.has(k) ? known.get(k).name : v); };
		values.forEach(function(v) { sure(v).forEach(function(p, i) { parts(p, known, i > 0 && !/;|\s\/\s/.test(v)).forEach(add); }); });
		var m = /(?:[(\[]\s*(?:feat|ft|featuring)\b\.?\s*([^()\[\]]+)[)\]]|\s(?:feat|ft|featuring)\b\.?\s+([^()\[\]]+))/i.exec(title || ""), w = /[(\[]\s*with\s+([^()\[\]]+)[)\]]/i.exec(title || "");
		if(m) parts((m[1] || m[2]).trim(), known, true).forEach(add);
		if(w) parts(w[1].trim(), known, false).forEach(function(v) { if(known.has(key(v))) add(v); }); // "(with strings)" is nobody
		return out;
	}
	function nicer(a, b) { // which way to write it is the better one: the more common, then the one with small and large letters
		var points = function(e) { var v = e.value; return e.count * 10 + (v !== v.toLowerCase() && v !== v.toUpperCase() ? 6 : 0) + (v === spaces(v) ? 2 : 0) + (/[^\u0000-\u007f]/.test(v) ? 1 : 0); };
		return points(b) - points(a) || (a.value < b.value ? -1 : 1);
	}
	function replace(v, from, to, whole) { // plain words, no patterns; large and small letters do not matter
		var f = from.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
		return v.replace(new RegExp(whole ? "(^|[^\\p{L}\\p{N}])" + f + "(?=$|[^\\p{L}\\p{N}])" : f, "giu"), whole ? function(m, a) { return a + to; } : function() { return to; });
	}
	return {spaces: spaces, capital: capital, extras: extras, editions: editions, split: split, fromFile: fromFile, key: key, sure: sure, alone: alone, people: people, nicer: nicer, replace: replace};
})();
if(typeof module !== "undefined") module.exports = EoleClean;
