// pack.go: the release ZIP.   pack <game folder> <zip>
// The big package (.ucas) is compressed by the engine already. Doing it again saves one part in a hundred and makes every
// player wait while the splash unpacks it, so it goes in as it is. Everything else is compressed as usual.
package main

import (
	"archive/zip"
	"compress/flate"
	"fmt"
	"io"
	"os"
	"path/filepath"
	"strings"
)

func pack(from, to string) (e error) {
	out, e := os.Create(to)
	if e != nil {
		return e
	}
	defer func() {
		if c := out.Close(); e == nil {
			e = c
		}
	}()
	z := zip.NewWriter(out)
	z.RegisterCompressor(zip.Deflate, func(w io.Writer) (io.WriteCloser, error) { return flate.NewWriter(w, 7) })
	e = filepath.Walk(from, func(at string, i os.FileInfo, e error) error { // in the order of the names, so the same folder gives the same file
		if e != nil || i.IsDir() {
			return e
		}
		if !i.Mode().IsRegular() {
			return fmt.Errorf("%s is not a file", at)
		}
		name, e := filepath.Rel(from, at)
		if e != nil {
			return e
		}
		h, e := zip.FileInfoHeader(i)
		if e != nil {
			return e
		}
		h.Name, h.Method = "./"+filepath.ToSlash(name), zip.Deflate // "./" as in every release before
		if strings.EqualFold(filepath.Ext(at), ".ucas") {
			h.Method = zip.Store
		}
		w, e := z.CreateHeader(h)
		if e != nil {
			return e
		}
		in, e := os.Open(at)
		if e != nil {
			return e
		}
		defer in.Close()
		_, e = io.Copy(w, in)
		return e
	})
	if e != nil {
		return e
	}
	return z.Close()
}

func main() {
	if len(os.Args) != 3 {
		fmt.Println("pack <game folder> <zip>")
		os.Exit(2)
	}
	if e := pack(os.Args[1], os.Args[2]); e != nil {
		fmt.Println(e)
		os.Exit(1)
	}
}
