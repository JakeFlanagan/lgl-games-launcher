#include "ui/themewatcher.h"

#include <adwaita.h>
#include <glib.h>
#include <gdkmm/display.h>
#include <glibmm/main.h>
#include <glibmm/miscutils.h>
#include <gtkmm/stylecontext.h>

#include <string>

namespace gameslauncher {
namespace {

constexpr const char* kAppCss = "/com/linuxgamerlife/gameslauncher/style.css";

std::string user_gtk_dir() {
  return Glib::build_filename(Glib::get_user_config_dir(), "gtk-4.0");
}

std::string theme_dir() {
  return Glib::build_filename(Glib::get_user_config_dir(), "lgl-games-launcher");
}

// GTK keeps the rules it could parse, as it does for its own user file.
void load_css(const Glib::RefPtr<Gtk::CssProvider>& provider, const std::string& path) {
  try {
    if (g_file_test(path.c_str(), G_FILE_TEST_EXISTS)) {
      provider->load_from_path(path);
    } else {
      provider->load_from_string("");
    }
  } catch (const Glib::Error&) {
    // User stylesheets commonly import files that do not exist.
  }
}

} // namespace

ThemeWatcher::ThemeWatcher() = default;

ThemeWatcher::~ThemeWatcher() {
  m_timeout.disconnect();
  m_monitor_connection.disconnect();
  m_theme_monitor_connection.disconnect();
}

void ThemeWatcher::install() {
  adw_init();

  auto display = Gdk::Display::get_default();
  if (display == nullptr) {
    return;
  }

  auto app_provider = Gtk::CssProvider::create();
  try {
    app_provider->load_from_resource(kAppCss);
  } catch (const Glib::Error& error) {
    g_warning("Could not load application stylesheet: %s", error.what());
  }
  Gtk::StyleContext::add_provider_for_display(display, app_provider,
                                              GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

  m_user_provider = Gtk::CssProvider::create();
  m_theme_provider = Gtk::CssProvider::create();
  reload_user_css();
  Gtk::StyleContext::add_provider_for_display(display, m_user_provider,
                                              GTK_STYLE_PROVIDER_PRIORITY_USER);
  Gtk::StyleContext::add_provider_for_display(display, m_theme_provider,
                                              GTK_STYLE_PROVIDER_PRIORITY_USER + 1);

  m_monitor = watch(user_gtk_dir(), &m_monitor_connection);
  m_theme_monitor = watch(theme_dir(), &m_theme_monitor_connection);
}

Glib::RefPtr<Gio::FileMonitor> ThemeWatcher::watch(const std::string& directory,
                                                   sigc::connection* connection) {
  try {
    auto monitor = Gio::File::create_for_path(directory)->monitor_directory(
        Gio::FileMonitorFlags::WATCH_MOVES);
    // The launcher also keeps its settings here, so other files are ignored.
    *connection = monitor->signal_changed().connect(
        [this](const Glib::RefPtr<Gio::File>& file, const Glib::RefPtr<Gio::File>& other,
               Gio::FileMonitor::Event) {
          const auto is_css = [](const Glib::RefPtr<Gio::File>& changed) {
            return changed != nullptr && changed->get_basename().ends_with(".css");
          };
          if (is_css(file) || is_css(other)) {
            schedule_reload();
          }
        });
    return monitor;
  } catch (const Glib::Error&) {
    // A missing directory is not an error; the defaults apply.
    return {};
  }
}

void ThemeWatcher::schedule_reload() {
  m_timeout.disconnect();
  m_timeout = Glib::signal_timeout().connect(
      [this]() {
        reload_user_css();
        m_changed.emit();
        return false;
      },
      200);
}

void ThemeWatcher::reload_user_css() {
  if (!m_user_provider) {
    return;
  }
  load_css(m_user_provider, Glib::build_filename(user_gtk_dir(), "gtk.css"));
  load_css(m_theme_provider, Glib::build_filename(theme_dir(), "theme.css"));
  m_changed.emit();
}

} // namespace gameslauncher
