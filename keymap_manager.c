#include "keymap_manager.h"
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <libevdev/libevdev.h>
#include <libevdev/libevdev-uinput.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <string.h>

// Các biến nội bộ
static int fd = -1;
static struct libevdev *dev = NULL;
static struct libevdev_uinput *uidev = NULL;
static int block_keys[KEY_MAX] = {0};

// [MỚI] Biến chứa màn hình Log
static GtkWidget *keymap_log_view = NULL;

typedef struct { int code; const char *name; } KeyMap;
static KeyMap target_keys[] = {
    {KEY_A, "A"}, {KEY_B, "B"}, {KEY_C, "C"}, {KEY_D, "D"}, {KEY_E, "E"},
    {KEY_F, "F"}, {KEY_G, "G"}, {KEY_H, "H"}, {KEY_I, "I"}, {KEY_J, "J"},
    {KEY_K, "K"}, {KEY_L, "L"}, {KEY_M, "M"}, {KEY_N, "N"}, {KEY_O, "O"},
    {KEY_P, "P"}, {KEY_Q, "Q"}, {KEY_R, "R"}, {KEY_S, "S"}, {KEY_T, "T"},
    {KEY_U, "U"}, {KEY_V, "V"}, {KEY_W, "W"}, {KEY_X, "X"}, {KEY_Y, "Y"}, {KEY_Z, "Z"},
    {KEY_1, "1"}, {KEY_2, "2"}, {KEY_3, "3"}, {KEY_4, "4"}, {KEY_5, "5"},
    {KEY_6, "6"}, {KEY_7, "7"}, {KEY_8, "8"}, {KEY_9, "9"}, {KEY_0, "0"}
};
static int num_target_keys = sizeof(target_keys) / sizeof(target_keys[0]);

// [MỚI] Hàm đẩy chữ vào Log Bàn phím (Chạy an toàn trên luồng giao diện)
static gboolean append_to_keymap_log(gpointer data) {
    if (!keymap_log_view) return FALSE;
    char *msg = (char *)data;
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(keymap_log_view));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, msg, -1);
    
    // Tự động cuộn xuống dòng mới nhất
    GtkTextMark *mark = gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(keymap_log_view), mark);
    gtk_text_buffer_delete_mark(buffer, mark);
    
    g_free(msg);
    return FALSE;
}

// Luồng xử lý phím
static void* key_filter_loop(void* arg) {
    struct input_event ev;
    while (1) {
        if (fd == -1) { usleep(100000); continue; }
        int rc = libevdev_next_event(dev, LIBEVDEV_READ_FLAG_NORMAL, &ev);
        if (rc == LIBEVDEV_READ_STATUS_SUCCESS) {
            
            // Xử lý khi phím bị chặn
            if (ev.type == EV_KEY && block_keys[ev.code] == 1) {
                // Chỉ in ra Log khi nhấn phím xuống (value = 1) để tránh spam
                if (ev.value == 1) {
                    const char* key_name = "?";
                    for (int i = 0; i < num_target_keys; i++) {
                        if (target_keys[i].code == ev.code) {
                            key_name = target_keys[i].name;
                            break;
                        }
                    }
                    char log_buf[128];
                    snprintf(log_buf, sizeof(log_buf), "[X] TỪ CHỐI NHẬP LIỆU: Phím [%s] (Code: %d)\n", key_name, ev.code);
                    g_idle_add(append_to_keymap_log, g_strdup(log_buf));
                }
                continue; 
            }
            
            // Nếu không bị chặn, gửi phím sang hệ thống
            libevdev_uinput_write_event(uidev, ev.type, ev.code, ev.value);
            libevdev_uinput_write_event(uidev, EV_SYN, SYN_REPORT, 0);
        }
    }
    return NULL;
}

// Xử lý khi click vào nút Checkbox
static void on_toggle_key(GtkWidget *widget, gpointer data) {
    int key_code = GPOINTER_TO_INT(data);
    block_keys[key_code] = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget));

    // Lấy tên phím để ghi Log
    const char* key_name = "?";
    for (int i = 0; i < num_target_keys; i++) {
        if (target_keys[i].code == key_code) {
            key_name = target_keys[i].name;
            break;
        }
    }

    // Ghi log trạng thái bật/tắt
    char log_buf[128];
    if (block_keys[key_code]) {
        snprintf(log_buf, sizeof(log_buf), ">>> ĐÃ KHÓA: Phím [%s]\n", key_name);
    } else {
        snprintf(log_buf, sizeof(log_buf), ">>> ĐÃ MỞ KHÓA: Phím [%s]\n", key_name);
    }
    g_idle_add(append_to_keymap_log, g_strdup(log_buf));
}

void init_keymap_system(void) {
    fd = open(KBD_EVENT_PATH, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        printf("[CẢNH BÁO] Không mở được %s. Chạy bằng sudo chưa?\n", KBD_EVENT_PATH);
        return;
    }
    libevdev_new_from_fd(fd, &dev);
    if (strcmp(libevdev_get_name(dev), VIRTUAL_KBD_NAME) == 0) {
        printf("Mở nhầm bàn phím ảo, ngắt kết nối!\n");
        close(fd); fd = -1; return;
    }
    
    ioctl(fd, EVIOCGRAB, 1);
    
    struct libevdev *vdev = libevdev_new();
    libevdev_set_name(vdev, VIRTUAL_KBD_NAME);
    libevdev_enable_event_type(vdev, EV_KEY);
    libevdev_enable_event_type(vdev, EV_SYN);
    for (int i = 0; i < KEY_MAX; i++) {
        if (libevdev_has_event_code(dev, EV_KEY, i)) 
            libevdev_enable_event_code(vdev, EV_KEY, i, NULL);
    }
    libevdev_uinput_create_from_device(vdev, LIBEVDEV_UINPUT_OPEN_MANAGED, &uidev);
    libevdev_free(vdev);

    pthread_t tid;
    pthread_create(&tid, NULL, key_filter_loop, NULL);
}

void cleanup_keymap_system(void) {
    if (fd > 0) {
        ioctl(fd, EVIOCGRAB, 0);
        if (uidev) libevdev_uinput_destroy(uidev);
        if (dev) libevdev_free(dev);
        close(fd);
    }
}

GtkWidget* create_keymap_tab(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);
    
    // 1. Phần lưới nút bấm ở trên (Không cho dãn để chừa chỗ cho Log)
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 5);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 15);
    gtk_box_pack_start(GTK_BOX(vbox), grid, FALSE, FALSE, 0);

    for (int i = 0; i < num_target_keys; i++) {
        char btn_label[20];
        sprintf(btn_label, "Phím %s", target_keys[i].name);
        GtkWidget *chk = gtk_check_button_new_with_label(btn_label);
        g_signal_connect(chk, "toggled", G_CALLBACK(on_toggle_key), GINT_TO_POINTER(target_keys[i].code));
        gtk_grid_attach(GTK_GRID(grid), chk, i % 6, i / 6, 1, 1);
    }

    // 2. Thêm Label ngăn cách
    GtkWidget *lbl_log = gtk_label_new("Lịch sử kiện Bàn Phím (Real-time):");
    gtk_widget_set_halign(lbl_log, GTK_ALIGN_START); // Căn lề trái
    gtk_box_pack_start(GTK_BOX(vbox), lbl_log, FALSE, FALSE, 5);

    // 3. Phần màn hình Log ở dưới (Cho phép dãn tối đa)
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE); // Quan trọng: Chiếm hết khoảng trống còn lại
    
    keymap_log_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(keymap_log_view), FALSE);
    
    // Ghi một dòng log chào mừng
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(keymap_log_view));
    gtk_text_buffer_set_text(buffer, "Hệ thống Filter Bàn phím đang hoạt động...\n----------------------------------------\n", -1);
    
    gtk_container_add(GTK_CONTAINER(scroll), keymap_log_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    return vbox;
}