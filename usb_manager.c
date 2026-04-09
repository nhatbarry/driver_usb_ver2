#include "usb_manager.h"
#include <libudev.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

static GtkWidget *usb_log_view = NULL;

static gboolean append_to_usb_log(gpointer data) {
    if (!usb_log_view) return FALSE;
    char *msg = (char *)data;
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(usb_log_view));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, msg, -1);
    
    GtkTextMark *mark = gtk_text_buffer_create_mark(buffer, NULL, &end, FALSE);
    gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(usb_log_view), mark);
    gtk_text_buffer_delete_mark(buffer, mark);
    
    g_free(msg);
    return FALSE;
}

static void* usb_monitor_thread(void* arg) {
    struct udev *udev = udev_new();
    if (!udev) return NULL;

    struct udev_monitor *mon = udev_monitor_new_from_netlink(udev, "udev");
    udev_monitor_filter_add_match_subsystem_devtype(mon, "usb", "usb_device");
    udev_monitor_enable_receiving(mon);

    int fd_udev = udev_monitor_get_fd(mon);
    g_idle_add(append_to_usb_log, g_strdup("Đang theo dõi sự kiện USB...\n--------------------------\n"));

    while (1) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(fd_udev, &fds);
        
        if (select(fd_udev + 1, &fds, NULL, NULL, NULL) > 0) {
            struct udev_device *dev = udev_monitor_receive_device(mon);
            if (dev) {
                const char *action = udev_device_get_action(dev);
                const char *sysname = udev_device_get_sysname(dev);
                const char *vendor = udev_device_get_sysattr_value(dev, "idVendor");
                const char *product = udev_device_get_sysattr_value(dev, "idProduct");

                if (action && sysname) {
                    char log_buf[256];
                    if (strcmp(action, "add") == 0) {
                        snprintf(log_buf, sizeof(log_buf), "[+] CẮM | Port: %s | VID:PID = %s:%s\n", sysname, vendor?vendor:"?", product?product:"?");
                    } else if (strcmp(action, "remove") == 0) {
                        snprintf(log_buf, sizeof(log_buf), "[-] RÚT | Port: %s\n", sysname);
                    }
                    g_idle_add(append_to_usb_log, g_strdup(log_buf));
                }
                udev_device_unref(dev);
            }
        }
    }
    return NULL;
}

static void control_usb_device(const char* port_id, const char* action) {
    char path[256];
    snprintf(path, sizeof(path), "/sys/bus/usb/drivers/usb/%s", action);
    
    FILE *f = fopen(path, "w");
    if (f) {
        fprintf(f, "%s", port_id);
        fclose(f);
        char log_buf[128];
        snprintf(log_buf, sizeof(log_buf), "[!] ĐÃ LỆNH %s CHO PORT: %s\n", action, port_id);
        g_idle_add(append_to_usb_log, g_strdup(log_buf));
    } else {
        g_idle_add(append_to_usb_log, g_strdup("[LỖI] Không thể can thiệp sysfs (Cần sudo).\n"));
    }
}

static void on_btn_usb_action(GtkWidget *widget, gpointer data) {
    GtkWidget *entry = GTK_WIDGET(data);
    const char *port_id = gtk_entry_get_text(GTK_ENTRY(entry));
    const char *btn_label = gtk_button_get_label(GTK_BUTTON(widget));

    if (strlen(port_id) == 0) return;

    if (strstr(btn_label, "Ngắt") != NULL) control_usb_device(port_id, "unbind");
    else control_usb_device(port_id, "bind");
}

void init_usb_system(void) {
    pthread_t usb_tid;
    pthread_create(&usb_tid, NULL, usb_monitor_thread, NULL);
}

GtkWidget* create_usb_tab(void) {
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    usb_log_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(usb_log_view), FALSE);
    gtk_container_add(GTK_CONTAINER(scroll), usb_log_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);

    GtkWidget *hbox_ctrl = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *lbl_port = gtk_label_new("Nhập Port ID:");
    GtkWidget *entry_port = gtk_entry_new();
    GtkWidget *btn_unbind = gtk_button_new_with_label("Ngắt kết nối (Unbind)");
    GtkWidget *btn_bind = gtk_button_new_with_label("Kết nối lại (Bind)");

    gtk_box_pack_start(GTK_BOX(hbox_ctrl), lbl_port, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_ctrl), entry_port, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_ctrl), btn_unbind, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_ctrl), btn_bind, FALSE, FALSE, 0);

    g_signal_connect(btn_unbind, "clicked", G_CALLBACK(on_btn_usb_action), entry_port);
    g_signal_connect(btn_bind, "clicked", G_CALLBACK(on_btn_usb_action), entry_port);

    gtk_box_pack_start(GTK_BOX(vbox), hbox_ctrl, FALSE, FALSE, 0);
    return vbox;
}