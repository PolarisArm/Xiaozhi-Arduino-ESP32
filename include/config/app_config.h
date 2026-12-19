#pragma once
// Application settings shared by every board.
//
// Wi-Fi: there are NO credentials in the source code. They are entered on the device's setup page
// (Wi-Fi manager, added in a later phase) and saved in its flash memory.
#define TZ_POSIX   "<+06>-6"     // POSIX TZ string, this one is UTC+6
#define NTP_SERVER "pool.ntp.org"
