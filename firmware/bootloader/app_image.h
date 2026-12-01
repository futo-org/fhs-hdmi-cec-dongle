#ifndef APP_IMAGE_H
#define APP_IMAGE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    IMAGE_SLOT_APP,
    IMAGE_SLOT_BACKUP,
} image_slot_t;

/* The slot's header, vectors and CRC all check out. The backup slot holds a
   copy of an application image, linked to run from the application slot. */
bool image_valid(image_slot_t slot);

/* The header's size and CRC fields. Meaningful only for a valid image. */
uint32_t image_size(image_slot_t slot);
uint32_t image_crc32(image_slot_t slot);

/* The end of the image the application slot's header describes, or of the
   whole image region when the header is not valid. A host reading the image
   back stops here. */
uint32_t app_image_end(void);

/* Does not return. Call only from reset, before any peripheral is set up. */
void app_image_start(void);

#endif
