# 4x4 Evo server

Everything you need to host a Dreamcast *4x4 Evolution* server on Linux. There are two
programs:

- `ircd/` is the lobby and chat (TCP 6667). It's ircd-hybrid 8.2.7 modified for the game.
- `udp-server/` tells the game its own address and the player count (UDP 1234).

Both get installed in `/opt/4x4evo`.

## 1. Download or build

**Download** for 64-bit x86. Works on Debian 12, Ubuntu 22.04, RHEL 9 or anything newer.

```bash
curl -LO https://github.com/pairomaniac/4x4evo-server/releases/latest/download/4x4evo-server-linux-x86_64.tar.gz
tar xf 4x4evo-server-linux-x86_64.tar.gz
cd 4x4evo-server
```

**Or build** it yourself from a clone of this repo:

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

You'll see a lot of warnings and that's normal. `touch` and the `=:` options stop make from
regenerating files that are already here.

## 2. Install

Stay in the same folder. Edit `ircd.conf` first and change at least the server name and admin.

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

If you host at home you also need to forward both ports in your router.

## 4. Check

```bash
systemctl is-active ircd 4x4evo-udp
sudo grep -E 'syntax|m_evo|Ready' /opt/4x4evo/var/log/ircd.log | tail
```

Both should say `active`. The log should have `m_evo.la` loaded and `Server Ready` with no
`syntax error`.

## 5. Get on the server list

There are two lists. Ask to have this line added to them:

```
irc:your.address.com: 6667 1234 "Your server name"
```

- **Dreamcast Live** has the one DreamPi players see. Ask its owner
  [pcwzrd13 on X](https://x.com/pcwzrd13).
- **4x4evolution.net** has
  [its own list](http://master.4x4evolution.net/4x4evo1-dc-english-backend.txt).

See [how the server list works](#how-the-server-list-works) for more.

## Update

Download or build the new version like above and then run:

```bash
sudo systemctl stop ircd 4x4evo-udp
sudo cp -r stage/opt/4x4evo/. /opt/4x4evo/
sudo install -m 755 udp-server/udp-server /opt/4x4evo/bin/
sudo chown -R root:evo4x4 /opt/4x4evo/bin /opt/4x4evo/lib
sudo chmod -R g=rX,o= /opt/4x4evo/bin /opt/4x4evo/lib
sudo systemctl start ircd 4x4evo-udp
```

## Operator account

This is optional. Make a password hash with `openssl passwd -6` and add this to
`/opt/4x4evo/etc/ircd.conf`. Then restart ircd and log in with `OPER admin PASSWORD`.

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

The "master server" is just a text file on a normal web server. The game downloads
`4x4evo1-dc-english-backend.txt` from `master.4x4evolution.com` and shows the servers in it.

- Servers don't register themselves. Someone edits the file by hand and dead servers stay
  there until they are removed.
- Player counts come from each server's `udp-server` and not from the file.
- DNS decides where `master.4x4evolution.com` leads. The DreamPi's DNS server sends it to
  Dreamcast Live.

If the list goes down nobody can find any servers. To bring it back you can put a copy of
the file in the root folder of any web server, but the DNS server also has to send
`master.4x4evolution.com` there. The 4x4evolution.net list would already work for this.

## Good to know

- There's no encryption because the game doesn't use it. ircd is built without OpenSSL.
- Use IPv4 only. The login code isn't safe with IPv6 addresses.
- Don't link it to other IRC servers. That code still has known bugs.
- The game's login check is weak and anyone can get in.
- All settings are in `ircd/doc/reference.conf`. Examples online are for newer versions.
- Every fix to the original has its own commit. Newer ircd-hybrid versions may have more.
- Tested by one player with the Dreamcast game. A full room hasn't been tested.

## Why this exists

Hosting a Dreamcast 4x4 Evo server had pretty much become lost art. Most of the links are
dead by now and I only had a part of the source code left, so it took some detective work
to get this up and running.

Now it's all in one place with proper steps and some backported security fixes for ircd -
generally just preserving the ability to host these servers.

## Credit

[ircd-hybrid](https://github.com/ircd-hybrid/ircd-hybrid) is by its own team. sponji and
Tonka modified it for 4x4 Evo. `udp-server` is based on an example by Sean Walton.
Thanks to FuzzyFish of 4x4evolution.net for getting me the source code.

Licensed under GPL-2 or later. See `ircd/COPYING`.
