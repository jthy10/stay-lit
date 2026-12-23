// Stay Lit private two-player relay. Endpoints are fixed to this game's loopback ports.
package main

import (
	"bytes"
	"context"
	"crypto/rand"
	"crypto/subtle"
	"encoding/hex"
	"encoding/json"
	"errors"
	"flag"
	"fmt"
	"github.com/gorilla/websocket"
	"net"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"regexp"
	"strings"
	"sync/atomic"
	"syscall"
	"time"
)

const host = "127.0.0.1:8787"
const game = "127.0.0.1:7777"
const guest = "127.0.0.1:7788"
const path = "/staylit"

var folder string

func status(s string) { os.WriteFile(filepath.Join(folder, "status.txt"), []byte(s), 0600) }
func main() {
	mode := flag.String("mode", "", "host, public, join or lobby")
	server := flag.String("server", "", "lobby server, for testing")
	dir := flag.String("dir", "", "per-session local folder")
	flag.Parse()
	if *mode == "lobby" {
		lobby(context.Background(), *server)
		return
	}
	folder = *dir
	if folder == "" {
		return
	}
	ctx, cancel := context.WithCancel(context.Background())
	defer cancel()
	parentHandle, openErr := syscall.OpenProcess(0x00100000, false, uint32(os.Getppid()))
	if openErr == nil {
		defer syscall.CloseHandle(parentHandle)
	}
	go func() {
		for ctx.Err() == nil {
			time.Sleep(time.Second)
			if openErr == nil {
				state, _ := syscall.WaitForSingleObject(parentHandle, 0)
				if state == syscall.WAIT_OBJECT_0 {
					cancel()
					return
				}
			}
			if _, err := os.Stat(filepath.Join(folder, "stop")); err == nil {
				cancel()
			}
		}
	}()
	var err error
	switch *mode {
	case "host", "public":
		err = serve(ctx, *mode == "public")
	case "join":
		err = join(ctx)
	default:
		err = errors.New("Unknown mode")
	}
	if err != nil {
		status("Error: " + err.Error())
	}
}
func serve(ctx context.Context, public bool) error {
	var nonce [16]byte
	if _, err := rand.Read(nonce[:]); err != nil {
		return err
	}
	key := hex.EncodeToString(nonce[:])
	listener, err := net.Listen("tcp4", host)
	if err != nil {
		return err
	}
	defer listener.Close()
	up := websocket.Upgrader{HandshakeTimeout: 6 * time.Second, CheckOrigin: func(r *http.Request) bool { return r.Header.Get("Origin") == "" }}
	var used atomic.Bool
	mux := http.NewServeMux()
	mux.HandleFunc(path, func(w http.ResponseWriter, r *http.Request) {
		if subtle.ConstantTimeCompare([]byte(r.Header.Get("Authorization")), []byte("Bearer "+key)) != 1 {
			http.Error(w, "Invite rejected", 403)
			return
		}
		if !used.CompareAndSwap(false, true) {
			http.Error(w, "Room occupied", 409)
			return
		}
		defer used.Store(false)
		ws, err := up.Upgrade(w, r, nil)
		if err != nil {
			return
		}
		dest, _ := net.ResolveUDPAddr("udp4", game)
		conn, err := net.DialUDP("udp4", nil, dest)
		if err != nil {
			ws.Close()
			return
		}
		status("Connected")
		bridge(ctx, ws, conn, false)
		status("Friend disconnected")
	})
	srv := http.Server{Handler: mux, ReadHeaderTimeout: 5 * time.Second, IdleTimeout: 15 * time.Second, MaxHeaderBytes: 8192}
	go func() { <-ctx.Done(); srv.Close() }()
	if public {
		exe, _ := os.Executable()
		log := filepath.Join(folder, "cloud.log")
		cmd := exec.CommandContext(ctx, filepath.Join(filepath.Dir(exe), "cloudflared.exe"), "tunnel", "--no-autoupdate", "--logfile", log, "--url", "http://"+host)
		cmd.SysProcAttr = &syscall.SysProcAttr{HideWindow: true, CreationFlags: 0x08000000}
		if err = cmd.Start(); err != nil {
			return errors.New("Cannot start cloudflared")
		}
		defer cmd.Process.Kill()
		go func() {
			cmd.Wait()
			if ctx.Err() == nil {
				status("Error: tunnel stopped")
				srv.Close()
			}
		}()
		go func() {
			re := regexp.MustCompile("https://[A-Za-z0-9-]+[.]trycloudflare[.]com")
			for n := 0; n < 150 && ctx.Err() == nil; n++ {
				data, _ := os.ReadFile(log)
				if found := re.Find(data); found != nil {
					status(string(found) + "#" + key)
					return
				}
				time.Sleep(500 * time.Millisecond)
			}
			status("Error: tunnel timeout")
		}()
	} else {
		status("ws://" + host + "#" + key)
	}
	err = srv.Serve(listener)
	if err == http.ErrServerClosed {
		return nil
	}
	return err
}
func join(ctx context.Context) error {
	f := filepath.Join(folder, "invite.txt")
	data, err := os.ReadFile(f)
	if err != nil {
		return err
	}
	os.Remove(f)
	u, err := url.Parse(strings.TrimSpace(string(data)))
	if err != nil || u.User != nil || u.Host == "" || u.RawQuery != "" || (u.Path != "" && u.Path != "/") {
		return errors.New("Invalid invite")
	}
	if u.Scheme == "https" {
		u.Scheme = "wss"
	}
	if u.Scheme != "wss" && !(u.Scheme == "ws" && u.Host == host) {
		return errors.New("Secure URL required")
	}
	key, err := hex.DecodeString(u.Fragment)
	if err != nil || len(key) != 16 {
		return errors.New("Invalid room code")
	}
	u.Fragment = ""
	u.RawFragment = ""
	u.Path = path
	dial := websocket.Dialer{HandshakeTimeout: 12 * time.Second, NetDialContext: dialRoom}
	var ws *websocket.Conn
	var response *http.Response
	until := time.Now().Add(50 * time.Second)
	for {
		ws, response, err = dial.DialContext(ctx, u.String(), http.Header{"Authorization": {"Bearer " + hex.EncodeToString(key)}})
		if err == nil {
			break
		}
		msg := "Waiting for Cloudflare"
		if response != nil {
			response.Body.Close()
			msg = fmt.Sprintf("Cloudflare HTTP %d", response.StatusCode)
			if response.StatusCode == 403 || response.StatusCode == 409 {
				return errors.New("Room occupied or invite rejected")
			}
		} else {
			var dns *net.DNSError
			if errors.As(err, &dns) {
				msg = "Waiting for DNS"
			} else {
				msg = fmt.Sprintf("Connecting (%T)", err)
			}
		}
		if time.Now().After(until) {
			return errors.New(msg + " timed out")
		}
		status(msg)
		select {
		case <-ctx.Done():
			return nil
		case <-time.After(2500 * time.Millisecond):
		}
	}
	addr, _ := net.ResolveUDPAddr("udp4", guest)
	conn, err := net.ListenUDP("udp4", addr)
	if err != nil {
		ws.Close()
		return err
	}
	status("Connected")
	bridge(ctx, ws, conn, true)
	status("Disconnected")
	return nil
}
func bridge(parent context.Context, ws *websocket.Conn, conn *net.UDPConn, isClient bool) {
	ctx, cancel := context.WithCancel(parent)
	defer cancel()
	defer ws.Close()
	defer conn.Close()
	var out atomic.Pointer[net.UDPAddr]
	ws.SetReadLimit(4096)
	ws.SetReadDeadline(time.Now().Add(45 * time.Second))
	ws.SetPongHandler(func(string) error { return ws.SetReadDeadline(time.Now().Add(45 * time.Second)) })
	go func() {
		defer cancel()
		for {
			typ, b, err := ws.ReadMessage()
			if err != nil || typ != websocket.BinaryMessage {
				return
			}
			if isClient {
				if a := out.Load(); a != nil {
					_, err = conn.WriteToUDP(b, a)
				}
			} else {
				_, err = conn.Write(b)
			}
			if err != nil {
				return
			}
		}
	}()
	go func() {
		defer cancel()
		buf := make([]byte, 4097)
		for {
			n, a, err := conn.ReadFromUDP(buf)
			if err != nil {
				return
			}
			if n == 0 || n > 4096 || !a.IP.IsLoopback() {
				continue
			}
			if isClient {
				out.CompareAndSwap(nil, a)
				locked := out.Load()
				if !bytes.Equal(a.IP, locked.IP) || a.Port != locked.Port {
					continue
				}
			}
			ws.SetWriteDeadline(time.Now().Add(6 * time.Second))
			if ws.WriteMessage(websocket.BinaryMessage, buf[:n]) != nil {
				return
			}
		}
	}()
	tick := time.NewTicker(12 * time.Second)
	defer tick.Stop()
	for {
		select {
		case <-ctx.Done():
			return
		case <-tick.C:
			if ws.WriteControl(websocket.PingMessage, []byte(fmt.Sprint(time.Now().Unix())), time.Now().Add(4*time.Second)) != nil {
				return
			}
		}
	}
}

// A fresh Quick Tunnel may still have a negative entry in the Windows DNS cache.
// Only ask Cloudflare about the public host. WebSocket TLS still verifies the
// original hostname. The invitation code is never part of a DNS query.
func dialRoom(ctx context.Context, network, address string) (net.Conn, error) {
	d := net.Dialer{}
	conn, err := d.DialContext(ctx, network, address)
	var dns *net.DNSError
	if !errors.As(err, &dns) {
		return conn, err
	}
	name, port, e := net.SplitHostPort(address)
	if e != nil || port != "443" || !regexp.MustCompile("^[a-z0-9-]+[.]trycloudflare[.]com$").MatchString(name) {
		return nil, err
	}
	req, e := http.NewRequestWithContext(ctx, "GET", "https://cloudflare-dns.com/dns-query?name="+url.QueryEscape(name)+"&type=A", nil)
	if e != nil {
		return nil, err
	}
	req.Header.Set("Accept", "application/dns-json")
	res, e := http.DefaultClient.Do(req)
	if e != nil {
		return nil, err
	}
	defer res.Body.Close()
	var a struct {
		Answer []struct {
			Type int
			Data string
		}
	}
	if res.StatusCode != 200 || json.NewDecoder(res.Body).Decode(&a) != nil {
		return nil, err
	}
	for _, item := range a.Answer {
		ip := net.ParseIP(item.Data)
		if item.Type != 1 || ip.To4() == nil || ip.IsPrivate() || !ip.IsGlobalUnicast() {
			continue
		}
		if c, e := d.DialContext(ctx, network, net.JoinHostPort(ip.String(), port)); e == nil {
			return c, nil
		}
	}
	return nil, err
}
