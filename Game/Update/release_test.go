package main

import (
	"archive/zip"
	"bytes"
	"crypto"
	"crypto/rand"
	"crypto/rsa"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"strings"
	"syscall"
	"testing"
	"time"
)

// The files build-release.ps1 has just made: signed by us, for this version, and the list fits the ZIP.
func TestRelease(t *testing.T) {
	dir := os.Getenv("STAYLIT_RELEASE_DIR")
	if dir == "" {
		t.Skip("no release")
	}
	for _, name := range []string{file, "Stay-Lit-Blackridge-Windows.zip", list} {
		i, e := os.Stat(filepath.Join(dir, name))
		if e != nil {
			t.Fatal(e)
		}
		if i.Size() >= 2<<30 {
			t.Fatalf("%s is too big for GitHub and for the updater in v0.32.2", name)
		}
		d, e := digest(filepath.Join(dir, name), nil)
		if e != nil {
			t.Fatal(e)
		}
		sum, _ := hex.DecodeString(d)
		sig, e := os.ReadFile(filepath.Join(dir, name+".sig"))
		if e != nil {
			t.Fatal(e)
		}
		if len(sig) != 384 || !verify(current, sum, sig, name) {
			t.Fatal("invalid signature: " + name)
		}
		if verify("v0.15.0", sum, sig, name) {
			t.Fatal("replay")
		}
		sum[2] ^= 1
		if verify(current, sum, sig, name) {
			t.Fatal("tamper")
		}
	}
	data, _ := os.ReadFile(filepath.Join(dir, list))
	sig, _ := os.ReadFile(filepath.Join(dir, list+".sig"))
	r, e := read(data, sig)
	if e != nil {
		t.Fatal(e)
	}
	if r.Version != current {
		t.Fatal("list is for " + r.Version)
	}
	want := map[string]int64{}
	for _, f := range r.Files {
		want[f.Path] = f.Size
	}
	for _, p := range r.Parts {
		if d, e := digest(filepath.Join(dir, p.Name), nil); e != nil || d != p.Sha256 {
			t.Fatal("part " + p.Name)
		}
		z, e := zip.OpenReader(filepath.Join(dir, p.Name))
		if e != nil {
			t.Fatal(e)
		}
		for _, f := range z.File {
			n := strings.TrimPrefix(f.Name, "./")
			if n == "" || strings.HasSuffix(n, "/") {
				continue
			}
			if s, ok := want[n]; !ok || s != int64(f.UncompressedSize64) {
				t.Fatal("not in the list: " + n)
			}
			delete(want, n)
		}
		z.Close()
	}
	if len(want) > 0 {
		t.Fatal("listed but not packed", want)
	}
}

func TestVersion(t *testing.T) {
	if number("v99.0.0") <= number(current) || number("v0.6.0") >= number(current) || number("v0.8.0-beta") != -1 || number("v0.33.10") <= number("v0.33.9") {
		t.Fatal("version")
	}
	for _, p := range []string{"StayLit/Saved/Career.txt", "staylit/SAVED/x", "../x", "/x", "C:/x", `a\b`, "a/../b", ".update/new/x", "a:b", "", "NUL"} {
		if inside(p) {
			t.Fatal("lets in " + p)
		}
	}
}

// ---- a small game, a small release, a small GitHub

var base = map[string]string{
	"StayLit.exe": "launcher", "PLAY.txt": "play", "StayLit/Binaries/Win64/StayLit.exe": "game",
	"StayLit/Binaries/Win64/Tools/StayUpdate.exe": "updater", "StayLit/Content/Paks/a.pak": "pak", "Engine/x.dll": "x",
}
var saves = map[string]string{"StayLit/Saved/Career.txt": "ten thousand kills", "StayLit/Saved/Config/Windows/GameUserSettings.ini": "fov"}

func lay(t *testing.T, root string, files map[string]string, tail string) {
	for n, s := range files {
		p := filepath.Join(root, filepath.FromSlash(n))
		if e := os.MkdirAll(filepath.Dir(p), 0755); e != nil {
			t.Fatal(e)
		}
		if e := os.WriteFile(p, []byte(s+tail), 0600); e != nil {
			t.Fatal(e)
		}
	}
}

// state: "old", "new" or what is wrong
func state(root string) string {
	for n, s := range saves {
		if b, _ := os.ReadFile(filepath.Join(root, filepath.FromSlash(n))); string(b) != s {
			return "SAVES TOUCHED " + n
		}
	}
	got := map[string]string{}
	filepath.Walk(root, func(p string, i os.FileInfo, e error) error {
		rel, _ := filepath.Rel(root, p)
		rel = filepath.ToSlash(rel)
		if e == nil && !i.IsDir() && !strings.HasPrefix(rel, ".update") && !strings.HasPrefix(rel, "StayLit/Saved") {
			b, _ := os.ReadFile(p)
			got[rel] = string(b)
		}
		return nil
	})
	same := func(tail, extra string) bool {
		for k, s := range base {
			if got[k] != s+tail {
				return false
			}
		}
		_, ok := got[extra]
		return ok && len(got) == len(base)+1
	}
	if same(" 1", "StayLit/Content/Paks/stale.pak") {
		return "old"
	}
	if same(" 2", "StayLit/Content/Paks/b.pak") {
		return "new"
	}
	return fmt.Sprint("MIXED ", got)
}

func oldGame(t *testing.T) place {
	root := t.TempDir()
	lay(t, root, base, " 1")
	lay(t, root, map[string]string{"StayLit/Content/Paks/stale.pak": "s"}, "")
	lay(t, root, saves, "")
	patience = time.Millisecond
	return place{root}
}

func staged(t *testing.T, g place) []string {
	lay(t, g.up("new"), base, " 2")
	lay(t, g.up("new"), map[string]string{"StayLit/Content/Paks/b.pak": "b"}, "")
	names := []string{"StayLit/Content/Paks/b.pak"}
	for n := range base {
		names = append(names, n)
	}
	return names
}

type cut struct{}

// The power goes out at every single step, also while undoing. The next start makes it whole, and there is always a launcher.
func TestPowerCut(t *testing.T) {
	for _, back := range []bool{false, true} {
		for at := 1; ; at++ {
			g := oldGame(t)
			names := staged(t, g)
			if back { // one file that is in the list and nowhere else: this cannot be finished, so everything has to go back
				names = append(names, "Engine/never.dll")
			}
			if e := g.plan("v9.0.0", names, nil); e != nil {
				t.Fatal(e)
			}
			n, died := 0, false
			step = func(string) {
				if n++; n == at {
					panic(cut{})
				}
			}
			func() {
				defer func() { died = recover() != nil }()
				g.finish()
			}()
			step = func(string) {}
			if b, e := os.ReadFile(g.at("StayLit.exe")); e != nil || !strings.HasPrefix(string(b), "launcher") {
				t.Fatal("no launcher after the cut at", at)
			}
			g.finish()
			want := map[bool]string{false: "new", true: "old"}[back]
			if s := state(g.root); s != want {
				t.Fatal("cut at ", at, " back ", back, ": ", s)
			}
			if exists(g.up("journal.json")) {
				t.Fatal("journal left")
			}
			g.tidy(true)
			if exists(g.up("old")) || exists(g.up("new")) {
				t.Fatal("rest left")
			}
			if !died {
				t.Log("back", back, "steps", at-1)
				break
			}
		}
	}
}

// Somebody holds a file of the old game open, without letting others rename it: nothing changes.
func TestHeld(t *testing.T) {
	g := oldGame(t)
	names := staged(t, g)
	free, e := hold(g.at("StayLit/Content/Paks/a.pak"))
	if e != nil {
		t.Fatal(e)
	}
	if e = g.plan("v9.0.0", names, nil); e == nil {
		e = g.finish()
	}
	free()
	if e == nil {
		t.Fatal("renamed a held file?")
	}
	if s := state(g.root); s != "old" {
		t.Fatal(s)
	}
}

type hub struct {
	*httptest.Server
	files map[string][]byte
	stop  int // break off after so many bytes, at every request
	asked []string
}

func (h *hub) ServeHTTP(w http.ResponseWriter, r *http.Request) {
	name := r.URL.Path[strings.LastIndex(r.URL.Path, "/")+1:]
	h.asked = append(h.asked, name+" "+r.Header.Get("Range"))
	b, ok := h.files[name]
	if !ok {
		http.NotFound(w, r)
		return
	}
	if h.stop > 0 && strings.HasSuffix(name, ".zip") {
		var from int
		fmt.Sscanf(r.Header.Get("Range"), "bytes=%d-", &from)
		w.Header().Set("Content-Length", fmt.Sprint(len(b)-from))
		if from > 0 {
			w.Header().Set("Content-Range", fmt.Sprintf("bytes %d-%d/%d", from, len(b)-1, len(b)))
			w.WriteHeader(206)
		}
		w.Write(b[from:min(len(b), from+h.stop)])
		return
	}
	http.ServeContent(w, r, "", time.Time{}, bytes.NewReader(b))
}

func release1(t *testing.T, tag string, change func(r *release)) *hub {
	key, e := rsa.GenerateKey(rand.Reader, 3072)
	if e != nil {
		t.Fatal(e)
	}
	files := map[string]string{"StayLit/Content/Paks/b.pak": "b"}
	for n, s := range base {
		files[n] = s + " 2"
	}
	var b bytes.Buffer
	z := zip.NewWriter(&b)
	r := release{Format: 1, Version: tag}
	for n, s := range files {
		w, _ := z.Create("./" + n)
		w.Write([]byte(s))
		sum := sha256.Sum256([]byte(s))
		r.Files = append(r.Files, entry{n, int64(len(s)), hex.EncodeToString(sum[:]), 0})
	}
	z.SetComment(strings.Repeat("x", 60000)) // something to break off in
	z.Close()
	sum := sha256.Sum256(b.Bytes())
	r.Parts = []part{{"game.zip", int64(b.Len()), hex.EncodeToString(sum[:])}}
	if change != nil {
		change(&r)
	}
	data, _ := json.Marshal(r)
	sum = sha256.Sum256(data)
	msg := sha256.Sum256([]byte(tag + " " + hex.EncodeToString(sum[:]) + " " + list))
	sig, _ := rsa.SignPKCS1v15(nil, key, crypto.SHA256, msg[:])
	h := &hub{files: map[string][]byte{"game.zip": b.Bytes(), list: data, list + ".sig": sig}}
	h.Server = httptest.NewServer(h)
	t.Cleanup(h.Close)
	public, github, sources, plain, version = base64.StdEncoding.EncodeToString(key.N.Bytes()), h.URL, h.URL+"/updates.json", "yes", "v1.0.0"
	return h
}

func try(g place) error {
	_, _, _, e := g.prepare(3*time.Second, false)
	return e
}

func TestWay(t *testing.T) {
	// The fake updater in the test cannot say its version, so the release is refused at the last check, and nothing has changed.
	g := oldGame(t)
	os.MkdirAll(g.up(), 0755)
	release1(t, "v2.0.0", nil)
	for turn := 1; turn <= 2; turn++ {
		if e := try(g); e == nil || !strings.HasPrefix(e.Error(), "apply: the new updater") {
			t.Fatal(e)
		}
		if g.tried("v2.0.0") != turn || state(g.root) != "old" {
			t.Fatal("tries")
		}
	}
	if e := try(g); e != errNone {
		t.Fatal("a third try", e)
	}
	if _, _, _, e := g.prepare(3*time.Second, true); e == nil || e == errNone {
		t.Fatal("the button has to try again", e)
	}
	version = "v2.0.0"
	if e := try(g); e != errNone {
		t.Fatal(e)
	}
}

func TestBroken(t *testing.T) {
	g := oldGame(t)
	h := release1(t, "v2.0.0", nil)
	h.stop = 25000 // breaks off again and again, but gets further each time
	r, e := newest(time.Second)
	if e != nil {
		t.Fatal(e)
	}
	os.MkdirAll(g.up(), 0755)
	if e = load(r, r.Parts[0], g.up("x"), 0, 1); e != nil {
		t.Fatal(e, h.asked)
	}
	if d, _ := digest(g.up("x"), nil); d != r.Parts[0].Sha256 {
		t.Fatal("put together wrongly")
	}
	// half a file from before
	h.stop, h.asked = 0, nil
	os.Truncate(g.up("x"), 1000)
	if e = load(r, r.Parts[0], g.up("x"), 0, 1); e != nil || len(h.asked) != 1 || h.asked[0] != "game.zip bytes=1000-" {
		t.Fatal(e, h.asked)
	}
	// not what was signed
	good := h.files["game.zip"]
	h.files["game.zip"] = append([]byte{}, good...)
	h.files["game.zip"][30] ^= 1
	if e = try(g); e == nil || !strings.Contains(e.Error(), "not what was signed") || state(g.root) != "old" {
		t.Fatal(e)
	}
	// a list nobody signed
	h.files[list] = bytes.Replace(h.files[list], []byte("v2.0.0"), []byte("v3.0.0"), 1)
	if e = try(g); e == nil || !strings.Contains(e.Error(), "not signed") {
		t.Fatal(e)
	}
	// nobody there, and somebody who never answers
	h.Close()
	if e = try(g); e == nil || !strings.HasPrefix(e.Error(), "release check") {
		t.Fatal(e)
	}
	slow := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) { <-r.Context().Done() }))
	github, sources = slow.URL, slow.URL
	start := time.Now()
	if e = try(g); e == nil || time.Since(start) > 4*time.Second {
		t.Fatal(e, time.Since(start))
	}
	slow.CloseClientConnections()
	slow.Close()
}

func TestList(t *testing.T) {
	for n, c := range map[string]func(*release){
		"saves":   func(r *release) { r.Files[0].Path = "StayLit/Saved/Career.txt" },
		"outside": func(r *release) { r.Files[0].Path = "../x" },
		"part":    func(r *release) { r.Files[0].Part = 1 },
		"name":    func(r *release) { r.Parts[0].Name = "../game.zip" },
		"twice":   func(r *release) { r.Files[0].Path = strings.ToUpper(r.Files[1].Path) },
		"format":  func(r *release) { r.Format = 2 },
	} {
		release1(t, "v2.0.0", c)
		if _, e := newest(time.Second); e == nil {
			t.Fatal("accepts ", n)
		}
	}
	release1(t, "v2.0.0", nil)
	plain = "" // what a player has: https only
	if _, e := newest(time.Second); e == nil {
		t.Fatal("accepts http")
	}
}

// An own update server beside GitHub, and GitHub stands in when the other one has lost the game.
func TestSources(t *testing.T) {
	g := oldGame(t)
	h := release1(t, "v2.0.0", nil)
	other := &hub{files: map[string][]byte{list: h.files[list], list + ".sig": h.files[list+".sig"]}}
	other.Server = httptest.NewServer(other)
	defer other.Close()
	h.files["updates.json"] = []byte(`{"sources":["` + other.URL + `/","ftp://x"]}`)
	r, e := newest(2 * time.Second)
	if e != nil || len(r.from) != 2 || r.from[0] != other.URL {
		t.Fatal(e, r)
	}
	os.MkdirAll(g.up(), 0755)
	if e = load(r, r.Parts[0], g.up("x"), 0, 1); e != nil {
		t.Fatal(e)
	}
}

// Parts that have not changed are not loaded, and their files stay.
func TestUnchangedPart(t *testing.T) {
	g := oldGame(t)
	release1(t, "v2.0.0", func(r *release) {
		s := sha256.Sum256([]byte("x 1"))
		for i := range r.Files {
			if r.Files[i].Path == "Engine/x.dll" {
				r.Files[i].Sha256, r.Files[i].Part = hex.EncodeToString(s[:]), 1
			}
		}
		r.Parts = append(r.Parts, part{"engine.zip", 5, strings.Repeat("0", 64)})
	})
	r, e := newest(time.Second)
	if e != nil {
		t.Fatal(e)
	}
	if need := g.missing(r); !need[0] || need[1] {
		t.Fatal(need)
	}
	var names []string
	for _, n := range staged(t, g) {
		if n != "Engine/x.dll" {
			names = append(names, n)
		}
	}
	if e = g.plan("v2.0.0", names, map[string]bool{"engine/x.dll": true}); e == nil {
		e = g.finish()
	}
	if b, _ := os.ReadFile(g.at("Engine/x.dll")); e != nil || string(b) != "x 1" {
		t.Fatal(e, string(b))
	}
}

// The installer's way: what it has laid down goes in, old files go out, the saves stay.
func TestAdopt(t *testing.T) {
	g := oldGame(t)
	staged(t, g)
	version = current
	if e := adopt(g); e != nil {
		t.Fatal(e)
	}
	if s := state(g.root); s != "new" {
		t.Fatal(s)
	}
	first := place{t.TempDir()} // a PC that has never had the game
	lay(t, first.root, saves, "")
	staged(t, first)
	if e := adopt(first); e != nil || state(first.root) != "new" {
		t.Fatal(e, state(first.root))
	}
}

// hold opens a file as the game opens its packages: others may read it, nobody may rename it.
func hold(path string) (func(), error) {
	p, _ := syscall.UTF16PtrFromString(path)
	h, e := syscall.CreateFile(p, syscall.GENERIC_READ, syscall.FILE_SHARE_READ, nil, syscall.OPEN_EXISTING, 0, 0)
	return func() { syscall.CloseHandle(h) }, e
}
