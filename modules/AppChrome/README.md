# AppChrome

A window with its own title bar for Qt 6 Widgets apps, as one static library (`app_chrome`).
Colours and controls come from `ktechpit-style`; this module only draws the window's frame.

**WindowChrome** makes a window frameless and puts a title bar strip at its very top (through
`QMainWindow::setMenuWidget`): icon and title at the left, minimize, maximize and close at the
right, with drag to move, resizing at edges and corners, and a double click to maximize. The
buttons are painted from the active palette, so they follow the light and dark theme. It uses
`QWindow::startSystemMove` and `startSystemResize`, so it works on X11 and Wayland.

## Use

```cmake
add_subdirectory(modules/AppChrome)
target_link_libraries(my_app PRIVATE app_chrome)
```

```cpp
#include <WindowChrome.h>

// In the QMainWindow constructor, before show():
WindowChrome::Config cfg;
cfg.title = QApplication::applicationName();
cfg.icon  = QApplication::windowIcon();
WindowChrome::install(this, cfg);
```

Call `install()` only when the app's own title bar is wanted. It sets
`Qt::FramelessWindowHint`, so it has to run before the native window exists; going back to the
desktop's title bar takes a restart. On a `QMainWindow` the strip goes above any toolbar; on any
other widget its layout is wrapped beneath the strip.
