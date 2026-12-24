#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include <wait.h>

int main() {

	int p;
	for (int p = 0; p < 5; ++p) {
		if (fork() == 0)
		{

			int sd = socket(AF_UNIX, SOCK_STREAM, 0);
			if (sd == -1) {
				perror("Cannot open a socket");
				return 1;
			}

			struct sockaddr_un addr;
			addr.sun_family = AF_UNIX;
			strncpy(addr.sun_path, "link32", sizeof(addr.sun_path) - 1);

			if ((connect(sd, (struct sockaddr*)&addr, sizeof(addr))) == -1) {
				perror("Cannot connect to the server");
				return 1;
			}

			int i;
			for (int i = 0; i < 10; ++i) {
				int j;
				char c = 'a' + p;
				for (j = 1; j < 100; ++j)
					write(sd, &c, 1);
				write(sd," ",1);
			}

			close(sd);
			return 0;
		}
	}

	for (p = 0; p < 5; ++p) {
		wait(NULL);
	}

	return 0;
}
