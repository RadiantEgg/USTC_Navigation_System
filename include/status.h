#ifndef CAMPUS_NAVIGATION_STATUS_H
#define CAMPUS_NAVIGATION_STATUS_H

typedef enum {
    NAV_OK = 0,
    NAV_INVALID_ARGUMENT,
    NAV_OUT_OF_MEMORY,
    NAV_IO_ERROR,
    NAV_INVALID_DATA,
    NAV_UNKNOWN_VERTEX,
    NAV_NO_ROUTE
} NavStatus;

const char *nav_status_message(NavStatus status);

#endif 
