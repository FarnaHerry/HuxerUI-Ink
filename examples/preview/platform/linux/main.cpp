#include <huxerui/app.h>

#include <cstdlib>
#include <filesystem>
#include <string>

// The HUI host links GTK and GLib without exporting their headers to the app.
extern "C" void g_set_prgname(const char*);
extern "C" void g_set_application_name(const char*);
extern "C" void gtk_window_set_default_icon_name(const char*);

int main() {
  constexpr char id[] = "dev.farna.ink.preview";
  g_set_prgname(id);
  g_set_application_name("Ink Preview");
  // Include the bundled hicolor theme when running outside a system installation.
  std::error_code error;
  const auto exe = std::filesystem::read_symlink("/proc/self/exe", error);
  if (!error) {
    const char* dirs = std::getenv("XDG_DATA_DIRS");
    const auto paths = exe.string() + ".resources/huxerui/app/raw:" +
                       (dirs && *dirs ? dirs : "/usr/local/share:/usr/share");
    setenv("XDG_DATA_DIRS", paths.c_str(), 1);
  }
  gtk_window_set_default_icon_name(id);
  return huxerui::RunApplication();
}
