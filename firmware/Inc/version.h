#ifndef VERSION_H
#define VERSION_H

#define FW_VERSION_MAJOR 0 /* x-release-please-major */
#define FW_VERSION_MINOR 2 /* x-release-please-minor */
#define FW_VERSION_PATCH 0 /* x-release-please-patch */

/* USB bcdDevice in fwupd's "triplet" layout, 0xMmPP, so fwupd reads 0.2.0 */
#define FW_VERSION_BCD ((FW_VERSION_MAJOR << 12) | (FW_VERSION_MINOR << 8) | FW_VERSION_PATCH)

_Static_assert(FW_VERSION_MAJOR <= 0xF && FW_VERSION_MINOR <= 0xF && FW_VERSION_PATCH <= 0xFF,
               "version does not fit bcdDevice");

#endif
