#ifndef KEYMAP_MANAGER_H
#define KEYMAP_MANAGER_H

#include <gtk/gtk.h>

// Đường dẫn thiết bị (Nhật nhớ sửa lại nếu của bạn không phải event2)
#define KBD_EVENT_PATH "/dev/input/event2"
#define VIRTUAL_KBD_NAME "Nhat_Virtual_Kbd"

// Khởi tạo luồng và chiếm quyền bàn phím
void init_keymap_system(void);

// Trả tài nguyên khi tắt app
void cleanup_keymap_system(void);

// Tạo giao diện Tab Bàn phím
GtkWidget* create_keymap_tab(void);

#endif // KEYMAP_MANAGER_H