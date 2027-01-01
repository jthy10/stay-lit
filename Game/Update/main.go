// StayUpdate.exe brings the game to the newest release.
//
//	StayUpdate.exe <pid>                          the button UPDATE GAME: words for the menu go to status.txt beside it
//	StayUpdate.exe -launch <pid> <game> [args]    the launcher, before the game starts: lines for its splash go to standard output
//	StayUpdate.exe -finish <game>                 finishes or undoes a swap that was cut off (power loss)
//	StayUpdate.exe -adopt <game>                  the installer: puts in what it has laid down in .update\new
//	StayUpdate.exe -version
//
// Everything happens in <game>\.update until the new version lies there complete, checked and flushed. Then the files
// change places by renaming, from a list (journal.json) that a later start can finish or undo. Saved is never touched.
package main

import (
	"archive/zip"
	"context"
	"crypto"
	"crypto/rsa"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"math/big"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"strconv"
	"strings"
	"syscall"
	"time"
	"unsafe"
)

const current = "v0.33.0"
const file = "Stay-Lit-Pine-Setup.exe"
const list = "Stay-Lit-Update.json"

// Changed only when a test copy is built (-ldflags -X), never in a release.
var (
	public  = "pJQBihnidvLt8Rl95itVIpijGNAuWKPG1kubNIrMtLFXa3LpO/p2Vr3lUh15wvRRqd3JLHhEVEyxR5kVlt3slLHsWe6S02NuZZjsVV6tTfTacAWiLGjfh3fWmQ2RXqgfzYOg18/SnQHRvPPkFVepXausDw1k6BYKivT/YIPd8e6A81vuaq1VQN9QHRMXWoHV85CgoajsO1IE7PradhSj8WrCpoeD4duaN8iMzB8eh/CHUujAvx8JaJk3+eeVOkDCR8aULTXoNDGPJCPJl2OweY8BPdP+UDW4gqBK7OgJZdnU8SDgvWw3ewEY91lRsOgifUALIPGbp0KzM1gD6t07a6khi23oz7yoffwazM+1+reEi3Q4VqDtnESoXEsEdOyvRj7mL127u89lwXP/fsDdl6qvj991aRin03P/91006lMCF8cW5n5xK1RDkEUFQebIZosVQkRVJYXJxg9chbNUBhXETGr/w2GjONVNc+AW2wooPyeSdnJEzx0pShKHTroF"
	github  = "https://github.com/jthy10/stay-lit/releases"
	sources = "https://raw.githubusercontent.com/jthy10/stay-lit/main/updates.json" // {"sources":["https://..."]}: other places with the same layout
	version = ""
	plain   = "" // "yes": a test may use http on this PC
)

var errBusy = errors.New("the game is running")
var errNone = errors.New("nothing new")

// ---- the words: one line each for the launcher, a file for the menu of a running game

var tell = func(string) {}

func status(m string) {
	if os.WriteFile("status.new", []byte(m), 0600) != nil {
		return
	}
	for attempt := 0; attempt < 6; attempt++ {
		if os.Rename("status.new", "status.txt") == nil {
			return
		}
		time.Sleep(30 * time.Millisecond)
	}
}

func menuWords(line string) {
	w := strings.Fields(line)
	part := func() int64 {
		a, _ := strconv.ParseInt(w[1], 10, 64)
		b, _ := strconv.ParseInt(w[2], 10, 64)
		return a * 100 / max(b, 1)
	}
	switch w[0] {
	case "GET":
		status(fmt.Sprintf("Downloading %s    %d%%", w[3], part()))
	case "VERIFY":
		status("Checking the download")
	case "UNPACK":
		status(fmt.Sprintf("Unpacking    %d%%", part()))
	case "SWAP":
		status("Installing update") // the game quits when it reads exactly this
	}
}

// ---- the release: a signed list names its parts and every file in them

type part struct {
	Name   string `json:"name"`
	Size   int64  `json:"size"`
	Sha256 string `json:"sha256"`
}
type entry struct {
	Path   string `json:"path"` // with /
	Size   int64  `json:"size"`
	Sha256 string `json:"sha256"`
	Part   int    `json:"part"`
}
type release struct {
	Format  int     `json:"format"`
	Version string  `json:"version"`
	Parts   []part  `json:"parts"`
	Files   []entry `json:"files"`
	from    []string
}

func number(tag string) int64 {
	if !regexp.MustCompile("^v[0-9]{1,5}[.][0-9]{1,5}[.][0-9]{1,5}$").MatchString(tag) {
		return -1
	}
	var result int64
	for _, s := range strings.Split(tag[1:], ".") {
		n, _ := strconv.Atoi(s)
		result = result*100000 + int64(n)
	}
	return result
}

func verify(tag string, digest, sig []byte, name string) bool {
	b, e := base64.StdEncoding.DecodeString(public)
	if e != nil {
		return false
	}
	key := rsa.PublicKey{N: new(big.Int).SetBytes(b), E: 65537}
	msg := sha256.Sum256([]byte(tag + " " + hex.EncodeToString(digest) + " " + name))
	return rsa.VerifyPKCS1v15(&key, crypto.SHA256, msg[:], sig) == nil
}

var partName = regexp.MustCompile(`^[A-Za-z0-9][A-Za-z0-9._-]{0,99}$`)
var hash64 = regexp.MustCompile(`^[0-9a-f]{64}$`)

// inside: only what an update may put into the game's folder. Saved and .update are not among it.
func inside(p string) bool {
	if p == "" || strings.ContainsAny(p, `\:*?"<>|`) || !filepath.IsLocal(filepath.FromSlash(p)) || filepath.ToSlash(filepath.Clean(p)) != p {
		return false
	}
	low := strings.ToLower(p)
	return !strings.HasPrefix(low, "staylit/saved") && !strings.HasPrefix(low, ".update")
}

func read(data, sig []byte) (*release, error) {
	var r release
	if e := json.Unmarshal(data, &r); e != nil {
		return nil, e
	}
	sum := sha256.Sum256(data)
	if number(r.Version) < 0 || !verify(r.Version, sum[:], sig, list) {
		return nil, errors.New("the list is not signed by us")
	}
	if r.Format != 1 || len(r.Parts) < 1 || len(r.Parts) > 64 || len(r.Files) < 1 || len(r.Files) > 50000 {
		return nil, errors.New("the list cannot be read by this version")
	}
	for _, p := range r.Parts {
		if !partName.MatchString(p.Name) || p.Size < 1 || p.Size > 8<<30 || !hash64.MatchString(p.Sha256) {
			return nil, errors.New("bad part in the list")
		}
	}
	seen := map[string]bool{}
	for _, f := range r.Files {
		low := strings.ToLower(f.Path)
		if !inside(f.Path) || seen[low] || f.Size < 0 || f.Part < 0 || f.Part >= len(r.Parts) || !hash64.MatchString(f.Sha256) {
			return nil, fmt.Errorf("bad file in the list: %q", f.Path)
		}
		seen[low] = true
	}
	for _, must := range []string{"staylit.exe", "staylit/binaries/win64/staylit.exe", "staylit/binaries/win64/tools/stayupdate.exe"} {
		if !seen[must] {
			return nil, errors.New("the list lacks " + must)
		}
	}
	return &r, nil
}

// ---- the net: https only. Who sends the bytes does not matter, the signature decides.

var client = &http.Client{CheckRedirect: func(req *http.Request, via []*http.Request) error {
	if len(via) > 5 || !secure(req.URL) {
		return errors.New("invalid redirect")
	}
	return nil
}}

func secure(u *url.URL) bool {
	return u.Scheme == "https" || (plain == "yes" && u.Scheme == "http")
}

func open(ctx context.Context, address string, from int64) (*http.Response, error) {
	u, e := url.Parse(address)
	if e != nil || !secure(u) {
		return nil, errors.New("bad address")
	}
	req, e := http.NewRequestWithContext(ctx, http.MethodGet, address, nil)
	if e != nil {
		return nil, e
	}
	req.Header.Set("User-Agent", "StayLit-Update")
	if from > 0 {
		req.Header.Set("Range", fmt.Sprintf("bytes=%d-", from))
	}
	r, e := client.Do(req)
	if e != nil {
		return nil, e
	}
	if r.StatusCode != 200 && !(from > 0 && r.StatusCode == 206) {
		r.Body.Close()
		return nil, fmt.Errorf("HTTP %d", r.StatusCode)
	}
	return r, nil
}

func fetch(ctx context.Context, address string, most int64) ([]byte, error) {
	r, e := open(ctx, address, 0)
	if e != nil {
		return nil, e
	}
	defer r.Body.Close()
	data, e := io.ReadAll(io.LimitReader(r.Body, most+1))
	if e == nil && (int64(len(data)) > most || (r.ContentLength >= 0 && int64(len(data)) != r.ContentLength)) {
		e = errors.New("incomplete or oversized answer")
	}
	return data, e
}

func ask(ctx context.Context, base string) (*release, error) {
	type answer struct {
		data []byte
		e    error
	}
	got := make(chan answer, 1)
	go func() {
		d, e := fetch(ctx, base+"/latest/download/"+list+".sig", 1024)
		got <- answer{d, e}
	}()
	data, e := fetch(ctx, base+"/latest/download/"+list, 8<<20)
	sig := <-got
	if e != nil {
		return nil, e
	}
	if sig.e != nil {
		return nil, sig.e
	}
	r, e := read(data, sig.data)
	if e == nil {
		r.from = []string{base}
	}
	return r, e
}

// newest asks GitHub and, at the same time, whether there are other places to ask. The newest signed list wins.
func newest(limit time.Duration) (*release, error) {
	ctx, cancel := context.WithTimeout(context.Background(), limit)
	defer cancel()
	type answer struct {
		r *release
		e error
	}
	hub := make(chan answer, 1)
	go func() { r, e := ask(ctx, github); hub <- answer{r, e} }()
	var best *release
	more, stop := context.WithTimeout(ctx, limit/2)
	data, e := fetch(more, sources, 64<<10)
	stop()
	var places struct {
		Sources []string `json:"sources"`
	}
	if e == nil && json.Unmarshal(data, &places) == nil {
		for i, base := range places.Sources {
			base = strings.TrimRight(base, "/")
			if i > 2 || base == github {
				continue
			}
			if r, e := ask(ctx, base); e == nil && (best == nil || number(r.Version) > number(best.Version)) {
				best = r
			}
		}
	}
	first := <-hub
	if first.r != nil {
		if best == nil || number(first.r.Version) > number(best.Version) {
			best = first.r
		} else if first.r.Version == best.Version {
			best.from = append(best.from, github) // the same list: if the other place breaks off, go on here
		}
	}
	if best == nil {
		return nil, first.e
	}
	return best, nil
}

// load fetches one part into path. What is already there is kept and continued; a line that stands still is dropped and taken up again.
func load(r *release, p part, path string, before, all int64) error {
	f, e := os.OpenFile(path, os.O_CREATE|os.O_RDWR, 0600)
	if e != nil {
		return e
	}
	defer f.Close()
	at, e := f.Seek(0, io.SeekEnd)
	if e != nil {
		return e
	}
	if at > p.Size {
		at = 0
	}
	buf := make([]byte, 1<<20)
	var said time.Time
	for idle := 0; at < p.Size; {
		had := at
		e = func() error {
			ctx, cancel := context.WithCancel(context.Background())
			defer cancel()
			watch := time.AfterFunc(stall, cancel)
			defer watch.Stop()
			base := r.from[idle%len(r.from)]
			in, e := open(ctx, base+"/download/"+r.Version+"/"+p.Name, at)
			if e != nil {
				return e
			}
			defer in.Body.Close()
			if in.StatusCode == 206 {
				if !strings.HasPrefix(in.Header.Get("Content-Range"), fmt.Sprintf("bytes %d-", at)) {
					at = 0
					return errors.New("wrong piece")
				}
			} else {
				at, had = 0, 0
			}
			if in.ContentLength >= 0 && at+in.ContentLength != p.Size {
				return errors.New("wrong size")
			}
			if _, e = f.Seek(at, io.SeekStart); e != nil {
				return e
			}
			for at < p.Size {
				n, e := in.Body.Read(buf[:min(int64(len(buf)), p.Size-at)])
				if n > 0 {
					watch.Reset(stall)
					if _, w := f.Write(buf[:n]); w != nil {
						return fmt.Errorf("disk: %w", w)
					}
					at += int64(n)
					if time.Since(said) > 200*time.Millisecond {
						said = time.Now()
						tell(fmt.Sprintf("GET %d %d %s", before+at, all, r.Version))
					}
				}
				if e != nil && at < p.Size {
					return e
				}
			}
			return nil
		}()
		if e != nil && strings.HasPrefix(e.Error(), "disk: ") {
			return e
		}
		if at > had+4<<20 {
			idle = 0
		} else if at < p.Size {
			if idle++; idle > 4 {
				return fmt.Errorf("download: %w", e)
			}
			time.Sleep(time.Duration(idle) * time.Second)
		}
	}
	if e = f.Truncate(p.Size); e != nil {
		return e
	}
	return f.Sync()
}

var stall = 20 * time.Second

func digest(path string, tick func(int64)) (string, error) {
	f, e := os.Open(path)
	if e != nil {
		return "", e
	}
	defer f.Close()
	h := sha256.New()
	for n := int64(0); ; {
		c, e := io.CopyN(h, f, 16<<20)
		n += c
		if tick != nil {
			tick(n)
		}
		if e == io.EOF {
			return hex.EncodeToString(h.Sum(nil)), nil
		}
		if e != nil {
			return "", e
		}
	}
}

// ---- laying the new version down beside the old one

type place struct{ root string }

func (g place) up(p ...string) string {
	return filepath.Join(append([]string{g.root, ".update"}, p...)...)
}
func (g place) at(p string) string { return filepath.Join(g.root, filepath.FromSlash(p)) }

func (g place) free() int64 {
	var n uint64
	p, _ := syscall.UTF16PtrFromString(g.root)
	if r, _, _ := kernel.NewProc("GetDiskFreeSpaceExW").Call(uintptr(unsafe.Pointer(p)), uintptr(unsafe.Pointer(&n)), 0, 0); r == 0 {
		return 1 << 50 // unknown: let it try
	}
	return int64(n)
}

// missing: the parts to load. A part of which this PC already has every file is left out.
func (g place) missing(r *release) map[int]bool {
	need := map[int]bool{}
	for _, f := range r.Files {
		if i, e := os.Stat(g.at(f.Path)); need[f.Part] || e != nil || i.Size() != f.Size {
			need[f.Part] = true
		}
	}
	for _, f := range r.Files {
		if !need[f.Part] {
			if d, e := digest(g.at(f.Path), func(int64) { tell("VERIFY") }); e != nil || d != f.Sha256 {
				need[f.Part] = true
			}
		}
	}
	return need
}

func (g place) unpack(r *release, need map[int]bool) ([]string, error) {
	if e := os.RemoveAll(g.up("new")); e != nil {
		return nil, e
	}
	var all, done int64
	want := map[string]entry{}
	for _, f := range r.Files {
		if need[f.Part] {
			want[f.Path] = f
			all += f.Size
		}
	}
	var names []string
	buf := make([]byte, 1<<20)
	one := func(in *zip.File, f entry) error {
		to := g.up("new", filepath.FromSlash(f.Path))
		if e := os.MkdirAll(filepath.Dir(to), 0755); e != nil {
			return e
		}
		src, e := in.Open()
		if e != nil {
			return e
		}
		defer src.Close()
		out, e := os.OpenFile(to, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0644)
		if e != nil {
			return e
		}
		defer out.Close()
		h := sha256.New()
		for left, wet := f.Size, int64(0); left > 0; {
			c, e := io.ReadFull(src, buf[:min(left, int64(len(buf)))])
			if e != nil {
				return e
			}
			h.Write(buf[:c])
			if _, e = out.Write(buf[:c]); e != nil {
				return e
			}
			left -= int64(c)
			done += int64(c)
			if wet += int64(c); wet >= 32<<20 { // to the disk bit by bit, so that the splash keeps moving
				wet = 0
				if e = out.Sync(); e != nil {
					return e
				}
				tell(fmt.Sprintf("UNPACK %d %d", done, max(all, 1)))
			}
		}
		if hex.EncodeToString(h.Sum(nil)) != f.Sha256 {
			return fmt.Errorf("%s is damaged", f.Path)
		}
		return out.Sync()
	}
	for n, p := range r.Parts {
		if !need[n] {
			continue
		}
		z, e := zip.OpenReader(g.up(p.Name))
		if e != nil {
			return nil, e
		}
		for _, in := range z.File {
			name := strings.TrimPrefix(strings.ReplaceAll(in.Name, `\`, "/"), "./")
			if name == "" || strings.HasSuffix(name, "/") {
				continue
			}
			f, ok := want[name]
			if !ok || f.Part != n || !in.Mode().IsRegular() || int64(in.UncompressedSize64) != f.Size {
				z.Close()
				return nil, fmt.Errorf("%q is not in the list", name)
			}
			if e = one(in, f); e != nil {
				z.Close()
				return nil, e
			}
			delete(want, name)
			names = append(names, name)
			tell(fmt.Sprintf("UNPACK %d %d", done, max(all, 1)))
		}
		z.Close()
	}
	if len(want) > 0 {
		return nil, fmt.Errorf("%d files are missing in the download", len(want))
	}
	return names, nil
}

// An updater that does not know its own new number would load the same version forever (that happened in v0.22.0).
func (g place) knows(tag string) error {
	c := exec.Command(g.up("new", "StayLit", "Binaries", "Win64", "Tools", "StayUpdate.exe"), "-version")
	c.Dir = g.up()
	out, e := c.Output()
	if e != nil || strings.TrimSpace(string(out)) != tag {
		return fmt.Errorf("the new updater says %q instead of %s", strings.TrimSpace(string(out)), tag)
	}
	return nil
}

// ---- changing places

type move struct {
	Path string `json:"path"`
	Had  bool   `json:"had"`  // an older one lies there
	Gone bool   `json:"gone"` // the new version has no such file
}
type journal struct {
	Version string `json:"version"`
	Back    bool   `json:"back"`
	Moves   []move `json:"moves"`
}

func exists(p string) bool { _, e := os.Lstat(p); return e == nil }

var patience = 250 * time.Millisecond

// rename replaces what is there and reaches the disk before it returns. A virus scanner may hold a file for a moment.
func rename(from, to string) error {
	a, e := syscall.UTF16PtrFromString(from)
	if e != nil {
		return e
	}
	b, e := syscall.UTF16PtrFromString(to)
	if e != nil {
		return e
	}
	for attempt := 0; ; attempt++ {
		r, _, err := kernel.NewProc("MoveFileExW").Call(uintptr(unsafe.Pointer(a)), uintptr(unsafe.Pointer(b)), 1|8)
		if r != 0 {
			return nil
		}
		if attempt > 12 {
			return fmt.Errorf("%s: %w", filepath.Base(to), err)
		}
		time.Sleep(patience)
	}
}

var step = func(string) {} // tests cut the power here

func shift(from, to string) error {
	step(to)
	if e := os.MkdirAll(filepath.Dir(to), 0755); e != nil {
		return e
	}
	return rename(from, to)
}

func save(path string, data []byte) error {
	f, e := os.OpenFile(path+".new", os.O_CREATE|os.O_TRUNC|os.O_WRONLY, 0600)
	if e != nil {
		return e
	}
	_, e = f.Write(data)
	if e == nil {
		e = f.Sync()
	}
	if c := f.Close(); e == nil {
		e = c
	}
	if e != nil {
		return e
	}
	return rename(path+".new", path)
}

func (g place) write(j *journal) error {
	b, e := json.Marshal(j)
	if e != nil {
		return e
	}
	return save(g.up("journal.json"), b)
}

func launcher(p string) bool { return strings.EqualFold(p, "StayLit.exe") }

// plan writes the list of what changes places. Nothing outside .update has changed until then. keep: files that stay as they are.
func (g place) plan(tag string, names []string, keep map[string]bool) error {
	if e := os.RemoveAll(g.up("old")); e != nil {
		return e
	}
	j := journal{Version: tag}
	now := map[string]bool{}
	// The launcher goes first: from then on a start after a power cut finds the program that can finish this.
	// Its old self is copied, not moved, so that there is never a moment without one.
	for _, first := range []bool{true, false} {
		for _, n := range names {
			if launcher(n) == first {
				now[strings.ToLower(n)] = true
				j.Moves = append(j.Moves, move{Path: n, Had: exists(g.at(n))})
			}
		}
	}
	for _, top := range []string{"Engine", "StayLit/Binaries", "StayLit/Content"} {
		e := filepath.WalkDir(g.at(top), func(p string, d os.DirEntry, e error) error {
			if e != nil {
				if os.IsNotExist(e) {
					return nil
				}
				return e
			}
			rel, e := filepath.Rel(g.root, p)
			if e != nil || d.IsDir() {
				return e
			}
			if rel = filepath.ToSlash(rel); !now[strings.ToLower(rel)] && !keep[strings.ToLower(rel)] {
				j.Moves = append(j.Moves, move{Path: rel, Had: true, Gone: true})
			}
			return nil
		})
		if e != nil {
			return e
		}
	}
	if old := g.at("StayLit.exe"); exists(old) {
		b, e := os.ReadFile(old)
		if e == nil {
			e = os.MkdirAll(g.up("old"), 0755)
		}
		if e == nil {
			e = save(g.up("old", "StayLit.exe"), b)
		}
		if e != nil {
			return e
		}
	}
	return g.write(&j)
}

// finish does what the list says, as often as it takes: whatever is done already is skipped. If it cannot be done, everything goes back.
func (g place) finish() error {
	b, e := os.ReadFile(g.up("journal.json"))
	if os.IsNotExist(e) {
		return nil
	}
	if e != nil {
		return e
	}
	var j journal
	if e = json.Unmarshal(b, &j); e != nil {
		return e
	}
	for _, m := range j.Moves {
		if !inside(m.Path) {
			return fmt.Errorf("bad line in the journal: %q", m.Path)
		}
	}
	if !j.Back {
		if e = g.forward(&j); e == nil {
			os.Remove(g.up("tries.json"))
			os.Remove(g.up("note.txt"))
			return os.Remove(g.up("journal.json"))
		}
		j.Back = true
		if w := g.write(&j); w != nil {
			return fmt.Errorf("%v; %w", e, w)
		}
	} else {
		e = errors.New("undone after it was cut off")
	}
	if w := g.backward(&j); w != nil {
		return fmt.Errorf("%v; undoing it: %w", e, w)
	}
	os.Remove(g.up("journal.json"))
	return e
}

func (g place) forward(j *journal) error {
	for _, m := range j.Moves {
		from, to, old := g.up("new", filepath.FromSlash(m.Path)), g.at(m.Path), g.up("old", filepath.FromSlash(m.Path))
		if m.Gone {
			if exists(to) {
				if e := shift(to, old); e != nil {
					return e
				}
			}
			continue
		}
		if !exists(from) {
			if !exists(to) {
				return fmt.Errorf("%s is missing", m.Path)
			}
			continue
		}
		if m.Had && !launcher(m.Path) && exists(to) {
			if e := shift(to, old); e != nil {
				return e
			}
		}
		if e := shift(from, to); e != nil {
			return e
		}
	}
	return nil
}

func (g place) backward(j *journal) error {
	var first error
	for i := len(j.Moves) - 1; i >= 0; i-- {
		m := j.Moves[i]
		from, to, old := g.up("new", filepath.FromSlash(m.Path)), g.at(m.Path), g.up("old", filepath.FromSlash(m.Path))
		var e error
		if exists(old) {
			e = shift(old, to) // replaces the new one
		} else if !m.Had && exists(to) {
			e = shift(to, from)
		}
		if first == nil {
			first = e
		}
	}
	return first
}

// tidy removes what an update leaves behind. A half download stays: it is continued next time.
func (g place) tidy(all bool) {
	if exists(g.up("journal.json")) {
		return
	}
	os.RemoveAll(g.up("new"))
	for attempt := 0; attempt < 20 && os.RemoveAll(g.up("old")) != nil; attempt++ {
		time.Sleep(500 * time.Millisecond)
	}
	if all {
		for _, pattern := range []string{"*.zip", "*.part"} {
			found, _ := filepath.Glob(g.up(pattern))
			for _, f := range found {
				os.Remove(f)
			}
		}
	}
}

// ---- who is running

var kernel = syscall.NewLazyDLL("kernel32.dll")

func image(pid uint32) string {
	h, e := syscall.OpenProcess(0x1000, false, pid)
	if e != nil {
		return ""
	}
	defer syscall.CloseHandle(h)
	var b [2048]uint16
	n := uint32(len(b))
	if r, _, _ := kernel.NewProc("QueryFullProcessImageNameW").Call(uintptr(h), 0, uintptr(unsafe.Pointer(&b[0])), uintptr(unsafe.Pointer(&n))); r == 0 {
		return ""
	}
	return syscall.UTF16ToString(b[:n])
}

// running: a game from this folder, or (starter) its launcher. Helpers in Tools do not count, their files can be renamed while they run.
func (g place) running(starter bool) bool {
	s, e := syscall.CreateToolhelp32Snapshot(syscall.TH32CS_SNAPPROCESS, 0)
	if e != nil {
		return false
	}
	defer syscall.CloseHandle(s)
	var p syscall.ProcessEntry32
	p.Size = uint32(unsafe.Sizeof(p))
	for e = syscall.Process32First(s, &p); e == nil; e = syscall.Process32Next(s, &p) {
		if !strings.EqualFold(syscall.UTF16ToString(p.ExeFile[:]), "StayLit.exe") {
			continue
		}
		at := image(p.ProcessID)
		if strings.EqualFold(at, g.at("StayLit/Binaries/Win64/StayLit.exe")) || (starter && strings.EqualFold(at, g.at("StayLit.exe"))) {
			return true
		}
	}
	return false
}

func (g place) quiet(starter bool, limit time.Duration) bool {
	for end := time.Now().Add(limit); g.running(starter); time.Sleep(150 * time.Millisecond) {
		if time.Now().After(end) {
			return false
		}
	}
	return true
}

// ---- the whole way

type tries struct {
	Version string `json:"version"`
	Count   int    `json:"count"`
}

func (g place) tried(tag string) int {
	var t tries
	b, _ := os.ReadFile(g.up("tries.json"))
	if json.Unmarshal(b, &t) != nil || t.Version != tag {
		return 0
	}
	return t.Count
}

func (g place) lock() (func(), error) {
	if e := os.MkdirAll(g.up(), 0755); e != nil {
		return nil, e
	}
	p, _ := syscall.UTF16PtrFromString(g.up("lock"))
	h, e := syscall.CreateFile(p, syscall.GENERIC_WRITE, 0, nil, syscall.OPEN_ALWAYS, 0, 0)
	if e != nil {
		return nil, fmt.Errorf("another update is running: %w", e)
	}
	return func() { syscall.CloseHandle(h) }, nil
}

func (p part) half() string { return p.Name + "." + p.Sha256[:12] + ".part" }

// prepare leaves the new version complete in .update\new, or says why not. Counted as a try: everything after a complete download.
func (g place) prepare(limit time.Duration, asked bool) (*release, []string, map[string]bool, error) {
	if exists(g.up("journal.json")) {
		return nil, nil, nil, errors.New("an update was cut off: the next start finishes it")
	}
	r, e := newest(limit)
	if e != nil {
		return nil, nil, nil, fmt.Errorf("release check: %w", e)
	}
	if number(r.Version) <= number(version) {
		return nil, nil, nil, errNone
	}
	count := g.tried(r.Version)
	if !asked && count >= 2 {
		return r, nil, nil, errNone // the line in the menu stands, UPDATE GAME tries again
	}
	tell(fmt.Sprintf("GET 0 1 %s", r.Version))
	if !asked && !g.quiet(false, 5*time.Second) {
		return r, nil, nil, errBusy
	}
	need, size, room := g.missing(r), int64(0), int64(300<<20)
	wanted := map[string]bool{}
	for n, p := range r.Parts {
		if need[n] {
			size += p.Size
			room += p.Size
			for _, name := range []string{p.Name, p.half()} {
				wanted[strings.ToLower(name)] = true
				if i, e := os.Stat(g.up(name)); e == nil {
					room -= i.Size()
				}
			}
		}
	}
	for _, pattern := range []string{"*.zip", "*.part"} { // half downloads of an older release
		found, _ := filepath.Glob(g.up(pattern))
		for _, f := range found {
			if !wanted[strings.ToLower(filepath.Base(f))] {
				os.Remove(f)
			}
		}
	}
	keep := map[string]bool{}
	for _, f := range r.Files {
		if need[f.Part] {
			room += f.Size
		} else {
			keep[strings.ToLower(f.Path)] = true
		}
	}
	if g.free() < room {
		return r, nil, nil, fmt.Errorf("space: %s needs %.1f GB free on drive %s", r.Version, float64(room)/1e9+.05, filepath.VolumeName(g.root))
	}
	var before int64
	for n, p := range r.Parts {
		if need[n] {
			if i, e := os.Stat(g.up(p.Name)); e != nil || i.Size() != p.Size {
				if e := load(r, p, g.up(p.half()), before, size); e != nil {
					return r, nil, nil, e
				}
				if e := rename(g.up(p.half()), g.up(p.Name)); e != nil {
					return r, nil, nil, e
				}
			}
			before += p.Size
		}
	}
	b, _ := json.Marshal(tries{r.Version, count + 1})
	if e := save(g.up("tries.json"), b); e != nil {
		return r, nil, nil, e
	}
	for n, p := range r.Parts {
		if need[n] {
			tell("VERIFY")
			if d, e := digest(g.up(p.Name), func(int64) { tell("VERIFY") }); e != nil || d != p.Sha256 {
				os.Remove(g.up(p.Name))
				return r, nil, nil, fmt.Errorf("apply: %s is not what was signed (%v)", p.Name, e)
			}
		}
	}
	names, e := g.unpack(r, need)
	if e == nil && holdsUpdater(names) {
		e = g.knows(r.Version)
	}
	if e != nil {
		return r, nil, nil, fmt.Errorf("apply: %w", e)
	}
	return r, names, keep, nil
}

func holdsUpdater(names []string) bool {
	for _, n := range names {
		if strings.EqualFold(n, "StayLit/Binaries/Win64/Tools/StayUpdate.exe") {
			return true
		}
	}
	return false
}

// waiting shows the game's own splash while the files change places. It is a copy, because a program that runs cannot be replaced.
func (g place) waiting() func() {
	data, e := os.ReadFile(g.at("StayLit.exe"))
	path := g.up("StayLitInstalling.exe")
	if e != nil || os.WriteFile(path, data, 0700) != nil {
		return func() {}
	}
	splash := exec.Command(path, fmt.Sprintf("-LitInstalling=%d", os.Getpid()))
	splash.Dir = g.up()
	if splash.Start() != nil {
		return func() {}
	}
	return func() {
		splash.Process.Kill()
		splash.Wait()
	}
}

func (g place) start(args []string) error {
	game := exec.Command(g.at("StayLit.exe"), append(args, "-LitUpdated")...) // the launcher does not ask again
	game.Dir = g.root
	e := game.Start()
	if e == nil {
		time.Sleep(700 * time.Millisecond) // its splash comes up under ours
	}
	return e
}

// apply: from "SWAP" on the launcher is gone, so whatever happens here ends with a game that starts.
func (g place) apply(r *release, names []string, keep map[string]bool, args []string) error {
	done := g.waiting()
	defer done()
	tell("SWAP") // the launcher leaves, a running game quits
	e := errBusy
	if g.quiet(true, 30*time.Second) {
		if e = g.plan(r.Version, names, keep); e == nil {
			e = g.finish()
		}
	}
	if e != nil {
		e = fmt.Errorf("apply: %w", e)
	} else {
		g.registry(r.Version)
	}
	if s := g.start(args); e == nil {
		e = s
	}
	return e
}

// The entry under Installed apps, if Windows has one for this folder.
func (g place) registry(tag string) {
	const key = `HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\StayLitPine`
	reg := func(args ...string) *exec.Cmd {
		c := exec.Command(filepath.Join(os.Getenv("SystemRoot"), "System32", "reg.exe"), args...)
		c.SysProcAttr = &syscall.SysProcAttr{HideWindow: true, CreationFlags: 0x08000000}
		return c
	}
	if out, e := reg("query", key, "/v", "InstallLocation").Output(); e == nil && strings.Contains(strings.ToLower(string(out)), strings.ToLower(g.root)) {
		reg("add", key, "/v", "DisplayVersion", "/d", tag[1:], "/f").Run()
	}
}

// remember: one line for the menu, the whole story for update.log. No net is nothing to speak of.
func (g place) remember(tag string, e error) {
	words := e.Error()
	if f, w := os.OpenFile(g.up("update.log"), os.O_CREATE|os.O_APPEND|os.O_WRONLY, 0600); w == nil {
		fmt.Fprintf(f, "%s %s -> %s: %s\r\n", time.Now().Format(time.RFC3339), version, tag, words)
		f.Close()
	}
	if s, ok := strings.CutPrefix(words, "space: "); ok {
		os.WriteFile(g.up("note.txt"), []byte("Update "+s+"."), 0600)
	} else if strings.HasPrefix(words, "apply: ") {
		words = "The update to " + tag + " did not work. Select UPDATE GAME to try again."
		if tag == version {
			words = "The last update did not work. Select UPDATE GAME to try again."
		}
		os.WriteFile(g.up("note.txt"), []byte(words), 0600)
	}
}

func launch(pid uint32, g place, args []string) {
	unlock, e := g.lock()
	if e != nil {
		tell("NONE")
		return
	}
	defer unlock()
	tell("CHECK")
	if exists(g.up("journal.json")) { // the power went while files changed places: first make the game whole, one way or the other
		done := g.waiting()
		tell("SWAP")
		g.quiet(true, 30*time.Second)
		if e = g.finish(); e != nil {
			g.remember(version, fmt.Errorf("apply: %w", e))
		}
		g.start(args)
		done()
		g.tidy(e == nil)
		return
	}
	r, names, keep, e := g.prepare(3800*time.Millisecond, false)
	if e == nil {
		if h, o := syscall.OpenProcess(0x100000, false, pid); o == nil { // no launcher any more: somebody ended it all
			syscall.CloseHandle(h)
			if e = g.apply(r, names, keep, args); e != nil {
				g.remember(r.Version, e)
			}
		}
		g.tidy(e == nil)
		return
	}
	g.tidy(false)
	switch {
	case errors.Is(e, errNone):
		if r == nil { // this is the newest: an old line has nothing to say any more
			os.Remove(g.up("note.txt"))
			os.Remove(g.up("tries.json"))
			g.tidy(true)
		}
		tell("NONE")
	case errors.Is(e, errBusy):
		tell("BUSY")
	default:
		tag := "?"
		if r != nil {
			tag = r.Version
		}
		g.remember(tag, e)
		tell("FAIL")
	}
}

// press: UPDATE GAME in a running game. The folder is the one that game runs from.
func press(pid uint32) error {
	at := image(pid)
	if !strings.EqualFold(filepath.Base(at), "StayLit.exe") || !strings.EqualFold(filepath.Base(filepath.Dir(at)), "Win64") {
		return errors.New("no game")
	}
	g := place{filepath.Clean(filepath.Join(filepath.Dir(at), "..", "..", ".."))}
	if !exists(g.at("StayLit.exe")) {
		return errors.New("no launcher")
	}
	unlock, e := g.lock()
	if e != nil {
		return e
	}
	defer unlock()
	r, names, keep, e := g.prepare(25*time.Second, true)
	if errors.Is(e, errNone) {
		status("Up to date   /   " + version)
		return nil
	}
	if e == nil {
		if e = g.apply(r, names, keep, nil); e != nil {
			g.remember(r.Version, e)
		}
	} else if r != nil {
		g.remember(r.Version, e)
	}
	g.tidy(e == nil)
	return e
}

// adopt: the installer has laid everything down in .update\new. This way it cannot leave half a game either.
func adopt(g place) error {
	unlock, e := g.lock()
	if e != nil {
		return e
	}
	defer unlock()
	if !g.quiet(true, 30*time.Second) {
		return errBusy
	}
	os.Remove(g.up("journal.json")) // the installer has run -finish before, if there was anything to finish
	var names []string
	top := g.up("new")
	e = filepath.WalkDir(top, func(p string, d os.DirEntry, e error) error {
		if e != nil || d.IsDir() {
			return e
		}
		rel, e := filepath.Rel(top, p)
		if e != nil {
			return e
		}
		if rel = filepath.ToSlash(rel); !inside(rel) {
			return fmt.Errorf("%q does not belong here", rel)
		}
		f, e := os.OpenFile(p, os.O_RDWR, 0)
		if e != nil {
			return e
		}
		defer f.Close()
		names = append(names, rel)
		return f.Sync()
	})
	if e != nil {
		return e
	}
	if !holdsUpdater(names) {
		return errors.New("nothing to put in")
	}
	if e = g.plan(version, names, nil); e == nil {
		e = g.finish()
	}
	g.tidy(e == nil)
	return e
}

func main() {
	if version == "" {
		version = current
	}
	a := os.Args
	if len(a) < 2 {
		return
	}
	pid := func(s string) uint32 { n, _ := strconv.ParseUint(s, 10, 32); return uint32(n) }
	switch {
	case a[1] == "-version":
		fmt.Println(version)
	case a[1] == "-launch" && len(a) >= 4:
		tell = func(s string) { fmt.Println(s) }
		launch(pid(a[2]), place{filepath.Clean(a[3])}, a[4:])
	case (a[1] == "-finish" || a[1] == "-adopt") && len(a) == 3:
		g := place{filepath.Clean(a[2])}
		var e error
		if a[1] == "-adopt" {
			e = adopt(g)
		} else if unlock, l := g.lock(); l == nil {
			if e = g.finish(); e != nil {
				e = fmt.Errorf("apply: %w", e)
			}
			unlock()
		}
		if e != nil {
			g.remember(version, e)
			os.Exit(1)
		}
	case len(a) == 2 && pid(a[1]) > 0:
		tell = menuWords
		if e := press(pid(a[1])); e != nil {
			os.WriteFile("update.log", []byte(time.Now().Format(time.RFC3339)+" "+e.Error()), 0600)
			if s, ok := strings.CutPrefix(e.Error(), "space: "); ok {
				status("Update " + s + ".")
			} else {
				status("Update failed. Try again.")
			}
		}
	}
}
