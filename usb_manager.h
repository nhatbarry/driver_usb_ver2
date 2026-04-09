#ifndef USB_MANAGER_H
#define USB_MANAGER_H

#include <gtk/gtk.h>

// Khởi tạo luồng nghe sự kiện USB
void init_usb_system(void);

// Tạo giao diện Tab USB
GtkWidget* create_usb_tab(void);

#endif // USB_MANAGER_H