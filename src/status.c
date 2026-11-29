#include "status.h"

#include <stddef.h>

const char *nav_status_message(NavStatus status)
{
    static const char *const messages[] = {
        [NAV_OK] = "Success",
        [NAV_INVALID_ARGUMENT] = "Invalid argument",
        [NAV_OUT_OF_MEMORY] = "Out of memory",
        [NAV_IO_ERROR] = "File I/O error",
        [NAV_INVALID_DATA] = "Invalid input data",
        [NAV_UNKNOWN_VERTEX] = "Unknown vertex ID",
        [NAV_NO_ROUTE] = "No route found"
    };

    const size_t index = (size_t)status;
    const size_t count = sizeof messages / sizeof messages[0];
    if (index >= count || messages[index] == NULL) {
        return "Unknown status";
    }
    return messages[index];
}
