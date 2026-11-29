# snaketracker

Tracker, Deskbar and menus with the hDesktop "snake trail" look.

* Tracker and Deskbar menus: a rounded selector with a dark outline that stays joined through every open submenu. The selected row sticks out of the menu on its outer edge as a small outlined tab. Where a submenu's row is not level with the row that opened it, the strip joining them hangs a little into the parent menu too. It is flat by default; Tracker preferences > Windows > "Flat menu selector" brings back the beveled edges.
* **SnakeControlLook** (Appearance > Control look): the same look for every program's menus, tray
  replicants (ProcessController and the like) and software installed later.
* Selector colour: hDesktop's Selector Color while hDesktop is running; otherwise the SnakeTracker color
  (Desktop menu > SnakeTracker Settings > Core settings); otherwise blue.

**Install it for the whole system** (the launch files point at `/system/apps`): double-click the `.hpkg` and choose "System", or copy it to `/boot/system/packages/`. A "home" install puts the files under `~/config` and the launch files then point at nothing.

The package installs to `/boot/system/apps/SnakeTracker`, a launch file in
`/boot/system/data/user_launch` and a small background server, `/boot/system/servers/snaketracker_server`,
so the system's own Tracker and Deskbar are left alone. They are replaced at the next start (restart). The server starts with the desktop and makes sure it is these Tracker and Deskbar that run
(starting them again if one crashes); it has nothing to do when the launch daemon already starts them, and it
quits when the system shuts down. To go back, remove the package and pick the
default control look in Appearance.

Source: https://github.com/ablyssx74/haiku (`tracker-native/`, `src/add-ons/control_look/SnakeControlLook`).

The Desktop's menu has **SnakeTracker Wallpaper...**: wallpapers from your folders or from the internet that change by themselves, a fade between them, and an SVG wallpaper that follows the accent color (that one needs the `librsvg` package).

Right-click an item and choose **Edit icon** to give it, or every item of its kind, your own icon (HVIF, PNG, SVG; SVG needs
`librsvg`). The SnakeTracker Settings can back up and restore the settings and chosen icons.
