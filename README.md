# 4x4 Evo server

Everything you need to host a Dreamcast *4x4 Evolution* server on Linux. There are two
programs:

- `ircd/`: the lobby and chat, TCP 6667. ircd-hybrid 8.2.7 modified for the game.
- `udp-server/`: UDP 1234. Tells the game its own address and the number of players.

Everything is installed in `/opt/4x4evo`.

## 1. Download or build

**Download:** for 64-bit x86 with Debian 12, Ubuntu 22.04, RHEL 9 or anything newer.

```bash
curl -LO https://github.com/pairomaniac/4x4evo-server/releases/latest/download/4x4evo-server-linux-x86_64.tar.gz
tar xf 4x4evo-server-linux-x86_64.tar.gz
cd 4x4evo-server
```

**Or build**, in a clone of this repository:

```bash
sudo apt install build-essential             # Debian, Ubuntu
sudo dnf install gcc make libxcrypt-devel    # RHEL, Fedora
```

```bash
cd ircd
touch src/conf_lexer.c src/conf_parser.[ch]
CFLAGS="-g -O2 -fstack-protector-strong -fno-strict-aliasing -fcommon -Wno-int-conversion -Wno-incompatible-pointer-types -Wno-implicit-function-declaration" LDFLAGS="-Wl,-z,relro,-z,now" ./configure --prefix=/opt/4x4evo --disable-openssl ACLOCAL=: AUTOCONF=: AUTOMAKE=: AUTOHEADER=:
make
make install DESTDIR=$PWD/../stage
cd ..
make -C udp-server
```

Warnings are normal. `touch` and the `=:` options keep make from regenerating files that
are already here.

## 2. Install

Run the commands in the same folder. Edit `ircd.conf` first: at least the server name and the admin.

```bash
sudo useradd --system --no-create-home --shell /usr/sbin/nologin evo4x4
sudo mkdir -p /opt/4x4evo/etc
sudo cp -r stage/opt/4x4evo/. /opt/4x4evo/
sudo cp ircd.conf /opt/4x4evo/etc/
sudo install -m 755 udp-server/udp-server /opt/4x4evo/bin/
sudo chown -R root:evo4x4 /opt/4x4evo
sudo chown -R evo4x4:evo4x4 /opt/4x4evo/etc /opt/4x4evo/var
sudo chmod -R g=rX,o= /opt/4x4evo
sudo cp systemd/*.service /etc/systemd/system/
sudo restorecon -R /opt/4x4evo /etc/systemd/system    # RHEL, Fedora
sudo systemctl daemon-reload
sudo systemctl enable --now ircd 4x4evo-udp
```

## 3. Open the ports

```bash
sudo ufw allow 6667/tcp && sudo ufw allow 1234/udp    # Debian, Ubuntu
sudo firewall-cmd --permanent --add-port=6667/tcp --add-port=1234/udp && sudo firewall-cmd --reload    # RHEL, Fedora
```

At home, forward both ports in the router too.

## 4. Check

```bash
systemctl is-active ircd 4x4evo-udp
sudo grep -E 'syntax|m_evo|Ready' /opt/4x4evo/var/log/ircd.log | tail
```

Two `active`, `m_evo.la` loaded, `Server Ready` and no `syntax error`.

## 5. Get on the server list

Ask to have this line added to the lists:

```
irc:your.address.com: 6667 1234 "Your server name"
```

- **Dreamcast Live**, the one DreamPi players see: ask its owner,
  [pcwzrd13 on X](https://x.com/pcwzrd13).
- **4x4evolution.net**, which has
  [its own](http://master.4x4evolution.net/4x4evo1-dc-english-backend.txt).

[How the server list works](#how-the-server-list-works) has the details.

## Update

Download or build as above, then:

```bash
sudo systemctl stop ircd 4x4evo-udp
sudo cp -r stage/opt/4x4evo/. /opt/4x4evo/
sudo install -m 755 udp-server/udp-server /opt/4x4evo/bin/
sudo chown -R root:evo4x4 /opt/4x4evo/bin /opt/4x4evo/lib
sudo chmod -R g=rX,o= /opt/4x4evo/bin /opt/4x4evo/lib
sudo systemctl start ircd 4x4evo-udp
```

## Operator account

Optional. Add this to `/opt/4x4evo/etc/ircd.conf` with a hash from `openssl passwd -6`,
restart ircd, and log in with `OPER admin PASSWORD`:

```
operator {
	name = "admin";
	user = "*@*";		/* better: your own address */
	password = "HASH";
	encrypted = yes;
	class = "users";
	flags = admin, kill, kline, unkline, rehash;
};
```

## How the server list works

The "master server" is only a text file on a normal web server. The game downloads
`4x4evo1-dc-english-backend.txt` from `master.4x4evolution.com` and shows the servers in it.

- Servers don't register themselves. The file is edited by hand, and a server that is gone
  stays there until someone removes it.
- The player counts aren't in the file. They come from each server's `udp-server`.
- The DNS server decides where `master.4x4evolution.com` leads. The DreamPi's sends it to
  Dreamcast Live.

If the list goes down, players can't find any servers. To bring it back, put a copy of the
file in the root folder of any web server, and have the DNS server send
`master.4x4evolution.com` there. The 4x4evolution.net list is already such a copy.

## Good to know

- No encryption: the game doesn't use it, so ircd is built without OpenSSL.
- IPv4 only. The login code isn't safe with IPv6 addresses.
- Don't link it to other IRC servers. That code has bugs that aren't fixed.
- The game's login check is weak, so anyone can get in.
- All settings are in `ircd/doc/reference.conf`. Examples online are for newer versions.
- The fixes to the original are in the commit history, one each. Newer ircd-hybrid
  versions may have others.
- One player has tested it with the Dreamcast game, including the player count. A full room
  hasn't been tested.

## Why this exists

Hosting a Dreamcast 4x4 Evo server had pretty much become lost art. Most of the links are
dead by now and I only had a part of the source code left, so it took some detective work
to get this up and running.

Now it's all in one place, with proper steps and some backported security fixes for ircd -
generally just preserving the ability to host these servers.

## Credit

[ircd-hybrid](https://github.com/ircd-hybrid/ircd-hybrid) by its team, changed for
4x4 Evo by sponji and Tonka. `udp-server` is based on an example by Sean Walton.
Thanks to FuzzyFish of 4x4evolution.net for getting me the source code.

GPL-2 or later, see `ircd/COPYING`.
