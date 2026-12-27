/* upd-server.c
 *
 * Copyright (c) 2000 Sean Walton and Macmillan Publishers.  Use may be in
 * whole or in part in accordance to the General Public License (GPL).
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
*/

/*
 * Tells 4x4 Evolution its own address and port as seen from outside, and how
 * many players are in the lobby.
 *
 * The answer is 20 bytes: bytes 4-11 of the request, the sender's address (4)
 * and port (2), 0, 66, and the number of players (4, big-endian).
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

#define DEFAULT_PORT 1234
#define DEFAULT_COUNT_FILE "etc/usercount.txt"	/* written by ircd */

static unsigned int read_count(const char *path)
{
	unsigned int users = 0;
	FILE *f = fopen(path, "r");

	/* Missing until the first player has logged in */
	if (f == NULL)
		return 0;

	if (fscanf(f, "%u", &users) != 1)
		users = 0;

	fclose(f);
	return users;
}

int main(int argc, char *argv[])
{
	int port = argc > 1 ? atoi(argv[1]) : DEFAULT_PORT;
	const char *count_file = argc > 2 ? argv[2] : DEFAULT_COUNT_FILE;
	struct sockaddr_in addr;
	int sd;

	if (argc > 3 || port < 1 || port > 65535) {
		fprintf(stderr, "usage: %s [port] [player count file]\n", argv[0]);
		return 1;
	}

	sd = socket(AF_INET, SOCK_DGRAM, 0);
	if (sd < 0) {
		perror("socket");
		return 1;
	}

	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_port = htons(port);
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	if (bind(sd, (struct sockaddr *)&addr, sizeof(addr)) != 0) {
		perror("bind");
		return 1;
	}

	for (;;) {
		unsigned char in[32] = { 0 };
		unsigned char out[20] = { 0 };
		socklen_t len = sizeof(addr);
		uint32_t users;

		if (recvfrom(sd, in, sizeof(in), 0, (struct sockaddr *)&addr, &len) < 0)
			continue;

		users = htonl(read_count(count_file));

		memcpy(out, in + 4, 8);
		memcpy(out + 8, &addr.sin_addr, 4);
		memcpy(out + 12, &addr.sin_port, 2);
		out[15] = 66;
		memcpy(out + 16, &users, 4);

		sendto(sd, out, sizeof(out), 0, (struct sockaddr *)&addr, len);
	}
}
