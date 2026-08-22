#ifndef _CHATLIB_H
#define _CHATLIB_H

#include <stdlib.h>

/* Networking stuff */
int createServer(int port);
int acceptClient(int sock);
int connectToServer(char *addr, int port);

/* Allocation */
void *chatMalloc(size_t size);
void *chatRealloc(void *ptr, size_t size);

#endif
