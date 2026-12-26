#pragma once

#include <giomm/filemonitor.h>
#include <gtkmm/cssprovider.h>
#include <sigc++/signal.h>

#include <string>

namespace gameslauncher {

// Loads the application stylesheet from the GResource, reloads the user's
// gtk.css and ~/.config/lgl-games-launcher/theme.css when they change, and
// emits after each re-theme. theme.css wins, so a shell can theme this
// application alone.
class ThemeWatcher {
public:
  ThemeWatcher();
  ~ThemeWatcher();
  ThemeWatcher(const ThemeWatcher&) = delete;
  ThemeWatcher& operator=(const ThemeWatcher&) = delete;

  void install();

  [[nodiscard]] sigc::signal<void()>& signal_changed() { return m_changed; }

private:
  void reload_user_css();
  void schedule_reload();
  Glib::RefPtr<Gio::FileMonitor> watch(const std::string& directory,
                                       sigc::connection* connection);

  Glib::RefPtr<Gtk::CssProvider> m_user_provider;
  Glib::RefPtr<Gtk::CssProvider> m_theme_provider;
  Glib::RefPtr<Gio::FileMonitor> m_monitor;
  Glib::RefPtr<Gio::FileMonitor> m_theme_monitor;
  sigc::connection m_monitor_connection;
  sigc::connection m_theme_monitor_connection;
  sigc::connection m_timeout;
  sigc::signal<void()> m_changed;
};

} // namespace gameslauncher
