package main

import (
	"bytes"
	"crypto"
	"crypto/rsa"
	"crypto/sha256"
	"encoding/base64"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"math/big"
	"net/http"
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

const current = "v0.31.0"
const public = "pJQBihnidvLt8Rl95itVIpijGNAuWKPG1kubNIrMtLFXa3LpO/p2Vr3lUh15wvRRqd3JLHhEVEyxR5kVlt3slLHsWe6S02NuZZjsVV6tTfTacAWiLGjfh3fWmQ2RXqgfzYOg18/SnQHRvPPkFVepXausDw1k6BYKivT/YIPd8e6A81vuaq1VQN9QHRMXWoHV85CgoajsO1IE7PradhSj8WrCpoeD4duaN8iMzB8eh/CHUujAvx8JaJk3+eeVOkDCR8aULTXoNDGPJCPJl2OweY8BPdP+UDW4gqBK7OgJZdnU8SDgvWw3ewEY91lRsOgifUALIPGbp0KzM1gD6t07a6khi23oz7yoffwazM+1+reEi3Q4VqDtnESoXEsEdOyvRj7mL127u89lwXP/fsDdl6qvj991aRin03P/91006lMCF8cW5n5xK1RDkEUFQebIZosVQkRVJYXJxg9chbNUBhXETGr/w2GjONVNc+AW2wooPyeSdnJEzx0pShKHTroF"
const file = "Stay-Lit-Pine-Setup.exe"

var client = &http.Client{Timeout: 20 * time.Minute, CheckRedirect: func(req *http.Request, via []*http.Request) error {
	h := req.URL.Hostname()
	if len(via) > 5 || req.URL.Scheme != "https" || !(h == "github.com" || strings.HasSuffix(h, ".githubusercontent.com")) {
		return fmt.Errorf("invalid redirect")
	}
	return nil
}}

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
func retry(action string, work func() error) error {
	var err error
	for attempt := 1; attempt <= 4; attempt++ {
		if attempt > 1 {
			status(fmt.Sprintf("Retrying %s (%d/4)", action, attempt))
			time.Sleep(time.Duration(1<<(attempt-2)) * time.Second)
		}
		if err = work(); err == nil {
			return nil
		}
	}
	return fmt.Errorf("%s: %w", action, err)
}
func fetch(url string, max int64) ([]byte, error) {
	var data []byte
	err := retry("release check", func() error {
		r, err := get(url)
		if err != nil {
			return err
		}
		defer r.Body.Close()
		data, err = io.ReadAll(io.LimitReader(r.Body, max+1))
		if err == nil && (int64(len(data)) > max || (r.ContentLength >= 0 && int64(len(data)) != r.ContentLength)) {
			err = fmt.Errorf("incomplete or oversized response")
		}
		return err
	})
	return data, err
}
func version(tag string) int64 {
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
func get(url string) (*http.Response, error) {
	r, e := client.Get(url)
	if e != nil {
		return nil, e
	}
	if r.StatusCode != 200 {
		r.Body.Close()
		return nil, fmt.Errorf("HTTP %d", r.StatusCode)
	}
	return r, nil
}
func verify(tag string, digest []byte, sig []byte) bool {
	b, e := base64.StdEncoding.DecodeString(public)
	if e != nil {
		return false
	}
	key := rsa.PublicKey{N: new(big.Int).SetBytes(b), E: 65537}
	msg := sha256.Sum256([]byte(tag + " " + hex.EncodeToString(digest) + " " + file))
	return rsa.VerifyPKCS1v15(&key, crypto.SHA256, msg[:], sig) == nil
}
func download(url, path, tag string) error {
	status("Downloading " + tag)
	r, e := get(url)
	if e != nil {
		return e
	}
	defer r.Body.Close()
	if r.ContentLength < 1 || r.ContentLength > 2<<30 {
		return fmt.Errorf("invalid installer size")
	}
	f, e := os.OpenFile(path, os.O_CREATE|os.O_TRUNC|os.O_WRONLY, 0600)
	if e != nil {
		return e
	}
	var n int64
	for n < r.ContentLength {
		count, err := io.CopyN(f, r.Body, min(4<<20, r.ContentLength-n))
		n += count
		if err != nil {
			f.Close()
			return err
		}
		status(fmt.Sprintf("Downloading %s    %d%%", tag, n*100/r.ContentLength))
	}
	return f.Close()
}
// waiting shows the game's own splash while the installer replaces its files. It runs from the temporary
// folder, because a program that runs cannot be replaced. Without it the update goes on unseen, as before.
func waiting(dir, tmp string) func() {
	data, e := os.ReadFile(filepath.Join(dir, "StayLit.exe"))
	if e != nil || !bytes.Contains(data, []byte("L\x00i\x00t\x00I\x00n\x00s\x00t\x00a\x00l\x00l\x00i\x00n\x00g\x00")) {
		return func() {}
	}
	path := filepath.Join(tmp, "StayLitInstalling.exe")
	if os.WriteFile(path, data, 0700) != nil {
		return func() {}
	}
	splash := exec.Command(path, fmt.Sprintf("-LitInstalling=%d", os.Getpid()))
	splash.Dir = tmp
	if splash.Start() != nil {
		return func() {}
	}
	return func() {
		splash.Process.Kill()
		splash.Wait()
	}
}
func update(pid int) error {
	data, e := fetch("https://api.github.com/repos/jthy10/stay-lit/releases/latest", 2<<20)
	if e != nil {
		return e
	}
	var rel struct {
		Tag_name          string
		Draft, Prerelease bool
	}
	e = json.Unmarshal(data, &rel)
	tag := rel.Tag_name
	if e != nil || version(tag) < 0 || rel.Draft || rel.Prerelease {
		return fmt.Errorf("invalid release")
	}
	if version(tag) <= version(current) {
		status("Up to date   /   " + current)
		return nil
	}
	prefix := "https://github.com/jthy10/stay-lit/releases/download/" + tag + "/"
	sig, e := fetch(prefix+file+".sig", 1024)
	if e != nil || len(sig) != 384 {
		return fmt.Errorf("signature unavailable: %v", e)
	}
	tmp, e := os.MkdirTemp("", "StayLit-")
	if e != nil {
		return e
	}
	defer os.RemoveAll(tmp)
	path := filepath.Join(tmp, file)
	e = retry("download", func() error { return download(prefix+file, path, tag) })
	if e != nil {
		return e
	}
	f, e := os.Open(path)
	if e != nil {
		return e
	}
	hash := sha256.New()
	_, e = io.Copy(hash, f)
	f.Close()
	if e != nil {
		return e
	}
	if !verify(tag, hash.Sum(nil), sig) {
		return fmt.Errorf("signature mismatch")
	}
	proc, e := syscall.OpenProcess(0x100000, false, uint32(pid))
	if e != nil {
		return e
	}
	defer syscall.CloseHandle(proc)
	status("Installing update")
	result, e := syscall.WaitForSingleObject(proc, 30000)
	if e != nil || result != 0 {
		return fmt.Errorf("game still running")
	}
	time.Sleep(time.Second * 2)
	dir := filepath.Join(os.Getenv("LOCALAPPDATA"), "Programs", "StayLitPine")
	done := waiting(dir, tmp)
	defer done()
	setup := exec.Command(path, "/S")
	setup.Dir = tmp
	if e = setup.Run(); e != nil {
		return e
	}
	// StayLit.exe in the root is the launcher: it shows its splash at once. Ours stays until that one is up.
	game := exec.Command(filepath.Join(dir, "StayLit.exe"), "-LitUpdated")
	game.Dir = dir
	if e = game.Start(); e == nil {
		time.Sleep(700 * time.Millisecond)
	}
	return e
}
func main() {
	if len(os.Args) != 2 {
		return
	}
	pid, e := strconv.Atoi(os.Args[1])
	if e != nil || pid < 1 {
		return
	}
	if e = update(pid); e != nil {
		old, _ := os.ReadFile("status.txt")
		os.WriteFile("update.log", []byte(time.Now().Format(time.RFC3339)+" "+e.Error()), 0600)
		status("Update failed after retries. Try again.")
		if string(old) == "Installing update" {
			message, _ := syscall.UTF16PtrFromString("Could not install STAY LIT. Download the installer from github.com/jthy10/stay-lit/releases.")
			syscall.NewLazyDLL("user32.dll").NewProc("MessageBoxW").Call(0, uintptr(unsafe.Pointer(message)), 0, 16)
		}
	}
}
