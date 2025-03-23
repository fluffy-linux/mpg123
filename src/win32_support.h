/*
	Win32 support helper file

	This file is only for use with the mpg123 frontend.
	win32 support helpers for libmpg123 are in src/libmpg123/compat.h

	Suppport for unicode command line arguments means that all programs
	need to use INT123_MAIN and possibly INT123_EARLY_EXIT if they return
	early.

	TODO: wildcard expansion?!
*/
#ifndef MPG123_WIN32_SUPPORT_H
#define MPG123_WIN32_SUPPORT_H

#include "config.h"
#include "mpg123.h"

#if defined(_WIN32) && defined(HAVE_WINDOWS_H)

#define WIN32_LEAN_AND_MEAN 1
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <windows.h>
#include <winnls.h>
#include <shellapi.h>
#include <mmsystem.h>

#if defined (HAVE_WS2TCPIP_H) && !defined (__CYGWIN__)
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

// Needed for error message in wmain.
#include "common/debug.h"

#if defined (WANT_WIN32_SOCKETS) /*conflict with gethostname and select in select.h and unistd.h */
/* 
Note: Do not treat return values as valid file/socket handles, they only indicate success/failure.
file descriptors are ignored, only the local ws.local_socket is used for storing socket handle,
so the socket handle is always associated with the last call to win32_net_http_open

TODO: Move the socket descriptor/state struct into streamdump.c, which wraps all network
connections. Stored in in nh->parts, it enables multiple sockets being opened.
*/

/**
 * Opens an http URL
 * @param[in] host to connect to
 * @param[in] port to use
 * @return -1 for failure, 1 for success
 */
int win32_net_open_connection(mpg123_string *host, mpg123_string *port);

/**
 * Reads from network socket
 * @param[in] filedes Value is ignored, last open connection is used.
 * @param[out] buf buffer to store data.
 * @param[in] nbyte bytes to read.
 * @return bytes read successfully from socket
 */
mpg123_ssize_t win32_net_read (int fildes, void *buf, size_t nbyte);

/**
 * Writes to network socket
 * @param[in] filedes Value is ignored, last open connection is used.
 * @param[in] buf buffer to read data from.
 * @param[in] nbyte bytes to write.
 * @return bytes written successfully to socket
 */
mpg123_ssize_t win32_net_write (int fildes, const void *buf, size_t nbyte);

/**
 * Writes a whole mpg123_string to the network socket
 * @param[in] filedes Value is ignored, last open connection is used.
 * @param[in] string the string to write
 * @return TRUE if successful, FALS on error
 */
int win32_net_writestring (int filedes, mpg123_string *string);

/**
 * Initialize Winsock 2.2.
 */
void win32_net_init (void);

/**
 * Shutdown all win32 sockets.
 */
void win32_net_deinit (void);

/**
 * Close last open socket.
 * @param[in] sock value is ignored.
 */
void win32_net_close (int sock);
#endif

/**
 * We only really support unicode work with proper wmain work,
 * not any fumbling with semi-available variables. So only together
 * with the UNICODE define, the WANT_WIN32_UNICODE has full effect.
 */

#ifdef WANT_WIN32_UNICODE
/**
 * Put the windows wchar_t command line from wargv into argv, encoded in UTF-8.
 * You are supposed to free up resources by calling win32_cmdline_free() later on,
 * which will work on an internally stored copy of of the result.
 * Returns 0 on success, -1 on error. In the latter case, memory allocations
 * are undone already.
 * As command-line arguments are a process property and mpg123 is not multithreaded
 * anyway, this is supposed to be only run once at a time and the internal storage
 * is overwritten while at that.
 */
int win32_cmdline_utf8(int argc, char *** argv, wchar_t ** argv_wide);

/**
 * Free up resources allocated by the above.
 */
void win32_cmdline_free(void);

#if defined(UNICODE)

#define INT123_MAIN(ARGC, ARGV) \
	static int realmain(ARGC, ARGV); \
	int wmain(int argc, wchar_t ** wargv) { \
		int result = 0; \
		char ** argv = NULL; \
		if (win32_cmdline_utf8(argc, &argv, wargv) != 0) { \
			error("Cannot convert command line to UTF8!"); \
			return 76; \
		} \
		result = realmain(argc, argv); \
		win32_cmdline_free(); \
		return result; \
	} \
	static int realmain(ARGC, ARGV)

// Even if we are not interested in any args at all, the entry point
// needs to be wmain with the unicode compiler switch. Also, as compilers
// like to complain about unused variables, include this void variant.
// An alterative would be the (void)argv hack. Note that the macro argument
// should literally be 'void'. It is nonsensical, but keeps the right feel.
#define INT123_MAIN_VOID(void) \
	int wmain(void)

#define INT123_MAIN_UTF8 TRUE

#define INT123_EARLY_EXIT win32_cmdline_free();

#define INT123_PROGNAME(fp, argv) INT123_win32_wide_utf8(_wpgmptr, &fp, NULL)

#else /* UNICODE */

#define INT123_PROGNAME(fp, argv) fp = INT123_compat_strdup(_pgmptr)

#endif /* UNICODE */

#endif /* WIN32_WANT_UNICODE */

/**
 * Set process priority
 * @param arg -2: Idle, -1, bellow normal, 0, normal (ignored), 1 above normal, 2 highest, 3 realtime
 */
void win32_set_priority (const int arg);

#ifdef WANT_WIN32_FIFO
/**
 * win32_fifo_mkfifo
 * Creates a named pipe of path.
 * Should be closed with win32_fifo_close.
 * @param[in] path Path of pipe, should be in form of "\\.\pipe\pipename".
 * @return -1 on failure, 0 otherwise.
 * @see win32_fifo_close
 */
int win32_fifo_mkfifo(const char *path);

/**
 *win32_fifo_close
 * Closes previously open pipe
 */
void win32_fifo_close(void);

/**
 * win32_fifo_read_peek
 * Checks how many bytes in fifo is pending read operation
 * Only the tv_sec member in timeval is evaluated! No microsecond precision.
 * @param[in] tv contains information on block duration
 * @return bytes available
 */
DWORD win32_fifo_read_peek(struct timeval *tv);

/***
 * win32_fifo_read
 * Read up to nbyte of data from open pipe into buf
 * @param[in] buf Pointer to buffer.
 * @param[in] nbyte Number of bytes to read up to.
 * @return Number of bytes actually read.
 */
mpg123_ssize_t win32_fifo_read(void *buf, size_t nbyte);
#endif /* #ifdef WANT_WIN32_FIFO */

#endif /* HAVE_WINDOWS_H */

/* UNIX builds and non-unicode Windows builds get plain main(). */

#ifndef INT123_MAIN
#define INT123_MAIN(ARGC, ARGV) \
	int main(ARGC, ARGV)
#endif
#ifndef INT123_MAIN_VOID
#define INT123_MAIN_VOID(void) \
	int main(void)
#endif
#ifndef INT123_EARLY_EXIT
#define INT123_EARLY_EXIT
#endif
#ifndef INT123_PROGNAME
#define INT123_PROGNAME(fp, argv) fp = INT123_compat_strdup(argv[0])
#endif
#ifndef INT123_MAIN_UTF8
#define INT123_MAIN_UTF8 FALSE
#endif

#endif /* MPG123_WIN32_SUPPORT_H */

