#include "../include/chatlib.h"

#include <arpa/inet.h>
#include <asm-generic/socket.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

/* ==================== Networking stuff ====================
 * Here you will find basic socket stuff such as:
 * creation, binding, configuration, listening, etc.
 * ==========================================================
 */

/* Create a socket listener for 'port' ready to accept connections */
int createServer(int port) {
  int s, yes = 1;
  struct sockaddr_in sa;

  /* Create socket */
  if ((s = socket(AF_INET, SOCK_STREAM, 0)) == -1)
    return -1;

  /* Avoid kernel timeout for address/port use */
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &yes, sizeof(yes));
  /* Best effort. No need to check for errors */

  /* Configure server address */
  memset(&sa, 0, sizeof(sa));
  sa.sin_family = AF_INET;
  sa.sin_port = htons(port);
  sa.sin_addr.s_addr = htonl(INADDR_ANY);

  /* Bind created socket to address and listen*/
  if (bind(s, (struct sockaddr *)&sa, sizeof(sa)) || listen(s, 100) == -1) {
    close(s);
    return -1;
  }

  /* Return file descriptor */
  return s;
}

/* Create a new socket and connect it to the specified address/port
 * On success return the socket descriptor, otherwise return -1
 * */
int connectToServer(char *addr, int port) {
  int s, retval = -1;
  struct addrinfo hints, *servinfo, *p;

  /* Store port as string for getaddrinfo */
  char portstr[6];
  snprintf(portstr, sizeof(portstr), "%d", port);

  /* Set address query */
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  /* Query addresses for connection. Store at servinfo */
  if (getaddrinfo(addr, portstr, &hints, &servinfo) != 0)
    return -1;
  /* Address stored as linked list*/

  for (p = servinfo; p != NULL; p = p->ai_next) {
    /* Try to create a socket and connect it */
    if ((s = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1)
      continue;

    /* Try to connect  */
    if (connect(s, p->ai_addr, p->ai_addrlen) == -1) {
      close(s);
      break;
    }

    /* If we have reached this point, we have a connected socket */
    retval = s;
    break;
  }

  /* All donde with addresses */
  freeaddrinfo(servinfo);
  return retval; /* -1 if no connection */
}

/* If the listening socket signaled there is a new connection ready to be
 * accepted, we accept it.
 * Return the new client socket or -1 on error
 * */
int acceptClient(int server_socket) {
  int s;

  while (1) {
    /* Placeholders for client address information */
    struct sockaddr_in sa;
    socklen_t slen = sizeof(sa);
    /* Value-result */

    /* Accept connection and receive connected socket descriptor */
    s = accept(server_socket, (struct sockaddr *)&sa, &slen);

    if (s == -1) {
      if (errno == EINTR)
        continue; // Try again
      else
        return -1;
    }
    /* We already have our accepted client */
    break;
  }

  /* Return client socket descriptor */
  return s;
}

/* Allocator that crashes on out of memory
 * Recovering from OOM is a pain
 * */
void *chatMalloc(size_t size) {
  void *ptr = malloc(size);

  if (ptr == NULL) {
    perror("Out of memory");
    exit(1);
  }
  return ptr;
}

/* Abort realloc() on out of memory */
void *chatRealloc(void *ptr, size_t size) {
  ptr = realloc(ptr, size);
  if (ptr == NULL) {
    perror("Out of memory");
    exit(1);
  }
  return ptr;
}
