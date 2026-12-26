#include <huxerui/app.h>
#include <huxerui/windows/platform_registry.h>

namespace {

// Both build systems embed app.ico, but their resource identifiers may differ.
BOOL CALLBACK ApplyIcon(HMODULE module, LPCWSTR, LPWSTR name, LONG_PTR data) {
  const auto window = reinterpret_cast<HWND>(data);
  const auto set_icon = [&](WPARAM kind, int size) {
    if (const auto icon = LoadImageW(module, name, IMAGE_ICON, size, size, LR_SHARED)) {
      SendMessageW(window, WM_SETICON, kind, reinterpret_cast<LPARAM>(icon));
    }
  };
  set_icon(ICON_BIG, GetSystemMetrics(SM_CXICON));
  set_icon(ICON_SMALL, GetSystemMetrics(SM_CXSMICON));
  return FALSE;
}

} // namespace

void SetPreviewIcon(const huxerui::WindowHandle& window) {
  if (const auto hwnd = huxerui::windows::GetPlatformWindow(window)) {
    EnumResourceNamesW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(14), ApplyIcon, reinterpret_cast<LONG_PTR>(hwnd));
  }
}

int main() {
  return huxerui::RunApplication();
}
