#include "my_application.h"

#include <flutter_linux/flutter_linux.h>
#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#endif

#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>

#include "runner/image_ai/bridge.h"

#include "flutter/generated_plugin_registrant.h"

struct _MyApplication {
  GtkApplication parent_instance;
  char** dart_entrypoint_arguments;
  FlMethodChannel* clipboard_channel;
  std::unique_ptr<image_ai::Bridge> image_ai_bridge;
};

G_DEFINE_TYPE(MyApplication, my_application, GTK_TYPE_APPLICATION)

static void respond_clipboard_error(FlMethodCall* call,
                                    const char* code,
                                    const char* message) {
  g_autoptr(FlMethodResponse) response = FL_METHOD_RESPONSE(
      fl_method_error_response_new(code, message, nullptr));
  fl_method_call_respond(call, response, nullptr);
}

static void handle_clipboard_call(FlMethodChannel* channel, FlMethodCall* call, gpointer user_data) {
  if (strcmp(fl_method_call_get_name(call), "writeImageToClipboard") != 0) {
    g_autoptr(FlMethodResponse) response = FL_METHOD_RESPONSE(
        fl_method_not_implemented_response_new());
    fl_method_call_respond(call, response, nullptr);
    return;
  }

  FlValue* args = fl_method_call_get_args(call);
  if (args == nullptr || fl_value_get_type(args) != FL_VALUE_TYPE_MAP) {
    respond_clipboard_error(call, "invalid_arguments", "Clipboard arguments must be a map.");
    return;
  }

  FlValue* width_value = fl_value_lookup_string(args, "width");
  FlValue* height_value = fl_value_lookup_string(args, "height");
  FlValue* data_value = fl_value_lookup_string(args, "data");
  if (width_value == nullptr || fl_value_get_type(width_value) != FL_VALUE_TYPE_INT ||
      height_value == nullptr || fl_value_get_type(height_value) != FL_VALUE_TYPE_INT ||
      data_value == nullptr || fl_value_get_type(data_value) != FL_VALUE_TYPE_UINT8_LIST) {
    respond_clipboard_error(call, "invalid_arguments", "Clipboard image arguments are invalid.");
    return;
  }

  const int64_t width = fl_value_get_int(width_value);
  const int64_t height = fl_value_get_int(height_value);
  if (width <= 0 || height <= 0 ||
      width > std::numeric_limits<int>::max() / 4 ||
      height > std::numeric_limits<int>::max() ||
      static_cast<size_t>(width) * 4 > std::numeric_limits<size_t>::max() / static_cast<size_t>(height)) {
    respond_clipboard_error(call, "invalid_arguments", "Clipboard image dimensions are out of range.");
    return;
  }

  const size_t expected_bytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
  const size_t actual_bytes = fl_value_get_length(data_value);
  const uint8_t* data = fl_value_get_uint8_list(data_value);
  if (data == nullptr || actual_bytes < expected_bytes) {
    respond_clipboard_error(call, "invalid_arguments", "Clipboard image buffer is too small.");
    return;
  }

  GBytes* bytes = g_bytes_new(data, expected_bytes);
  GdkPixbuf* pixbuf = gdk_pixbuf_new_from_bytes(
      bytes,
      GDK_COLORSPACE_RGB,
      TRUE,
      8,
      static_cast<int>(width),
      static_cast<int>(height),
      static_cast<int>(width) * 4);
  g_bytes_unref(bytes);
  if (pixbuf == nullptr) {
    respond_clipboard_error(call, "clipboard_error", "Failed to create clipboard pixbuf.");
    return;
  }

  GdkDisplay* display = gdk_display_get_default();
  if (display == nullptr) {
    g_object_unref(pixbuf);
    respond_clipboard_error(call, "clipboard_error", "Default display is unavailable.");
    return;
  }
  GtkClipboard* clipboard = gtk_clipboard_get_default(display);
  gtk_clipboard_set_image(clipboard, pixbuf);
  g_object_unref(pixbuf);
  fl_method_call_respond_success(call, fl_value_new_string("Ok"), nullptr);
}

// Implements GApplication::activate.
static void my_application_activate(GApplication* application) {
  MyApplication* self = MY_APPLICATION(application);
  GtkWindow* window =
      GTK_WINDOW(gtk_application_window_new(GTK_APPLICATION(application)));

  // Use a header bar when running in GNOME as this is the common style used
  // by applications and is the setup most users will be using (e.g. Ubuntu
  // desktop).
  // If running on X and not using GNOME then just use a traditional title bar
  // in case the window manager does more exotic layout, e.g. tiling.
  // If running on Wayland assume the header bar will work (may need changing
  // if future cases occur).
  gboolean use_header_bar = TRUE;
  GdkScreen* screen = gtk_window_get_screen(window);
#ifdef GDK_WINDOWING_X11
  if (screen != nullptr && GDK_IS_X11_SCREEN(screen)) {
    const gchar* wm_name = gdk_x11_screen_get_window_manager_name(screen);
    if (g_strcmp0(wm_name, "GNOME Shell") != 0) {
      use_header_bar = FALSE;
    }
  }
#endif
  if (use_header_bar) {
    GtkHeaderBar* header_bar = GTK_HEADER_BAR(gtk_header_bar_new());
    gtk_widget_show(GTK_WIDGET(header_bar));
    gtk_header_bar_set_title(header_bar, "CManga");
    gtk_header_bar_set_show_close_button(header_bar, TRUE);
    gtk_window_set_titlebar(window, GTK_WIDGET(header_bar));
  } else {
    gtk_window_set_title(window, "CManga");
  }

  gtk_window_set_default_size(window, 1280, 720);
  gtk_widget_set_app_paintable(GTK_WIDGET(window), TRUE);
  gtk_window_set_decorated(window, FALSE);
  if (screen != nullptr) {
    GdkVisual* visual = gdk_screen_get_rgba_visual(screen);
    if (visual != nullptr && gdk_screen_is_composited(screen)) {
      gtk_widget_set_visual(GTK_WIDGET(window), visual);
    }
  }
  gtk_widget_show(GTK_WIDGET(window));

  g_autoptr(FlDartProject) project = fl_dart_project_new();
  fl_dart_project_set_dart_entrypoint_arguments(project, self->dart_entrypoint_arguments);

  FlView* view = fl_view_new(project);
  gtk_widget_show(GTK_WIDGET(view));
  gtk_container_add(GTK_CONTAINER(window), GTK_WIDGET(view));

  fl_register_plugins(FL_PLUGIN_REGISTRY(view));
  self->image_ai_bridge = std::make_unique<image_ai::Bridge>(
      fl_engine_get_binary_messenger(fl_view_get_engine(view)));

  g_autoptr(FlStandardMethodCodec) codec = fl_standard_method_codec_new();
  self->clipboard_channel = fl_method_channel_new(
    fl_engine_get_binary_messenger(fl_view_get_engine(view)),
    "cmanga/clipboard", FL_METHOD_CODEC(codec));
  fl_method_channel_set_method_call_handler(
    self->clipboard_channel, handle_clipboard_call, self, nullptr);

  gtk_widget_hide(GTK_WIDGET(window));

  gtk_widget_grab_focus(GTK_WIDGET(view));
}

// Implements GApplication::local_command_line.
static gboolean my_application_local_command_line(GApplication* application, gchar*** arguments, int* exit_status) {
  MyApplication* self = MY_APPLICATION(application);
  // Strip out the first argument as it is the binary name.
  self->dart_entrypoint_arguments = g_strdupv(*arguments + 1);

  g_autoptr(GError) error = nullptr;
  if (!g_application_register(application, nullptr, &error)) {
     g_warning("Failed to register: %s", error->message);
     *exit_status = 1;
     return TRUE;
  }

  g_application_activate(application);
  *exit_status = 0;

  return TRUE;
}

// Implements GApplication::startup.
static void my_application_startup(GApplication* application) {
  //MyApplication* self = MY_APPLICATION(object);

  // Perform any actions required at application startup.

  G_APPLICATION_CLASS(my_application_parent_class)->startup(application);
}

// Implements GApplication::shutdown.
static void my_application_shutdown(GApplication* application) {
  //MyApplication* self = MY_APPLICATION(object);

  // Perform any actions required at application shutdown.

  G_APPLICATION_CLASS(my_application_parent_class)->shutdown(application);
}

// Implements GObject::dispose.
static void my_application_dispose(GObject* object) {
  MyApplication* self = MY_APPLICATION(object);
  g_clear_pointer(&self->dart_entrypoint_arguments, g_strfreev);
  g_clear_object(&self->clipboard_channel);
  self->image_ai_bridge.reset();
  G_OBJECT_CLASS(my_application_parent_class)->dispose(object);
}

static void my_application_class_init(MyApplicationClass* klass) {
  G_APPLICATION_CLASS(klass)->activate = my_application_activate;
  G_APPLICATION_CLASS(klass)->local_command_line = my_application_local_command_line;
  G_APPLICATION_CLASS(klass)->startup = my_application_startup;
  G_APPLICATION_CLASS(klass)->shutdown = my_application_shutdown;
  G_OBJECT_CLASS(klass)->dispose = my_application_dispose;
}

static void my_application_init(MyApplication* self) {}

MyApplication* my_application_new() {
  return MY_APPLICATION(g_object_new(my_application_get_type(),
                                     "application-id", APPLICATION_ID,
                                     "flags", G_APPLICATION_NON_UNIQUE,
                                     nullptr));
}
