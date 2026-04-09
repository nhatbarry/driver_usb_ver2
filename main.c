#include <gtk/gtk.h>
#include "keymap_manager.h"
#include "usb_manager.h"

// Hàm nạp giao diện CSS
void apply_css(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    GdkDisplay *display = gdk_display_get_default();
    GdkScreen *screen = gdk_display_get_default_screen(display);

    GError *error = NULL;
    // Nạp file style.css cùng thư mục
    gtk_css_provider_load_from_path(provider, "style.css", &error);
    if (error) {
        g_warning("Không thể nạp file style.css: %s", error->message);
        g_clear_error(&error);
    }

    gtk_style_context_add_provider_for_screen(screen,
                                              GTK_STYLE_PROVIDER(provider),
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

int main(int argc, char *argv[]) {
    // 1. Khởi tạo các hệ thống nền
    init_keymap_system();
    init_usb_system();

    // 2. Khởi tạo GTK
    gtk_init(&argc, &argv);

    // [MỚI] Nạp giao diện CSS ngay sau khi khởi tạo GTK
    apply_css();

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    // Tăng kích thước mặc định cho rộng rãi
    gtk_window_set_default_size(GTK_WINDOW(window), 650, 500); 
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    // ==========================================
    // [MỚI] TẠO HEADER BAR HIỆN ĐẠI
    // ==========================================
    GtkWidget *header_bar = gtk_header_bar_new();
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(header_bar), TRUE);
    gtk_header_bar_set_title(GTK_HEADER_BAR(header_bar), "KMA Device Controller");
    gtk_header_bar_set_subtitle(GTK_HEADER_BAR(header_bar), "Hệ thống Quản lý Bàn phím & USB");

    // Thêm một icon nhỏ vào HeaderBar cho ngầu (Tùy chọn)
    GtkWidget *icon = gtk_image_new_from_icon_name("preferences-system", GTK_ICON_SIZE_BUTTON);
    gtk_header_bar_pack_start(GTK_HEADER_BAR(header_bar), icon);

    // Thay thế thanh tiêu đề mặc định của hệ điều hành bằng HeaderBar
    gtk_window_set_titlebar(GTK_WINDOW(window), header_bar);


    // 3. Tạo Notebook (Các thẻ Tab)
    GtkWidget *notebook = gtk_notebook_new();
    gtk_container_add(GTK_CONTAINER(window), notebook);

    // Thêm Tab 1 (Keyboard)
    GtkWidget *tab1 = create_keymap_tab();
    GtkWidget *label1 = gtk_label_new("Bàn phím & Keymap");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), tab1, label1);

    // Thêm Tab 2 (USB)
    GtkWidget *tab2 = create_usb_tab();
    GtkWidget *label2 = gtk_label_new("Quản lý thiết bị USB");
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), tab2, label2);

    // 4. Hiển thị và chạy vòng lặp
    gtk_widget_show_all(window);
    gtk_main();

    // 5. Dọn dẹp trước khi thoát
    cleanup_keymap_system();
    
    return 0;
}