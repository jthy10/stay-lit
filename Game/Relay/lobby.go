// Public lobbies. The game talks to this program over stdin and stdout, one JSON message per
// line, and this program keeps one encrypted connection to the lobby server. While a match is
// running the same connection carries the game's packets to and from a local port.
package main

import (
	"bufio"
	"context"
	"encoding/json"
	"errors"
	"io"
	"net"
	"net/http"
	"net/url"
	"os"
	"strings"
	"sync"
	"sync/atomic"
	"time"

	"github.com/gorilla/websocket"
)

// Where the current server address is published, so it can change without a game update.
const directory = "https://raw.githubusercontent.com/jthy10/stay-lit/main/server.json"

const largestPacket = 2048

func say(v any) {
	b, _ := json.Marshal(v)
	os.Stdout.Write(append(b, '\n'))
}

func fail(code, why string) { say(map[string]string{"t": "error", "code": code, "msg": why}) }

// address accepts an encrypted server, or a plain one on this same machine for testing.
func address(raw string) (string, error) {
	u, err := url.Parse(strings.TrimSpace(raw))
	if err != nil || u.Host == "" || u.User != nil || u.RawQuery != "" || u.Fragment != "" {
		return "", errors.New("bad server address")
	}
	local := u.Hostname() == "127.0.0.1" || u.Hostname() == "localhost"
	if u.Scheme != "wss" && !(u.Scheme == "ws" && local) {
		return "", errors.New("the server address must be encrypted")
	}
	u.Path = "/play"
	return u.String(), nil
}

func lookup(ctx context.Context) (string, error) {
	ctx, cancel := context.WithTimeout(ctx, 12*time.Second)
	defer cancel()
	req, err := http.NewRequestWithContext(ctx, http.MethodGet, directory, nil)
	if err != nil {
		return "", err
	}
	res, err := http.DefaultClient.Do(req)
	if err != nil {
		return "", err
	}
	defer res.Body.Close()
	var entry struct {
		Server string `json:"server"`
	}
	if res.StatusCode != http.StatusOK || json.NewDecoder(io.LimitReader(res.Body, 4096)).Decode(&entry) != nil || entry.Server == "" {
		return "", errors.New("no server listed")
	}
	return address(entry.Server)
}

func lobby(parent context.Context, server string) {
	ctx, cancel := context.WithCancel(parent)
	defer cancel()
	in := bufio.NewScanner(os.Stdin)
	in.Buffer(make([]byte, 0, 1024), 1024)
	if !in.Scan() {
		return
	}
	hello := append([]byte(nil), in.Bytes()...)
	var err error
	if server == "" {
		server, err = lookup(ctx)
	} else {
		server, err = address(server)
	}
	if err != nil {
		fail("offline", "Multiplayer is not available right now. Try again later.")
		return
	}
	dial := websocket.Dialer{HandshakeTimeout: 12 * time.Second}
	ws, res, err := dial.DialContext(ctx, server, nil)
	if err != nil {
		if res != nil && res.StatusCode == http.StatusTooManyRequests {
			fail("busy", "Too many connections. Wait a minute and try again.")
		} else {
			fail("offline", "The multiplayer server is offline. Try again later.")
		}
		return
	}
	defer ws.Close()
	l := &link{ws: ws}
	defer l.shut()
	if l.write(websocket.TextMessage, hello) != nil {
		fail("offline", "Lost connection to the server.")
		return
	}
	go func() { // the game closing its end, or closing altogether, ends this program
		defer cancel()
		for in.Scan() {
			if b := in.Bytes(); len(b) > 0 && l.write(websocket.TextMessage, b) != nil {
				return
			}
		}
	}()
	go func() {
		<-ctx.Done()
		ws.WriteControl(websocket.CloseMessage, websocket.FormatCloseMessage(websocket.CloseNormalClosure, ""), time.Now().Add(time.Second))
		ws.Close()
	}()
	go func() {
		for ctx.Err() == nil {
			time.Sleep(12 * time.Second)
			ws.WriteControl(websocket.PingMessage, nil, time.Now().Add(4*time.Second))
		}
	}()
	ws.SetReadLimit(16 << 10)
	alive := func() { ws.SetReadDeadline(time.Now().Add(40 * time.Second)) }
	alive()
	ws.SetPongHandler(func(string) error { alive(); return nil })
	told := false
	for {
		kind, b, err := ws.ReadMessage()
		if err != nil {
			break
		}
		if kind == websocket.BinaryMessage {
			l.deliver(b)
			continue
		}
		var m struct {
			T  string `json:"t"`
			Go bool   `json:"go"`
		}
		if json.Unmarshal(b, &m) != nil {
			break
		}
		if m.T == "error" {
			told = true
		}
		if m.T == "state" {
			if m.Go {
				port, err := l.open()
				if err != nil {
					fail("local", "Could not open a local connection.")
					return
				}
				say(map[string]any{"t": "port", "port": port})
			} else {
				l.shut()
			}
		}
		os.Stdout.Write(append(b, '\n'))
	}
	if ctx.Err() == nil && !told {
		fail("lost", "Lost connection to the server.")
	}
}

type link struct {
	ws      *websocket.Conn
	writing sync.Mutex
	mu      sync.Mutex
	conn    *net.UDPConn
	game    atomic.Pointer[net.UDPAddr]
}

func (l *link) write(kind int, b []byte) error {
	l.writing.Lock()
	defer l.writing.Unlock()
	l.ws.SetWriteDeadline(time.Now().Add(6 * time.Second))
	return l.ws.WriteMessage(kind, b)
}

// open gives the game a local port that leads to the match. Only the first program to use it
// is served, and only from this machine.
func (l *link) open() (int, error) {
	l.mu.Lock()
	defer l.mu.Unlock()
	if l.conn == nil {
		conn, err := net.ListenUDP("udp4", &net.UDPAddr{IP: net.IPv4(127, 0, 0, 1)})
		if err != nil {
			return 0, err
		}
		conn.SetReadBuffer(256 << 10)
		conn.SetWriteBuffer(512 << 10)
		l.conn = conn
		l.game.Store(nil)
		go l.collect(conn)
	}
	return l.conn.LocalAddr().(*net.UDPAddr).Port, nil
}

func (l *link) shut() {
	l.mu.Lock()
	defer l.mu.Unlock()
	if l.conn != nil {
		l.conn.Close()
		l.conn = nil
	}
}

func (l *link) collect(conn *net.UDPConn) {
	buf := make([]byte, largestPacket+1)
	for {
		n, from, err := conn.ReadFromUDP(buf)
		if errors.Is(err, net.ErrClosed) {
			return
		}
		if err != nil { // Windows reports an unreachable game here; it may come back
			time.Sleep(5 * time.Millisecond)
			continue
		}
		if n == 0 || n > largestPacket {
			continue
		}
		l.game.CompareAndSwap(nil, from)
		if at := l.game.Load(); at.Port != from.Port || !at.IP.Equal(from.IP) {
			continue
		}
		if l.write(websocket.BinaryMessage, buf[:n]) != nil {
			return
		}
	}
}

func (l *link) deliver(b []byte) {
	l.mu.Lock()
	conn := l.conn
	l.mu.Unlock()
	if at := l.game.Load(); conn != nil && at != nil {
		conn.WriteToUDP(b, at)
	}
}
