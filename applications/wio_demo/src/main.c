#include <usb_bootloader.h>

int main (void) {
    int ret = 0;

    ret = usb_bootloader_init();
    if (0 != ret)
    {
        return ret;
    }
}
