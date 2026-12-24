package main

import (
	"crypto/sha256"
	"io"
	"net/http"
	"net/http/httptest"
	"os"
	"path/filepath"
	"sync/atomic"
	"testing"
)

func TestRelease(t *testing.T) {
	path := os.Getenv("STAYLIT_RELEASE_INSTALLER")
	if path == "" {
		path = "../../BlackwoodCinema/" + file
	}
	f, e := os.Open(path)
	if e != nil {
		t.Fatal(e)
	}
	defer f.Close()
	h := sha256.New()
	if _, e = io.Copy(h, f); e != nil {
		t.Fatal(e)
	}
	digest := h.Sum(nil)
	sig, e := os.ReadFile(path + ".sig")
	if e != nil {
		t.Fatal(e)
	}
	if !verify(current, digest, sig) {
		t.Fatal("invalid installer")
	}
	if verify("v0.15.0", digest, sig) {
		t.Fatal("replay")
	}
	digest[2] ^= 1
	if verify(current, digest, sig) {
		t.Fatal("tamper")
	}
	if version("v0.20.1") <= version(current) || version("v0.6.0") >= version(current) || version("v0.8.0-beta") != -1 {
		t.Fatal("version")
	}
}

func TestDownloadRetry(t *testing.T) {
	t.Chdir(t.TempDir())
	var requests atomic.Int32
	server := httptest.NewServer(http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Content-Length", "8")
		if requests.Add(1) == 1 {
			_, _ = io.WriteString(w, "bad")
			return
		}
		_, _ = io.WriteString(w, "complete")
	}))
	defer server.Close()
	path := filepath.Join(t.TempDir(), file)
	if err := retry("download", func() error { return download(server.URL, path, current) }); err != nil {
		t.Fatal(err)
	}
	data, err := os.ReadFile(path)
	if err != nil || string(data) != "complete" || requests.Load() != 2 {
		t.Fatalf("retry failed: %q, %v, attempts %d", data, err, requests.Load())
	}
}
