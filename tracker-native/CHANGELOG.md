# snaketracker changes, all versions

The newest version is also in [RELEASE_NOTES.md](RELEASE_NOTES.md).

## 1.0.104

**The desktop no longer stands still for minutes at start-up** (64-bit and 32-bit)
- **A fresh desktop with icons to place could stand still for a minute or two, and the Deskbar with it.** Tracker asked the Deskbar for its frame once for every icon it placed and waited for the answer without limit, while the Deskbar was waiting (up to two seconds) for Tracker's answer about the picture behind its wallpaper panel. Each icon cost one of those time-outs. Tracker now asks with a time limit of a third of a second, and after a miss uses the last frame it knew for a few seconds instead of asking again.

## 1.0.103

**Restart keeps the replicants on your desktop** (64-bit and 32-bit)
- **"Restart SnakeTracker" in the SnakeTracker settings no longer loses the replicants on the desktop** (SuperMusicThingy's mini player, for one). It ended Tracker without letting it quit, so Tracker never saved its desktop and a replicant added since the last clean quit was gone after the restart. Tracker and the Deskbar are now asked to quit; the helper that starts them again waits for them, and ends one that has not quit after ten seconds.

## 1.0.102

**The Deskbar follows the primary monitor** (64-bit and 32-bit)
- **With two monitors combined into one wide desktop, the Deskbar, the shell themes' bars, the window switcher and the calendar go on the primary monitor.** Until now the Deskbar took the two for one screen, so its right corner was on the right monitor and its full-width row ran across both. Which one is primary comes from "Primary monitor" in Screen preferences (the Screen of the screen_primary or screen_primary_renku package) as the Nebula driver 0.0.2-25 keeps it; without that menu the left one is used. A change is followed within a couple of seconds. With one monitor nothing changes.
- **The shell themes leave windows on the other monitor alone** when they keep maximized windows clear of their bars.

## 1.0.101

**The update window and the Wikimedia picture titles come out right on 32-bit Haiku** (32-bit only; the 64-bit package is the 1.0.99 one, unchanged)
- **The notes in the update window have their bullets, headings and bold text formatted.** The programs are built with gcc 2 on 32-bit Haiku, whose `std::string::compare(pos, n, "text")` is not a comparison of n characters from `pos`: "- " bullets, the "##" heading check and the `**bold**` marks were never found, so the notes showed raw marks. The same call stripped the "File:" from a Wikimedia Commons picture's title only on 64-bit. They compare with `strncmp` now.

## 1.0.100

**hDesktop on 32-bit Haiku can use the Snake look** (32-bit only; the 64-bit package is the 1.0.99 one, unchanged)
- **The 32-bit package carries a second build of SnakeControlLook, made with the newer compiler.** Programs built with the 32-bit Haiku's secondary compiler, hDesktop among them, cannot load the gcc 2 build the system's control look setting points at (`Could not resolve symbol __tiQ28BPrivate16HaikuControlLook`), so their menus kept the stock look. The new build is in `add-ons/x86/control_look/`, where such programs look for add-ons, and hDesktop loads it from there. Tracker, the Deskbar and every other program keep the gcc 2 one.

## 1.0.99

**The Deskbar's rounded corners are real on Looncraz's Haiku** (64-bit and 32-bit)
- **On a Haiku with Looncraz's compositor the corners are cut out of the window, not painted over it.** Until now each corner was a small picture of the wallpaper behind the Deskbar, so it looked wrong over a window or anything else that was not the wallpaper. Now the Deskbar's window is see-through at the corners, and whatever is behind shows. Old Haiku and RenkuOS draw the corners as before. If you switch the compositor on or off in Appearance, restart the Deskbar.

## 1.0.98

**The shell themes (QNX, XP style, 11 style) show the icons you gave programs** (64-bit)
- **The lists and menus use the icon you chose in hDesktop** ("Edit Icon"): the pinned programs and the programs of the Applications menus, including programs that live in a folder of their own, such as Firefox. One lookup serves every theme and the app drawer.

**The Deskbar follows a change of workspace to the end** (64-bit and 32-bit)
- **With "follow the wallpaper" on, the header no longer stays out of step.** After a switch to a workspace with another wallpaper the Deskbar makes its panel again twice, a little after the switch, and paints everything, so the header and the rest have the same colors without a click.

## 1.0.97

**The Deskbar shows the icons you gave programs in hDesktop** (64-bit)
- **A program's tab has the icon you chose for it in hDesktop** ("Edit Icon" in its dock), not only the one of its file. The Deskbar reads hDesktop's settings and looks again every second, so setting an icon, or going back to the original one, shows on the tab within about a second without restarting the Deskbar.

## 1.0.96

**A Windows program with no icon of its own shows the Wine program's icon in the Deskbar** (64-bit and 32-bit)
- **Wine's small stock wine glass is no longer used.** A Windows program that has no icon of its own gets that picture from Wine, which looked rough and pixelated when enlarged. The Deskbar now recognises it and shows the icon of the Wine program instead, which is sharp at any size. A program with an icon of its own, docked or running, keeps it.

## 1.0.95

**Wide names no longer skip the first column** (icon view and the Desktop, 64-bit and 32-bit)
- **The first column of icons starts far enough in for a wide name.** With icons of 32 or 40 pixels, a name that wraps wider than its icon could not be placed in the first column of the Desktop, so newly arranged icons skipped it. They now use it.
- **The Desktop's grid follows the Desktop font**, not the default one, so the spacing fits the names you actually see.

## 1.0.94

**Long names wrap under their icons** (icon view and the Desktop, 64-bit and 32-bit)
- **Up to three centred lines.** A long file or folder name now wraps under its icon, as in Dolphin; if it is longer still, the last line is shortened in the middle, so the end of the name and its extension stay visible. List and mini-icon views are not changed.
- **Renaming wraps too.** The box shows the whole name and grows as you type.
- With icons smaller than 64 pixels, the spacing of newly placed icons is roomier to make space for the lines. Icons already saved close together can be overlapped by a wrapped name: **Clean up** moves them apart.

## 1.0.93

**Fixes**
- **SnakeTracker loads with `gcc_syslibs` 13.3.0** (64-bit). On such a system the new Tracker and Deskbar did not start and Haiku's own ran instead; the syslog said `version "CXXABI_1.3.15" not found (required by libtracker.so)`. Earlier 64-bit releases, 1.0.92 included, have this fault. No newer `gcc_syslibs` is needed.
- **"Restart now" replaces Haiku's own Tracker and Deskbar.** When SnakeTracker's could not run and Haiku's had taken over, the restart offered after an update left Haiku's running. If you are on Haiku's now, install this version and click **Restart now**.

Since 1.0.92 (if you skipped it):
**Icon themes** (64-bit and 32-bit)
- **The Deskbar menu's folders follow the theme.** Applications, Demos, Preferences and the others kept their old icons after you changed the icon theme, until the Deskbar was restarted.
- **Drives you mount later get the theme's icon.** Only the drives mounted when you chose a theme got it; others showed Haiku's own.

**Desktop Portals (a space game)** (64-bit)
- **The background music is gone.** The lasers, the UFOs' shots and the hits still sound.

Since 1.0.91 (if you skipped it):
**Desktop Portals (a space game)** (64-bit, in the Animated Doodles menu)
- **Sound:** music, your ship's lasers, the UFOs' shots and hits. The sounds are LMMS sounds (made using [LMMS](https://lmms.io)); the hit was reworked, pitched down with an added low thump.
- **A falling leaf** before the game starts: the Haiku leaf tumbles down from the top of the screen into your face.
- **Flashing warnings** in a red box: "Last Chance To Save ...!" when your desktop opens up in open space, and "DANGER DANGER" during an attack from behind. In that attack the big UFO and its wingman now stay ahead of you and can be shot at, so mind the captive.
- **Saving the doodle is harder.** In open space the big UFO hangs farther back, a field lets it take only one hit at a time, and escorts get in the way of your shots.
- Shoot down the big UFO's wingman and the big UFO zooms away, to come back later.
- Among the mountains the big UFO flies about and zig-zags.
- Comets now damage your ship.

Since 1.0.90 (if you skipped it):
**Desktop Portals (a space game)** (64-bit, in the Animated Doodles menu)
- Fly a ship through a winding wormhole of grid, with walls, squeeze passages and spikes, shooting UFOs that fire back. Arrow keys steer, the left mouse button fires, the right one brakes. Shields come back in time, and damage shows as scorching, smoke and flame.
- The wormhole opens by turns onto your desktop in open space and onto a flight among low-polygon mountains that ends at a new wormhole in one of them. Supernovas, comets, and attacks from behind that you dodge nearer and farther.
- A big UFO holds one of the doodles captive: do not hit the doodle, or the game ends. It dodges everything until the open desktop, where you can shoot it down and set the doodle free.
- The settings window closes and your other windows are minimized while you play, and come back when you quit (Esc).

**Animated Doodles**
- **BeZilla,** a water monster: the water bubbles before its head comes up on a long neck, it swims with a wake, shows only its head now and then, and dives under to hide.

**Animated Desktop** (a new tab, 64-bit; it is in the works)
- A **BeZilla bubble menu** for a right-click on the bare Desktop, and an **ocean pier** in place of the Deskbar. Both are off unless you tick them. While hDesktop runs, the pier is not shown.

**The rest**
- **Themed taskbars give way to full screen:** the QNX, XP and 11 style bars hide while a program fills the screen.
- **Use System Logo finds RenkuOS's logo.**
- The supernova remnants pictured in the game are by NASA/JPL-Caltech; Icon Credits shows them.

Since 1.0.89 (if you skipped it):
**The rest**
- **The update window shows what changed.** When a newer version is out, the window that offers it now has a box with the release's notes (the newest section of what is on its GitHub page), the size of the download and a **Show on GitHub** button, before it asks whether to download; the checksum check and the install are as before. It works for updates **from** this version on: 1.0.88 still shows the plain question.

Since 1.0.88 (if you skipped it):
**Themes in the Deskbar** (64-bit)
- **Windows maximize to the theme's bars.** A maximized window now stops at the theme's taskbar (and at the QNX shelf on the right) instead of running under them, filling the room they leave with the window frame's borders and no gap, as it does with hDesktop's themes; zoomed again, it goes back to the size it had. It is left alone while a mouse button is held, so dragging and resizing are not interfered with. (Windows programs that run under Wine ask hDesktop how much room there is and are not covered yet.)
- **A CD Player app menu** in the Themes tab for the QNX themes: the programs that open music (SuperMusicThingy and MediaPlayer among them), and **Select…** for any other program with a signature. The QNX shelf's CD Player controls the one chosen.

**Animated Doodles**
- **Wallpaper Distort can start at a mouse press.** A new menu, **Starts:**, in the Wallpaper Distort tab: **By itself** (as before: patches begin now and then), **Left mouse button**, **Right mouse button**, or **Left or right mouse button**. With a button chosen, no patch begins on its own: one begins at the pointer when that button is pressed on the Desktop where no icon is, and a ripple spreads from the spot. The press does what it always did as well (a right click still opens Tracker's menu); patches can be started one after another.
- **Round patches.** A Wallpaper Distort patch now fades out in a soft oval all the way round, where it looked like a rectangle with soft sides.

**The rest**
- **The update check copes with version numbers over 99.** A version such as 1.0.100 was turned into the wrong one and its release was not found, so no update window came up for it.

Since 1.0.87 (if you skipped it):
**Themes in the Deskbar** (64-bit)
- **A Themes tab** in SnakeTracker Settings. Pick the QNX, XP style or 11 style theme (each light or dark) and the Deskbar shows that desktop in its place: a taskbar along the bottom edge (QNX has a shelf at the right as well), with a button for every program, pins, the tray's items, the clock and a Start or Launch menu. It is hDesktop's own theme code, shared, so the two look the same. With **Hide the Deskbar** on (the default for a theme) the Deskbar's window is hidden while a theme is up. When **hDesktop is running** it has its own themes and the Deskbar's stay away.
- **Native widgets.** The CPU graph and the workspace switcher are the system's own (ProcessController and Workspaces), or hDesktop's style, as chosen in the tab; a right click on the CPU graph has the menu of hDesktop's: quit an application, live memory use, live threads and CPU use of each program, power saving. The XP and 11 style taskbar and selector follow the wallpaper (both on by default), and the workspace switcher is painted clear of the taskbar. Other choices in the tab: the eyes, the **App CPU Overlay** on the programs' buttons, window titles when the pointer rests on a button.
- **Window frames with the theme.** Choosing a theme puts its window decorator (xfwm_decorators) in use, and the one you had comes back with **None**. If the decorators are not installed there is an offer to download them from GitHub: the SHA-256 is checked and nothing is installed until you say so.
- **The icon theme** (Icon theme, Get themes) is now at the top of the Themes tab, under the Theme menu.
- A theme is kept in `~/config/settings/snaketracker_shell`; a first start without it takes the theme, pins and favourites over from hDesktop's settings.

**Animated Doodles**
- **Wallpaper Distort** (a choice in the Animated wallpaper menu): patches of the wallpaper itself wobble, ripple, melt and drip, as if it were alive, with a quality setting (Automatic keeps it light). With it on, the tab has a tab for each module (Doodles, Wallpaper Distort).
- **Surfing doodles:** a gnome and a monkey (NetSurf) ride straight along the wallpaper's water with a wake and spray at the tail of the board. Where the recognition package sees land, a person, a tree or a building at the end of the water they jump off it in a flip and turn back; now and then they jump a wave; at the screen's edge they ride out of sight and come in again later. Board angle, height above the water, which way it faces, size and speed are choices of their own.
- **Planes point the way they fly,** along a climb or a dive (never past 55 degrees), and a new checkbox, **Airplanes leave contrails**, switches the trail off. The trail itself is made of cotton puffs that swell and thin out.
- **A quantity for each flying doodle** (one by default), the choices of the clouds and of Wallpaper Distort shown only when they are in use, **Deselect all** in the Objects menu, "Flying things" is now "Flying Doodles", the flying doodles start fast and large as the airplane's choices were, and the Wallpaper folders are one drop-down menu with the options below it in three columns.
- **Icon Credits:** a button that shows each doodle's picture with the name of the artist (Arti and zuMi of the HVIF Store, Haiku, SnakeTracker).
- **Click the marked scene again** and it is off (Clouds and animals could not be unchecked while Wallpaper Distort was on).

**The rest**
- **SnakeControlLook becomes the control look by itself** the first time the server runs after the package is installed, unless you had chosen another look; **removing the package** puts the default look back.
- **The color picker is hidden** (SnakeTracker Settings > Core settings) while Tracker or the Deskbar follows the wallpaper's colors.
- A Deskbar with a theme up now quits when it is asked to (it waited for ever for its own taskbar).

Since 1.0.86 (if you skipped it):
- **"Get the recognition package" works.** The button in the Animated Doodles settings did nothing in 1.0.85: it was not connected to anything. It now asks about the download, shows the checksums and installs the package when you press Install.
- **A lower settings window.** The choices for the flying things, the walkers and the clouds are in two columns, and the clouds' choices are below those of the animals, so that the Animated Doodles tab is no longer so tall.
- **Walkers keep out from behind hDesktop's dock.** Where there is no compositor (old Haiku) the dock's window hides what is behind it, and an animal put down there, or walking there, was out of sight. A walker now turns back at the dock, a dropped one lands on a line that is not under it, and a fish does not jump from behind it.
- **UFO beams leave no streaks.** On old Haiku a beam over an animal left thin horizontal streaks of its glow on the screen, because the part of the screen redrawn around it was worked out a frame late and was a little too small. It is now worked out where the beam is drawn, and covers its glow.
- **Fling the doodles.** Let go of a doodle while the pointer is still moving and it is flung on, slows, and (for the flying ones) drifts back to its flight; a walker is thrown, skids and is dazed. The speed is taken from the times of the pointer's moves themselves, so that it works when the Desktop is busy. A doodle held or flung casts no shadow.
- **Rotating UFO lights.** The UFO has ten blinking lights (red, purple, yellow, blue and green) that go round the saucer.
- **No shadows from aircraft**, which fly too high to cast them: they looked like a dark cloud flickering at the top of the screen. A cloud's shadow now fades in and out with the cloud (this was one cause of the same flicker; if you still see it, please say).
- **The abominable snowman's back is no longer cut off.**
- **Use System Logo** (SnakeTracker Settings > Deskbar Tweaks): the Deskbar's header shows the logo the system itself has there, cut to what is drawn so that the position choices work, and its size can go up to 300% to match the stock look. It is taken from the system's own package (tried on old Haiku; the package of RenkuOS has not been tried).
- **A more compact Animated Doodles tab.** Thin sliders, closer together, and some of the choices side by side.

Since 1.0.85 (if you skipped it):
- **Shortcut keys in Tracker's menus are small buttons.** Each key of a shortcut (CTRL, ALT, SHIFT, the letter) is drawn with a semi-rounded outline and a cap on each side, as the buttons of SnakeControlLook are, in colours taken from the menu itself, so that they follow the wallpaper's accent as the menu does. The names are those Haiku gives the keys for the keymap in use.
- **Walkers duck out of sight much less.** Each has a new slider, **Ducks out of sight**, and after walking a while a walker mostly goes on walking, turning about now and then, so that it meets the others more. "Only peeks out" starts lower.
- **Get the recognition package** (Animated Doodles settings, 64-bit): a button that downloads the optional SnakeSceneMap package from SnakeTracker's releases on GitHub, shows its SHA-256 checksum next to the expected one, and installs it only when you press Install.
- **New starting choices for the Animated Doodles** (for anyone without saved choices): one of each flying thing, shadows at 17%, the small animals and swimmers at sizes that suit a wallpaper, Fetch and the elephant left for you to switch on.

Since 1.0.84 (if you skipped it):
- **Animated Doodles.** A new tab in SnakeTracker Settings puts a moving wallpaper behind the Desktop's icons: pieces made of PNG pictures (a scene is a folder with a `scene.info` file and a folder of numbered frames for each piece; the bundled scene is "Clouds and Animals", and yours go in `~/config/settings/AnimatedWallpapers`). The **Objects** menu chooses what is there, any together:
  - **Flying:** birds, doves, cardinals, butterflies, a UFO, a plane and a paper plane, and clouds.
  - **Walking:** the Tracker dog, a hare, a frog, a turtle, Fetch with its ball, a panda, an elephant and an abominable snowman.
  - **On the water:** a swan, a rubber duck and a fish that jumps out of the water, with splashes.
  Each has its own quantity, size and speed; the birds and the clouds have a direction too, and shadows have a strength and choose what casts them. The pieces are made from icons of Haiku's artwork and of the HVIF Store (MIT license); the scene's `CREDITS` file names their makers.
- **Birds rest** on Desktop icons (two share one), on window tops and tabs, following a window as it is moved, and on hDesktop's dock icons (with hDesktop 1.4.8).
- **The doodles interact with the wallpaper** (optional package SnakeSceneMap, 64-bit only): what is in the picture (sky, water, ground, people, buildings) is recognized once for each wallpaper, so that walkers walk on the ground and the edges of land, swimmers float on water, shadows lie where there is no sky, and clouds go behind people and what stands before the sky.
- **The doodles react to each other** (a checkbox, on by default): the dog joins Fetch and runs after the hare and the frog, everything runs from the snowman, birds make animals look up and are pushed aside by aircraft, a UFO beams a walker up, flies about with it and puts it down somewhere else, a fish landing startles the swimmers, and swimmers keep one another company.
- **Pick them up.** Press the left button on a doodle on the Desktop to pick it up, carry it and put it down somewhere else: a walker falls, bounces and is dazed, a fish or a duck splashes into water, a swan or duck put down on land flaps away. Let go while the pointer is moving fast and it is thrown.
- **The Desktop's context menu closes at the first click**, however quick; it needed a second one now and then.

Since 1.0.83 (if you skipped it):
- **No more white dot from a hidden Deskbar.** With hDesktop's "Hide the Deskbar", a dot flashed in the screen's top left corner when a program such as Tracker opened or closed. It stays out of sight now.

Since 1.0.82 (if you skipped it):
- **Tracker has Haiku's own icon again** (in the Deskbar's list and in hDesktop's dock), so that icon themes and your own choice start from it. The snake stays in the Deskbar's header.
- **A theme can bring an icon for Tracker** (a picture named `tracker` in its `tracker` folder); **My icons** brings yours back.
- **Automatically adjust Desktop font color is on by default**, also if you used SnakeTracker before, unless your saved settings have it off (SnakeTracker Settings > Core settings).

Since 1.0.81 (if you skipped it):
**Icon themes**
- **Icon theme** (SnakeTracker Settings > Core settings, now at the top) changes the icons of files, folders, disks and the Trash. **My icons** brings back the ones you had before, with those you picked yourself, and **Haiku icons** gives the ones the system came with. The [?] says who made the chosen theme. hDesktop 1.4.5 has the same menu, and the two share the choice.
- A theme covers **every kind of text, audio, video and image file**: a kind the theme has no icon of its own for takes the theme's icon for its group.
- **Themes of your own:** a folder in `~/config/settings/IconThemes` with a `theme.info` file appears in the menu. Its pictures can be HVIF, PNG or SVG; HVIF stays sharp in every program.
- **Get themes** downloads the theme package (Nuvola, IcOsX, Gartoon and Kids) from hDesktop's releases on GitHub, shows its SHA-256 checksum next to the expected one, and installs it only when you press Install.
- **Removing SnakeTracker** with a theme chosen puts your own icons ("My icons") back, unless hDesktop 1.4.5 or later stays installed to change them with. An update leaves the theme as it is.

**Desktop icons**
- **Arrange the Desktop automatically.** The Desktop's **Arrange** menu marks the layout last chosen (In Columns or In Rows), and has **Arrange automatically**: the icons are put in that order again when files or disks come and go, an icon is dragged, or the screen changes.

**Desktop names**
- **Automatically adjust Desktop font color:** each name on the Desktop is light or dark according to the wallpaper under it. It is on for someone new to SnakeTracker; if you used SnakeTracker before, switch it on in Core settings.
- **Font Face** (Bold, Italic and Shadow, each switched on or off by itself) and **Font Type** for the names on the Desktop.

**Deskbar Tweaks**
- The "Custom HVIF Icons" tab is now called **Deskbar Tweaks**, and its icons can be SVG or PNG pictures as well as HVIF (which is still preferred).
- **A taller Deskbar header for new users:** it starts 32 pixels taller for someone new to SnakeTracker. Your own setting stays as it is (SnakeTracker Settings > Deskbar Tweaks).

**Tracker**
- **Tracker preferences for new users:** someone new to SnakeTracker starts with "Show folder location in title tab", "Single window navigation", "Show navigator" and "Hide dotfiles" switched on. If you used SnakeTracker before, your settings stay as they are.

**Fixed**
- **No more flashes of a black line between menus.** With rounded menus on Haiku, the menu windows now have no border at all; it was only hidden before, and showed whenever the cover came late.
- **The snake trail stays still while a menu scrolls.** Where a long menu met the one it came from, the trail jumped about with every step. It is left out while the menu scrolls and returns when it stops.
- **Divider lines clear the snake trail.** With "Raised Snake look" off, the lines between groups of menu items ran across the trail. They now stop short of both edges.
- **The Deskbar menu's folders take your folder icon.** With an icon of your own chosen for all folders ("Edit icon" on a folder), Applications, Demos, Desktop applets and Preferences in the Deskbar menu kept the usual one. They show yours now.
- **Query templates keep a chosen icon.** Tracker put its own icon back on that kind of file every time it started, over one from a theme or from "Edit icon".

Since 1.0.80 (if you skipped it):
- **Muted wallpapers give a color too.** With a wallpaper where no color stands out, such as a dark misty picture, "follow wallpaper colors" gave up and the chosen color was used instead. The tint the picture has most of is taken now. A black and white picture still leaves your chosen color.

Since 1.0.79 (if you skipped it):
- **The SVG wallpaper stays put.** With "follow wallpaper colors" on, as it is by default, the SVG wallpaper took the color it is drawn in from itself, and was drawn again in another color every few seconds. It is drawn in your chosen color again (the SnakeTracker color, hDesktop's selector color while hDesktop runs, or the system's selection color). Tracker and the Deskbar can still follow the wallpaper.

Since 1.0.78 (if you skipped it):
**Colors that follow the wallpaper**
- Tracker and the Deskbar take their color from the wallpaper shown, and the Deskbar shows a blurred piece of it behind itself. "Follow wallpaper colors for Deskbar" and "for Tracker" (SnakeTracker Settings > Core settings) are on by default. While hDesktop is running, its own color choice comes first.

**Your own icons**
- **Edit icon** (right-click) takes an HVIF icon, a PNG or SVG picture, another image, or any file that has an icon. "Restore original" puts the old one back.
  - A file, or an ordinary folder: the icon of **every** item of that kind. An HVIF icon is sharp in every program; other pictures are sharp in Tracker, and other programs get a 32 pixel copy.
  - A **link**, a system folder (Home, config, Desktop, queries and so on), a disk, or the home folder's Documents, Downloads, Pictures, Music, Videos, Screenshots, Games, Dev or Development: that one only, in Tracker.
  - The **Trash** (on the Desktop and in the side panel): one icon for empty, one for full.
- **Side panel:** its icons can be sized from 16 to 96 pixels (right-click > Icon size), and each line can have an icon of its own.
- SVG pictures need the `librsvg` package.

**Also new**
- **Hide Trash Icon** in the Desktop's menu takes only the Trash off the Desktop. It starts switched on for someone new to SnakeTracker who has hDesktop installed, as the dock has a Trash of its own; anyone who used SnakeTracker before keeps the Trash on the Desktop.
- **Back up settings and Restore settings** in the SnakeTracker Settings: the settings and your chosen icons in one file. The present ones are kept first, and Tracker and the Deskbar restart. Keys entered for online wallpaper sources are in the file too.
- **Updates in a window.** A newer version is now offered in a window that downloads it, checks its SHA-256 checksum, installs it when you press Install and restarts Tracker and the Deskbar. This works for updates **from** this version on.
- The SnakeTracker Settings window opens large enough for its tabs, with related settings side by side.

Since 1.0.77 (if you skipped it):
- **No more gap in the Deskbar's system tray.** With enough icons to fill more than one row, removing any icon but the last left the tray as tall as before, with empty space under the icons, until the Deskbar was resized. The tray now shrinks to fit at once.

Since 1.0.76 (if you skipped it):
- **Smoother menus on RenkuOS with the compositor on.** A menu's window is now borderless and see-through at its rounded corners, so the corners show what is really behind them instead of a picture taken before the menu opened, and there is no black outline. The thin vertical line that flashed in Tracker's menus is gone with it. With rounded corners on, the menus of other programs are rounded too (when "Snake look in all programs" is on). These menus have no compositor shadow. Now and then a new submenu can still show as an empty outline for one frame: RenkuOS shows a menu's window with its border before the menu is first drawn.
- **With the compositor off, and on Haiku, menus look and work as before.**

Since 1.0.75 (if you skipped it):
- **The 64-bit package loads on RenkuOS again.** 1.0.74's did not: it was built on a newer Haiku and needed symbols that RenkuOS's libbe lacks, so Tracker, the Deskbar and hDesktop did not start there.
- A tray icon's popup menu in the Deskbar has square corners where there is no compositor (from 1.0.74).

Since 1.0.73 (if you skipped it):
- **hDesktop's Tracker menu follows "Raised Snake look for Tracker and Deskbar".** hDesktop (1.0.83 and later) opens Tracker's own menu from the dock's Tracker icon. With that preference off, the menu was still drawn as a pill, because the control look treated every program but Tracker and the Deskbar as always having the look, and the library for Tracker's menus (libtracker) took the look to be on whenever the control look was not loaded. hDesktop is now counted with Tracker and the Deskbar for the preference, and libtracker reads the preference's file itself when the control look is not loaded in the program.

Since 1.0.72 (if you skipped it):
- **Tracker and the Deskbar have the Snake look even when the system's control look is the default.** The pill menus and the snake trail that starts at the header (the Deskbar's leaf menu, Recent folders, the menus Tracker opens) came from the Snake control look, so they were plain Haiku menus when Appearance had the default look chosen. Tracker and the Deskbar now load the Snake control look themselves, for their own menus only, when the system's is another one; other programs keep the system's look (choose Snake in Appearance to have it in every program). Nothing is loaded when "Raised Snake look for Tracker and Deskbar" is off or when the Snake control look is not installed.

Since 1.0.71 (if you skipped it):
- **hDesktop's Tracker menu is drawn in SnakeTracker's look.** hDesktop 1.0.81 and later opens Tracker's own menu from the dock icon. With SnakeTracker installed that menu now has SnakeTracker's colours, text and rounded corners, and follows hDesktop's own Use System Colors setting. SnakeTracker takes hDesktop as a program that hands over the screen behind its popup menus (as Cricket does), and a menu made of Tracker's own items inside any other program is drawn as Tracker's own menus are, not as another program's stock menu (dark pill, for a dark theme). Other programs are as before.

Since 1.0.70 (if you skipped it):
- **The daily clean-up of the online wallpapers no longer deletes the picture that is the wallpaper.** Each online source keeps its newest 14 pictures, and the older ones are deleted when the day's pictures are fetched. A wallpaper that was set days ago (with the rotation off, or a long interval) fell out of the newest 14 and was deleted while it was still the Desktop's background. Tracker kept showing it from memory, but a Tracker restart left the Desktop empty, and programs that read the background setting (hDesktop's dock draws its slice of it) found no file and showed the plain desktop colour. The clean-up now leaves any picture that the Desktop's background setting names, on any workspace.

Since 1.0.69 (if you skipped it):
- **ProcessController's menu keeps the raised look when "Enable rounded corners on Tracker" is on.** The menu of a program in the Deskbar's tray, such as ProcessController's list of programs and its Memory usage and Threads and CPU usage menus, is a popup menu of another program. SnakeTracker draws such a menu in the raised pill look, and with the rounded corners setting on it also asked for a picture of the screen behind the menu, to round the menu's own corners. Only a program that hands such pictures over (Cricket) has one, so ProcessController's menu got Haiku's flat highlight instead, and the raised look only showed with the setting off, the wrong way round. A program that does not hand over pictures now keeps the pill, with square corners, whatever the setting is. Programs that do hand them over are as before.

Since 1.0.68 (if you skipped it):
- **SnakeTracker's own settings are in a file of their own, so other programs stop printing "unknown command".** SnakeTracker kept its settings (the snake look and trail, the colour, the side panel, the corners, and Hide desktop icons) in Tracker's `TrackerSettings` file. Haiku's own library for Tracker, which every program that has a file open or save panel loads, reads that file too and printed a line "unknown command" in its terminal for each setting it did not know, thirteen of them every time the program started. They are now in `~/config/settings/Tracker/SnakeSettings`, and `TrackerSettings` has only the settings Haiku knows. The first time 1.0.68 starts it takes your settings over from the old file, so nothing has to be set again. Going back to an older SnakeTracker would find no settings of its own and use the defaults.

Since 1.0.67 (if you skipped it):
- **"Next wallpaper" changes the picture at once.** It used to wait for the day's picture lists of every online source that had not been fetched yet, so when one of them was slow or down (picsum.photos did not answer for a minute or more) nothing seemed to happen. It now takes a picture that is already on the computer (the folders you chose, and the pictures kept from earlier days) right away, and fetches the day's pictures afterwards, for the next time. With nothing kept yet, it fetches first, as before.
- **A change in the Wallpaper tab of the SnakeTracker Settings no longer freezes the window (64-bit package of 1.0.66).** The window asks the server for its build number before it tells it about a change. In the 64-bit 1.0.66 package the window still had the number of 1.0.65 (the part of the build that holds it was not made again after the version changed), so it took the server for an old one and restarted it at every click, which held the window for several seconds each time. The build is now made again whenever the version changes, and the package has the right number. The 32-bit 1.0.66 package was not affected.

Since 1.0.66 (if you skipped it):
- **The side panel keeps up with the folders.** A folder you make, delete or move (to the Trash, or to another folder) under a folder that is open in the side panel shows up there (or goes) a moment later; it used to stay as it was until the panel was closed and opened again. The folders you had opened stay open, a folder that is closed is read again when you open it, and the folder the window shows stays selected.

Since 1.0.65 (if you skipped it):
- **A click on a window under its program's tab in the Deskbar minimizes it or brings it back.** In an expanded tab, a click on the window that is in front minimizes it; a click on any other window brings it to the front (and restores it if it was minimized). Control+click still minimizes in any case.

Since 1.0.64 (if you skipped it):
- **The Deskbar's menu has its rounded corners as soon as it opens.** The square outline that the window system draws round a menu was covered by four thin windows put round the menu's window as it was drawn the first time; the menu is moved into its place just after that, so the strips were put where it no longer was, and stayed away until the pointer moved over the menu and it was drawn again. The strips are now put again a moment after the menu opens, wherever it ended up, without drawing the menu a second time (so there is nothing to flicker).
- **A program can have the rounded popup menus too.** Cricket for Haiku (0.0.77 and later) hands over the part of the screen behind each popup menu before it opens, and SnakeTracker draws the menu as a rounded pill, as Tracker's own. It needs "Snake look in all programs" and "Rounded corners" in the SnakeTracker Settings to be on, and the program started after SnakeTracker was installed. Other programs' menus are as before (the pill look, with square corners).

Since 1.0.63 (if you skipped it):
- **Programs you choose can be kept out of the Deskbar's list.** Put the signature of a program on a line of its own in the file `~/config/settings/deskbar/hidden_apps` (for example `application/x-vnd.Be-SYS.SleepWalker`) and the Deskbar shows no tab for it. Empty lines and lines starting with # are ignored, and capital letters do not matter. The program is not changed in any way: it keeps running and keeps its normal flags, so it can still do things such as run commands when the computer shuts down (marking it a background application, the other way to hide it, would have it closed at shutdown like the system's servers). The file is read when a program starts, so restart the Deskbar (or the program) after you change it.

Since 1.0.62 (if you skipped it):
- **The SnakeTracker Settings window fits small screens.** Every tab scrolls when the window is too short for it, and the window is never made taller than the screen (a Wallpaper tab that was about 700 pixels high did not fit a 768-pixel-high screen with the Deskbar).
- **A shorter Wallpaper tab.** The folders are in a box of their own ("Wallpaper folders") that shows two or three folders and scrolls for more, with Add folder... and Remove beside it. The internet sources are in two columns, the menus are in pairs (Change every and Order, Workspaces and Placement, Transition and Effect), and Next wallpaper is on the same row as the picture's credit.
- **A key field only for the sources that need it.** The boxes for the keys of Flickr, Unsplash, Pexels and Pixabay show up when you switch that source on, with the name of the source ("Flickr key:"), and go away when you switch it off. The keys you typed are kept.
- **A shorter Custom HVIF Icons tab.** The file name and its buttons are beside the picture of the header, each slider has its label on its row, and the two position menus are on one row.

Since 1.0.61 (if you skipped it):
- **SnakeTracker Settings.** One window, "SnakeTracker Settings...", in the Desktop's menu, with a tab for each part of SnakeTracker. It replaces the two items SnakeTracker Wallpaper... and SnakeTracker Workspaces..., and the SnakeTracker pane of Tracker's preferences (which is gone; Tracker's preferences have Desktop, Windows, Volume icons and Disk mount as they did before).
  - **Core settings:** the same options the SnakeTracker pane had (raised look, snake trail, flat selector, scroll bar arrows, rounded corners, system colors, all programs, the SnakeTracker color, restart), with Defaults and Revert. They apply at once.
  - **Wallpaper:** the wallpaper window, as it was.
  - **Workspaces:** the transition and the effect when you go to another workspace.
  - **Custom HVIF Icons:** see below.
- **A header icon of your own, bigger or smaller, and where you want it.** The Custom HVIF Icons tab has what the Deskbar menu's "Change header icon..." had (which is gone from the Deskbar's menu): choose an HVIF file or go back to the snake. It also sets how much taller the Deskbar's header is (up to 64 pixels, and the icon grows with it, to fill it), how much of the header the icon fills (30 to 100 percent), and where it sits across (left, center, right) and up and down (top, center, bottom). The Deskbar follows at once. The taller header is for a Deskbar at the side of the screen.
- **An icon of your own for Tracker.** The same tab can give Tracker another icon (an HVIF file). The Deskbar shows it for Tracker's tab, and hDesktop's dock does for Tracker's icon (hDesktop 1.0.74; the dock changes it as soon as you choose it).
- **SnakeTracker's fall back to Haiku's own Tracker and Deskbar does not mistake a second copy for a failure.** If Tracker or the Deskbar is running already (you started it yourself, say), the server's own start of it is refused, and that used to count as ours failing to start, with the message that Haiku's own were running instead. Only a program that can not be loaded, or dies at once, counts now.
- **Closing the Settings window does not start the server over.** It used to, when the server was of another build than the Tracker (after an update), and that held up Tracker quitting and left the desktop black for a while.

Since 1.0.60 (if you skipped it):
- **If SnakeTracker's Tracker or Deskbar can not start, Haiku's own take their place.** After a Haiku update that SnakeTracker does not fit (as with hrev60299_6 before 1.0.59), they could fail to load, and the desktop was left with no Tracker and no Deskbar at all: the server that keeps them running gave up after a minute. Now, when ours fail to start three times in a row (or can't be loaded at all when the computer has started), the server starts Haiku's own Tracker and Deskbar and keeps those running, and tells you once what happened and why. It tries ours again the next time you start the computer, or after you update SnakeTracker. A Tracker that ran for a while and then crashed is not counted as one that can't start.

Since 1.0.59 (if you skipped it):
- **Works with the latest Haiku nightly (hrev60299_6 and later).** With that update, Tracker and the Deskbar did not start at all: Haiku changed a private class of its own, `JobQueue`, which SnakeTracker used to make thumbnails, and SnakeTracker's library could not be loaded any more. The thumbnails now have a small job queue of their own that does not depend on Haiku's private classes, so a change like that can't stop Tracker from starting again. Thumbnails of images are made as before.

Since 1.0.58 (if you skipped it):
- **The Workspaces program's tray item shows with the raised Snake look.** With "Live in the Deskbar" on in Workspaces, its little picture of the workspaces was not drawn at all when the raised look was on (the Deskbar's lavender panel was painted over it). It is drawn now.
- **The Deskbar is laid out again when you move it.** Moving the Deskbar to the top or the bottom of the screen and back left every tray item in one row, so the Workspaces item sat on top of the clock and the other icons. The tray now takes the width of its new place first and the items are put in their rows after that.
- **Switching the raised Snake look on or off while the Deskbar runs changes all of it.** The header, the clock and the panels used to be left half in the old look (dark header, white clock text on a lavender panel); now they take the new colors at once and the tray is laid out again.

Since 1.0.57 (if you skipped it):
- **SnakeTracker Workspaces...** is a new item of the Desktop's menu, under SnakeTracker Wallpaper. It opens a window with the same Transition (none, half a second, one second, two seconds) and Effect (fade, wipe, slide, circle reveal) choices as the wallpaper's. When you go to another workspace (with the Workspaces preferences, the Deskbar or hDesktop's workspace widget) and the two workspaces show different wallpapers, the wallpaper changes with that effect. Only the wallpaper takes part: windows and icons still change at once, because Haiku switches them before Tracker is told. It is off by default (None), and hDesktop's dock follows the same transition (hDesktop 1.0.73).

Since 1.0.56 (if you skipped it):
- **A Deskbar at the right of the screen opens all of its menus to the left,** with their chevrons on the left, pointing left (the way hDeskbar does it). Recent folders, Recent documents, Mount, Shutdown and every folder below them used to go to the right over the Deskbar when they fitted there; now the whole chain goes left, and the picture of the screen behind each menu follows.
- **Change header icon...** is a new item of the Deskbar's menu, under About this system. A small window shows the header's current icon (the built-in snake by default); **Choose file...** takes an HVIF vector icon of your own, which replaces the snake in the header at once and stays after a restart (a copy is kept in `~/config/settings/deskbar/header_icon.hvif`); **Use default** brings the snake back.
- **Wallpaper effects:** the wallpaper change has three more effects besides the fade (wipe, slide and circle reveal, in the SnakeTracker Wallpaper window), and hDesktop's dock is told when one starts, so the dock's own wallpaper changes in step with the desktop's.
- **Deep folder menus keep the snake look.** Browsing through many nested folder menus (a chain that turned left at the edge of the screen) could fall back to the stock dark menu; the picture of the screen behind each submenu is now taken on the side BMenu really puts it.
- **Fixes to the trail where menus join:** the seam between a menu and its submenu follows the shading of the lit row instead of showing as a lighter vertical line; the Deskbar's main menu no longer has a line that sticks out past its rounded bottom corner; a small spike where the trail bar met a lower row is gone, and that corner is rounded like the others; the main menu sits 2 pixels lower, which suits the trail better.
- **The program headers of the Deskbar have a plain round end** instead of a dark crescent behind the icon.
- **The Deskbar blink tooltip of the rounded corners option is gone:** the blink was fixed in 1.0.55.

Since 1.0.55 (if you skipped it):
- **SnakeTracker Wallpaper.** A new item in the Desktop's menu, under Hide Desktop Icons, opens a window that changes the wallpaper for you. It uses Haiku's own wallpaper setting (the one the Backgrounds preferences write), so Backgrounds and stock Tracker still work with it.
  - **Your own pictures:** pick folders (the folders in them count too; you can drop a folder on the window). Change every minute up to once a day, in random order or one after another, the same picture on all workspaces or a different one on each, and keep your placement or choose Scale to fit, Center or Tile.
  - **Pictures from the internet,** fetched once a day and kept (two weeks of each): Bing, Wikimedia Commons, Wallhaven (the most popular of the day, safe for work) and Picsum need no key; the Art Institute of Chicago brings public-domain paintings; Flickr, Unsplash, Pexels and Pixabay need a free key of your own, which you enter in the window. The title and the credit of a picture are shown in the window. Every picture of every ticked source and folder is equally likely.
  - **A fade between pictures:** none, or half a second, one or two seconds. It works for any change of wallpaper, the Backgrounds preferences included.
  - **An SVG wallpaper in the accent color:** it replaces the pictures. Waves, Bubbles and Bands come with it, or choose an SVG file of your own that uses `{accent}`, `{light}`, `{lighter}`, `{dark}`, `{darker}`, `{analog1}`, `{analog2}` and `{complement}` for its colors. It is drawn again, with a fade if you chose one, whenever the accent color changes (the SnakeTracker color of the Tracker preferences, hDesktop's Selector Color, or Haiku's selection color). It needs the `librsvg` package, which the SnakeTracker package does not require: install it from HaikuDepot to use this.
- **The Deskbar's rounded corners no longer make it blink.** The Deskbar used to hide for a moment to take a picture of the screen behind its corners (when a program started or quit, when you changed workspace, after a wallpaper change). It now asks Tracker, which knows exactly what its wallpaper is under each corner, and never hides. (A window dragged behind a corner no longer shows through it; the wallpaper does.) If Tracker can't answer, the old way is used.
- **SnakeTracker tells you when it was updated.** The server notices that the installed package changed and asks whether Tracker, the Deskbar and the server may be restarted now, so that the new version is the one that runs (open Tracker windows close). Later leaves it; `~/config/settings/snaketracker_no_update_ask` turns the question off. The version you update from does not have this yet, so after that one update restart Tracker and the Deskbar (ProcessController) yourself.
- **After an update the wallpaper settings no longer need a restart of the computer:** the settings window checks that the server is the one of its own build, and restarts it when it is not.
- **The Deskbar's rounded corners option** says in its help that the Deskbar can blink once when it first draws its corners.
- **If a download does not work,** `~/config/settings/snaketracker_wallpaper_debug` (an empty file) makes the server and the window write what they do to `snaketracker_wallpaper.log` in the same folder.

Since 1.0.54 (if you skipped it):
- **The snake in the Deskbar's header grows with the program icons.** When you make the tab icons larger with the slider in the Deskbar preferences, the header's snake follows (8 pixels larger than they are, and never smaller than 24), and it is redrawn from the vector icon at the new size. At the default size it is as before.

Since 1.0.53 (if you skipped it):
- **The Deskbar no longer flashes when a program starts or quits, or when you change workspace.** The rounded corners need a picture of the screen behind them, and it used to be taken by hiding the Deskbar for a moment each time its size changed. Now the few pixels where a growing Deskbar's new corners will be are taken just before it grows, and the strips of screen along its four sides are kept for each workspace (up to four) and reused, so a program leaving or a return to a workspace takes no new picture. The Deskbar is hidden only when no kept strip reaches a corner (the first time on a workspace, or when the screen changes); the strips are taken again then, so they don't go stale. Only those few pixels are taken, not the screen.
- **Rounded corners for the Deskbar have their own setting.** Tracker preferences > SnakeTracker has **Enable rounded corners on Deskbar** next to **Enable rounded corners on Tracker** (which was "on Tracker & Deskbar" and now rounds the menus). Both need the raised Snake look.
- **The snake is in the Deskbar's header** instead of the leaf: the same picture, size (24 pixels) and place (the middle of the header) as hDeskbar's.
- **A margin under the last row of an expanded Deskbar** (6 pixels, in the raised look), so the bar's bottom is not tight against its last program.
- **A Deskbar that hangs from the top of the screen is square at the bottom corner that is on the side of the screen's edge.**
- **The package says "restart", not "log out and in"**, in its description and README: Haiku has no logging out.

Since 1.0.52 (if you skipped it):
- **The Flat menu selector option is greyed out while the Raised Snake look is on.** The option takes away the light top edge and dark bottom edge of a selector in the plain look (without the raised look). The raised look shades the selector itself, so with it on the option changed nothing you could see. It is now disabled then, in the SnakeTracker pane of Tracker preferences, and keeps its value for when the raised look is turned off; with the raised look off, it is available as before.

Since 1.0.51 (if you skipped it):
- **The Deskbar's own window has rounded corners.** Every corner of the bar that is not a corner of the screen is round, in all six places the Deskbar can sit (top, bottom, and the four corners, expanded or not). The window system's square border is gone from the Deskbar: its window is made without one, and thin lines along the sides draw the outline in its place, round at the corners, and along the sides at the edge of the screen too. A small picture of the screen behind each corner is taken while the bar is hidden for a moment (a fraction of a second, when the bar starts or its size or place changes; it can blink then), so the wallpaper, or a window, shows through the corners. With **Enable rounded corners** off the corners are square, with the same outline. It follows the Raised Snake look and rounded corners settings.
- **The program tabs of a vertical Deskbar run to the edge of the window.** The header of each program, the dark box under it with its windows, and the row you point at are straight at the end that faces the edge of the screen and round at the other; with the Deskbar on the left they are the other way round. The tab has a soft shade along its bottom like the leaf's block, and its chevron is a darker shade of the tab's color. A horizontal Deskbar keeps its pill tabs.
- **The window menus of a Deskbar at the bottom of the screen are in the snake look.** A menu that opens upward from a tab (the list of a program's windows, and "No windows") had the picture of the screen behind it taken for a menu that opens downward: a tall menu showed the window system's square frame along its top, and a short one was drawn in the stock look. The picture is taken in the right place now.
- **The SnakeTracker pane of Tracker preferences says more.** The options are named **Raised Snake look for Tracker and Deskbar**, **Enable rounded corners on Tracker & Deskbar** and **Snake look in all programs & menus**; the **[?]** help of the first, the rounded corners and the all programs options is rewritten, and the rounded corners option is greyed out while the Raised Snake look is off (it keeps its value for when the look is back on).

Since 1.0.50 (if you skipped it):
- **Rounded corners are on by default, and the menus really look see-through.** The thin dark square frame the window system draws round a menu is no longer visible: it is covered with the part of the screen behind the menu (four borderless one-pixel windows over its sides), so the rounded corners show the wallpaper, or the window, behind them. It follows the menu as it scrolls and as submenus open and close; where a submenu or the Deskbar joins a menu, the strips stop short and the seam is left as it was. A menu as tall as the screen is handled too. If you had turned **Enable rounded corners on Tracker** off, it stays off.
- **The menus in a Tracker window's menu bar have the snake look with rounded corners.** File, Window and the others (and their submenus) were drawn in Haiku's stock look with raised trails when rounded corners were on; they now have the accent color, the raised look and the rounded corners like every other Tracker menu.
- **The Deskbar's menus have rounded corners too, with no frame.** A menu that hangs flush from the Deskbar's bar (a horizontal Deskbar at the top or bottom of the screen) is square at its far corners, so it no longer shows the bar's own border line behind a rounded corner.
- **Your Tracker settings survive a restart of the desktop.** When Haiku's own Tracker was stopped to make way for SnakeTracker's (at start-up, and on every restart by name), it saved the settings file with only the settings it knows, and all the SnakeTracker settings, and Hide Desktop Icons, were lost. The server now keeps the file while it swaps them and puts it back.
- **Small fixes.** The black corner pixel where a submenu's border meets its parent's is covered. A long run of browsing through deeply nested folders no longer throws away the picture of the first menu (which, once it was gone, made menus fall back to the stock look).

Since 1.0.49 (if you skipped it):
- **Hide Desktop Icons.** A new item in the Desktop's menu, under "Mini icon view" (shortcut Alt+3), hides every icon on the Desktop and puts a check mark on the item; choose it again to bring them back. The wallpaper and the Desktop's menu stay as they are. While the icons are hidden they cannot be clicked, selected (with the pointer or Select all) or reached with the arrow keys, so a hidden file can't be acted on by accident, and each icon keeps its place for when they come back. The choice is kept in Tracker's settings (`HideDesktopIcons`), so it holds after a restart. A file you create on the Desktop while the icons are hidden stays out of sight until they are shown again.
- **Arrange the Desktop's icons in columns or in rows.** A new **Arrange** item in the Desktop's menu, under Hide Desktop Icons, opens **In Columns** and **In Rows**. In Columns puts the icons down the left side, one column after another; In Rows puts them across the top, one row after another. They go in the order the Desktop is sorted in, starting at the top left, and, while hDesktop is running, a cell and a half is left clear along the bottom edge, where its dock would cover the labels (without hDesktop the icons use the whole height). It happens once, when you choose it: nothing arranges the icons again by itself, and a new file or folder is placed where it was before. The icons keep their places, so the arrangement is there after a restart. The two items are greyed out while the icons are hidden.

Since 1.0.48 (if you skipped it):
- **SnakeTracker tells you when there is a newer version.** About half a minute after the desktop starts, the SnakeTracker server looks at the version number in the repository on GitHub; if it is newer than the one installed, a window says so and offers to open the GitHub page to download it. It does nothing when there is no connection. To turn it off, create an empty file `~/config/settings/snaketracker_no_update_check`. The package now needs the `curl` package (the check is done with libcurl). The version number comes from the new `VERSION` file, which the build also takes the package's version from.
- **Restarting Tracker or Deskbar brings back SnakeTracker.** ProcessController's Restart items, and the Deskbar when it starts Tracker again, ask the system for "the" Tracker by its name, and what the system started could be Haiku's own Tracker or Deskbar (the launch daemon may still have the system's definition, and the two had the same version). The SnakeTracker server now watches for that: when Haiku's own Tracker or Deskbar is started, it is replaced by SnakeTracker's. The two are also numbered one step above Haiku's, so a lookup by name prefers them.
- **ProcessController's menus and hDesktop's CPU graph menu are in the SnakeTracker color again.** Since 1.0.44 they were drawn in Haiku's own colors to keep the trail unbroken; they now have the pill in the SnakeTracker color like every other menu. The columns of numbers in its memory, thread and CPU rows are in the pill's colors too, not boxes of Haiku's own.

Since 1.0.47 (if you skipped it):
- **The separator lines of an add-on's menu items are in the snake look.** An add-on that fills a menu (TrackRunner, for one) adds plain Haiku separators, which showed as the bulky dark stock line. They are replaced by the snake separator, in Tracker's menus and in the right-click popup menus.

Since 1.0.46 (if you skipped it):
- **A menu an add-on puts in a window's menu bar has the snake look.** TrackRunner's menu in a Tracker window's menu bar (and its submenus) was still drawn in the stock look. It is a plain Haiku menu, and Tracker's own menus tell the snake look when they open while a plain one does not, so a plain add-on menu is now replaced by one of Tracker's own, with its items moved over.

Since 1.0.45 (if you skipped it):
- **Menus that a Tracker add-on adds items to keep the snake look.** An add-on that fills a menu (TrackRunner, for one, adds a TrackRunner entry to the File menu and the desktop's menu) adds plain Haiku menu items, and the snake look is given only to a menu whose items it can all draw. Those menus were drawn in the stock look, while their submenus had the snake one. The add-on's items are now replaced by snake ones with the same label, action, shortcut and state, and the add-on's submenus are gone through in turn.

Since 1.0.44 (if you skipped it):
- **The side panel's right-click menu is in the snake look.** The menu that hides the Trash, removes a favorite and the like has the pill shape and colors now.
- **Long menus scroll with less work.** Scrolling a submenu redraws only the rows that changed, about three times less CPU than before.
- **Guards against runaway redraws.** A menu that kept being moved or redrawn could keep a thread busy until the menu closed; this is now rate limited, and the timers that re-checked a menu's frame are no longer left running. To see if a guard ever trips, create an empty file `~/config/settings/snake_debug`; it is then logged to `snake_debug.log` in the same folder.
- **Tracker preferences open again after being closed.** The preferences window was only hidden when closed, so the next open found it hidden and did nothing.
- **ProcessController's menus have an unbroken trail.** Its menus use Haiku's own colors, so the snake trail no longer breaks across its Memory usage row.

Since 1.0.43 (if you skipped it):
- **The menus of every program have the snake look.** Programs that use Haiku's own menus (StyledEdit, Terminal and the like) get the pill look now: a panel in the SnakeTracker color, with the lit row raised and the snake trail joining the submenus. The menus have square corners, and menu bars and programs that draw their own menus (Qt, GTK and others) are not changed. It is on by default; turn it off with **Snake look in all programs** in Tracker preferences > SnakeTracker. A program takes the new look when it is opened.
- **The colors follow the SnakeTracker preferences.** Other programs' menus use the SnakeTracker color, or Haiku's own colors when **Use system colors for Tracker** is on. The text of a stock menu item can't be changed, so the panel suits it: a light tint of the color on a light theme, a dark shade of it on a dark one.
- **The menus of the Deskbar's tray icons have it too.** The popup an icon opens (the network icon, ProcessController, the clock and the like) is drawn in the pill look, without any change to those programs.
- **ProcessController's menus have no arrows.** Every row of them opens a list, and an arrow on each only crowded the usage bars. The rows still open as before.

Since 1.0.42 (if you skipped it):
- **The side panel's selected pill is drawn whole when the window is activated.** Its colour is paler in a window that is not the active one, and only the part of the line that was uncovered was drawn again, which left the end of the pill in the other colour.

Since 1.0.41 (if you skipped it):
- **Submenus open beside their parent, not over it.** They are no longer slid 16 pixels over the parent, which removes most of the artifacts the overlap caused (the stray black vertical line among them). A submenu is lifted a pixel or two so its first row lines up with the parent's, and the parent's black border runs on into the submenu's top and bottom lines. The arrows on the parent's rows that lie beside the open submenu are not drawn (they come back when it closes), so there is no half arrow at its edge.
- **Menus that show their frame occasionally no longer do.** The redraws that were meant to put right a menu whose border strip could not be placed never ran, because they looked for the menu in the wrong place. They run now, a menu is looked at once more a moment after it opens, a hide that arrives late can no longer take down a strip placed for the next menu, and a submenu no longer trusts a parent position saved from an earlier opening.
- **The scroll tabs of long menus are in the snake look.** The top and bottom tabs of a menu taller than the screen are the pill's colour, with an arrow in the trail's colour that dims when there is nothing more to scroll that way.
- **The Attributes menu of Tracker's windows is in the snake look.** It only shows in List view, and it and its file-type submenus were left out of the last update.
- **Rounded corners:** the corner of a menu that faces an open submenu is square where the submenu reaches it, so no backdrop shows between the two; and the mouse pointer no longer leaves a white speck in the corner of a menu (some drivers draw the pointer into the screen, so it was in the captured picture).

Since 1.0.40 (if you skipped it):
- **A SnakeTracker pane in Tracker preferences.** All of SnakeTracker's options moved from the Windows pane to a pane of their own, which has a **[?]** beside each option that explains it when the pointer rests on it. New in it:
  - **Enable rounded corners on Tracker** (off by default). The menus' own corners are square now, so Haiku's black window outline fits round them; with this on they are rounded and the outline shows as a square frame round the menu.
  - **Use system colors for Deskbar** and **Use system colors for Tracker.** On, that program takes the colors of Haiku's Appearance preferences (menu background and selection) in place of the SnakeTracker color.
  - A larger color square, and a **Restart SnakeTracker** button that restarts Tracker and the Deskbar so every setting takes effect.
  - The selected pane in the preferences window's list is a raised pill in the SnakeTracker color.
- **The snake trail stays when the custom look is off.** With **Snake look for Tracker and Deskbar** off, the menus keep Haiku's background and still show the connected trail.
- **Menus are square, with the lit rows and the trail rounded and raised.** The File and Window menus of Tracker's windows have the snake look too.
- **The Deskbar's app list is raised.** Each app's header is a raised pill that fades into the panel like the leaf's block, with a soft shadow under the box of windows, and the tab tool tips are in the pill look. The window menu of an app opens in the snake look also when its windows are listed in the Deskbar.

Since 1.0.39 (if you skipped it):
- **A preference to turn off the custom look of Tracker and the Deskbar.** In Tracker preferences > Windows, **Snake look for Tracker and Deskbar** (on by default). Turn it off and Tracker's and the Deskbar's menus, the Deskbar's panel and the menu bar titles are drawn the way Haiku draws them, while the buttons, scroll bars, check boxes and the rest of the Snake control look stay. hDesktop follows the preference too: with it off, the dock's Tracker menu is the plain menu. The menus change at once; the Deskbar's panel after it is restarted.
- **Right-clicking a folder no longer flashes the stock menu first.** The "Move to Trash" item was a stock item, which made the whole menu ineligible for the pill look until it was drawn again; it is a Snake item now.
- **Big folders are quicker to browse.** A folder with hundreds of entries (`/bin`) made every redraw of its menu work on every pixel of it, and ask about every item again. A redraw now touches only the lit row and its surroundings, the answers about a menu's items are remembered, and moving the pointer redraws only the rows that change.

Since 1.0.38 (if you skipped it):
- **Menus open without the delay on slow graphics hardware.** The pill menus need the picture of the screen behind them (a window is a rectangle, so the round corners show what lies under the menu). It was taken of the whole screen each time a menu chain opened, which took close to a second on some hardware. Each menu level now captures only the part of the screen it covers, just before it opens, so the cost is a small fraction of that and does not grow with the screen's size.

Since 1.0.37 (if you skipped it):
- **The colour setting is called "SnakeTracker color" and shows what you picked.** In Tracker preferences > Windows, the setting that was called "Menu selector color" is now "SnakeTracker color", with a small square beside it that shows the colour you have chosen; it changes as you move the sliders and goes back when you press Revert or Defaults.

Since 1.0.36 (if you skipped it):
- **The window menu of every program is a pill.** The menu that opens on a program in the Deskbar's list (its windows, then Hide all, Show all and Close all) was a pill only for programs whose windows are listed in the Deskbar itself; where a window shows in the menu (Terminal, for one), the menu kept the default dark look. It is a pill in every layout now, including the mini Deskbar, where the list of programs is itself a menu: that list is a lavender pill with the programs' pills in it, and the window menu opens beside it as a pill.
- **The Deskbar's menu joins the leaf block when the Deskbar runs across the screen.** At the top or the bottom of the screen the snake's bar of the leaf menu runs into the leaf's block: the border between them is covered along the bar, the block's edge is open there, and the menu's corner on the bar's side is square.

Since 1.0.35 (if you skipped it):
- **The Deskbar is drawn in the pill look too.** The whole Deskbar is one lavender panel, in every layout (vertical on either side, horizontal at the top or the bottom, expanded or mini). The leaf sits on a block in the selector colour, rounded and shaded like a raised bar and fading gently towards the panel's colour, and the snake runs straight into it from the menu, with no seam. Each program in the list has a lit pill for a header, and its windows sit in a dark rounded box under it; the tray and the clock sit on the lavender with dark text. The window menu of a program (Hide all, Show all, Close all) is a pill as well. The Deskbar's own menu is lifted to line up with the block. Tray icons that draw their own background keep it.

Since 1.0.34 (if you skipped it):
- **Menus are one solid pill per level, with the snake trail running through them.** The Desktop's right-click menu and the Deskbar's menu (the leaf menu) are drawn as a light rounded pill for each level, in a tint of the selector colour with dark text, and the trail is one connected snake from the Deskbar or the Desktop through every submenu, bending with the same radius as the pill's round ends. The trail is shaded like a round bar lit from the top left, so it looks raised. Each submenu opens 16 pixels over its parent, which covers the parent's arrow and keeps the trail unbroken, and lines up with the parent's row. An arrow that the trail passes through is not drawn; arrows on the other side stay. Beside the Deskbar the menu's corner against it is square and the trail runs into the leaf. Menus in other programs, and menu bars, are not changed.

Since 1.0.33 (if you skipped it):
- **No more "Bash is waiting to quit" when you restart or shut down.** The start-up job that hands Tracker and Deskbar over to these builds was a shell script, which the system registers as an application called "Bash" and asks to quit at shutdown, and a script cannot answer. It waited out the system's 3 second limit each time. It is now a small background server, `snaketracker_server` (in `/boot/system/servers`), that starts with the desktop like the other system servers, does the same work (hands Tracker and Deskbar over if the launch daemon would start the system's, and starts them again if one crashes) and answers the system when it asks it to quit. If the launch daemon already starts these builds, it does nothing. The server has an icon of its own: the smiling snake, with human teeth, surfing on a red board with its tail wrapped round a globe.

Since 1.0.32 (if you skipped it):
- **Buttons in Qt programs look right.** In programs written with Qt (Cricket's Qt version, the Qt6 Configurator and the like), the buttons showed vertical stripes across their top half. Qt draws each button on an off-screen picture and puts it on the window with its see-through parts respected, and the control look left parts of the button see-through. The button's gloss, its side caps and the pressed column title are now drawn so that the button stays solid. Nothing changes in programs that draw buttons the usual Haiku way: the buttons look the same there.

Since 1.0.31 (if you skipped it):
- **A side panel in folder windows.** Every folder window has a panel at its left, with a splitter you can drag: your favourite folders and a tree that opens folder by folder. It is on by default; **Window > Side panel** turns it off or on (windows opened later follow your choice). It is not in the Desktop, Trash or query windows, or in Open and Save dialogs. The folder the window shows is kept selected, with the same light pill as selected files, and clicking a folder shows it in the same window.
  - **Favorites.** The panel starts with Home, Desktop and Downloads. Drag a folder from the file view onto the panel to add it, or right-click any folder and choose **Add to favorites**; right-click a favourite for **Remove from favorites**, **Move up**, **Move down** and **Open in new window** (always a window of its own, even where the folder is already open). The list is one file, `~/config/settings/Tracker/SnakeFavorites`, a folder to a line.
  - **Disks.** A mounted disk, a USB stick for instance, shows up under the favourites when it is mounted and goes when it is unmounted, without restarting Tracker. The boot disk, the package volumes (`system`, `config`) and Haiku's virtual file systems are never listed. **Unmount** is in the right-click menu of a disk's top folder only, never for those.
  - **Trash.** A Trash line shows whether the Trash is full or empty and follows it. Clicking it shows the Trash in the window; its right-click menu has **Empty Trash** and **Hide Trash**, and right-clicking the empty space in the panel has **Show Trash** or **Hide Trash**.
- **Icons keep themselves in order.** In icon and mini icon view the icons are put in sorted order on the grid when you choose the view or another icon size, when the window opens or shows another folder, when the window is resized (they run on to fit the new width), and shortly after a file or folder is made, deleted, renamed or moved in or out of the folder, or icons are dropped in the window. It waits until you stop typing a name or dragging, keeps your selection and your place in the window, and leaves list view and the Desktop alone. Your own placements of icons do not stay.
- **Dragging over folders.** The pill that marks the folder under the cursor no longer leaves its ends behind when the cursor moves on.
- **The Deskbar's trail starts halfway up the leaf bar**, where it meets the bar's own colour, and the edge between the menu and the Deskbar is covered from there, so the purple runs through unbroken.

Since 1.0.30 (if you skipped it):
- **Icons of its own.** The Tracker in this package has an icon of its own, a smiling yellow snake coiled up with its head raised, and the Deskbar has one too: the same snake peeking up from behind a wooden desk, in thin round glasses, with a grin and half-open eyes. They are the icons you see for the two programs wherever Haiku shows them (a Tracker window listing `/system/apps/SnakeTracker`, the Deskbar's team list). Both are vector icons and stay sharp at any size. The Deskbar's leaf button and the stock Tracker and Deskbar are unchanged.

Since 1.0.29 (if you skipped it):
- **Selected files are a pill.** In Tracker windows and on the Desktop, the name of a selected file sits on a pill in a light tint of the selector colour, with dark text on it, in place of the stark reversed (white) box. In a window that is not active it is a more muted pill. It works in list, icon and mini icon views, and while you drag a selection. The other columns of the row keep their normal text colour.
- **Renaming a file uses the same pill.** The edit box has no border and no white background: it is the pill's colour with dark text, and the selected text is a deeper tint of the accent instead of an inverted block. The pill follows the box as the name gets longer or shorter, and leaves nothing behind when you stop editing, in windows and on the Desktop. Over a wallpaper nothing is erased behind the pill.
- **The lines between menu items are thin pills.** In Tracker's and the Deskbar's menus (the Be menu, the Desktop and window context menus, Mount, New and the like) the separator is a line about a pixel and a half thick with rounded ends, tinted a little towards the selector colour, and fading out at both ends. It follows light and dark themes, the same on the Desktop as in a window. Menus in other programs keep the stock lines: Haiku draws those itself.
- **Check marks in Tracker's menus** are a smaller copy of the check box's mark: a curved stroke in the selector colour (brighter on a dark menu, darker on a light one) with a soft shadow. On the highlighted row it takes the row's text colour. A check mark in another program's menu stays white.

Since 1.0.28 (if you skipped it):
- **No more tearing behind a dragged window.** Dragging a window over a stationary one left black blocks across the menu bar of the window underneath until you let go. The bar is now drawn whole whatever part of it is uncovered, and it still redraws completely when the window is resized.
- **The start-up job stands down when the system shuts down.** On systems where the launch daemon starts the system's own Tracker and Deskbar first, the package's start-up job takes over and watches the two programs. It now stops when the launch daemon stops it, and its watchers no longer start a program again once it is gone, so nothing of the package is left running or restarting while the system goes down. On systems where the daemon already starts the snake-trail builds the job does nothing and is unchanged.

Since 1.0.27 (if you skipped it):
- **Menu bars are accent pills.** Every window's menu bar, in Tracker and in other programs, is a rounded bar in the selector colour, with the title you open drawn as a darker pill inside it. The bar is drawn whole again when the window is resized, so it leaves no stray rounded ends. The Deskbar's own bar is left alone.
- **The trail runs down the menus of a menu bar.** A menu opened from a menu bar title (File, Window, Attributes) now has the strip down its left edge from the top of the menu to the row you are on, as the Deskbar's menu does. Tracker's own menu rows no longer paint over it.
- **Tracker's toolbar.** Back, forward and up are round, solid discs in the selector colour (washed out when disabled, darker when pressed), with new arrows drawn half as large again. The folder icon at the end of the menu bar sits on a matching disc.
- **Pill tabs.** In a tab view the selected tab is an accent pill and the others are plain labels, with a thin rule between the tabs and the page. Tabs on the left or right keep the old look.
- **Drop-down fields are pills** with a divider and a chevron, in the selector colour.
- **Column list headers in other programs** are one accent bar, like Tracker's.
- **Radio buttons and check boxes.** The radio button is a recessed disc with the accent dot, and check boxes get the same recessed fill. The check mark is one even stroke.
- **Buttons.** Buttons down to 24 pixels wide get the accent caps, three pixels wide on the small ones. Small square buttons (under 34 pixels) are a solid round disc instead.
- **Light or dark follows the window's colour.** Which shade to use for the caps, the default button and the marks is now decided from the panel colour, not from the button's own, so a panel in the middle of the range (around 104 to 127) no longer gets Haiku's bright ring around the default button. The faint line round every button is drawn in the window's colour, and the see-through corners of the pills sit on the window's colour too.

Since 1.0.26 (if you skipped it):
- **Buttons follow the theme.** Every regular button has an accent cap on each side, now a five pixel block lit from the top with a darker line on its outer edge: a darker purple on a light theme and a lighter one on a dark theme. The disabled buttons have the same caps.
- **The default button.** On a light theme it has a dark accent body with white text. On a dark theme it is drawn like the other buttons, without Haiku's bright two pixel ring (it is still the button Enter presses), in the room the ring used to take, so it stays the same size.
- **The Deskbar's top bar is left alone.** The leaf bar and its title keep the stock look, without caps. The snake trail in the Deskbar's menus is as before.
- **File panels in other programs.** The column titles and the item count of a Save or Open dialog, which the Tracker kit draws inside each program, are the same accent bars as in Tracker. Outside Tracker the text colour is the system's, so the bar takes a deeper shade of the accent behind light text and a lighter one behind dark text. The thin lines between the column titles stay there. The bars are drawn whole again when the dialog is resized.

Since 1.0.25 (if you skipped it):
- **Scroll bar arrows are hidden by default.** The arrow buttons at the ends of scroll bars are now drawn as plain track, so scroll bars are just the thumb pill on a flat track. This is a new setting, **Tracker preferences > Windows > Scroll bar arrows**, and it is off by default: tick it to bring the arrows back. The bar keeps the room the arrows had, so the thumb stops a little short of each end, and the hidden arrows still scroll when you click them. **If you are updating, your scroll bar arrows disappear until you tick the box.**
- **The column titles and the item count are an accent bar.** In a Tracker list view the Name, Size and Modified header is one full width bar in the selector colour, with rounded ends and the same lit look as the scroll bar thumb. The "27 items" bar at the bottom matches it. The text is dark or light to suit the colour, the lines between the titles are gone, and the sort arrow takes the text colour. A title being pressed darkens its part of the bar. Both bars are drawn whole again when the window is resized, so they leave nothing behind. When you type to jump to a file, the bottom bar shows what you typed in the stock look.
- **Sliders.** The thumb is a rounded block in the selector colour, lit like the scroll bar thumb, and disabled sliders get a washed out one. It keeps the size Haiku gives it. The bar to the left of the thumb is filled in the selector colour, a washed out one when disabled.
- **Check boxes.** Both checked and unchecked boxes have a recessed fill, a shade darker than the panel (lighter on a dark one) with a touch of the selector colour. The tick is the selector colour: dark on a light panel and brighter on a dark one. In 1.0.24 it came out pale on dark desktops.
- **Buttons.** Every regular button has an accent cap on each side: a dark outer bar and a lighter band that fades into the button. The disabled buttons have them too. The small buttons (scroll bar arrows, the + and - next to a size) are left as they were.

Since 1.0.24 (if you skipped it):
SnakeControlLook now carries the selector colour into the rest of the controls, so every program picks it up.
- **A curved check mark.** The tick in check boxes is a curved, tapered stroke, round at the left end and thinning to a point at the top right, which runs out past the corner of the box. It has a soft shadow behind it. It can only reach as far as the control's own area allows, so a check box that sits right against another control may clip it. Unchecking a box clears the part that stuck out. Radio buttons keep their dot, now in the accent colour.
- **Buttons.** Real buttons have rounder corners, a faint wash of the selector colour in the fill and the edges (a little more when pressed), and highlights: a light line along the top and a faint gloss over the upper half. The default button, the one Enter presses, also gets a dark accent cap on each side. Drop-down fields get the same wash. The small buttons on scroll bars keep their stock shape.
- **Focus rings.** A focused text field or check box gets an outline in the selector colour, in place of Haiku's blue.
- **Tabs.** The selected tab has a two pixel line of the selector colour along its outer edge.
- **Sliders and progress bars.** A slider is filled in the selector colour up to its thumb, and progress bars are filled in it as well. Programs that choose their own fill colour keep it.

Since 1.0.23 (if you skipped it):
- **The scroll bar thumb sits on the track without a box around it.** The thumb was drawn on a patch of a slightly different grey from the track beside it, which showed as a lighter rectangle around the pill. The patch now uses the same colour as the track.

Since 1.0.22 (if you skipped it):
- **Scroll bars with nothing to scroll no longer fall back to the stock look.** When a window's content fits, its scroll bar now gets the same flat track as the others, with no thumb, so it reads as an empty trough. The arrow buttons keep their stock disabled look.

Since 1.0.21 (if you skipped it):
- **The snake trail starts at the Deskbar.** The Deskbar's own menu (the leaf menu) now carries the trail from the Deskbar to the row you are on. When the menu opens beside the Deskbar (vertical, expanded), a strip runs down the edge facing the Deskbar from the top of the menu to your row, and the window border between the two is covered so the strip runs into the Deskbar. When it opens below the leaf (a top bar, or a vertical bar that is not expanded) the strip runs down the side the leaf is on, from the top of the menu. When it opens above the leaf (a bottom bar) it runs from your row to the bottom of the menu.
- **Scroll bars match the selector.** The scroll bar thumb is a rounded pill in the selector colour, lighter down its middle, on a flat track (SnakeControlLook only). In a window that is not active the pill stays, washed out towards grey. The colour is the same one the menus use, so it follows hDesktop's Selector Color and not the window decorator's theme.

Since 1.0.20 (if you skipped it):
- **The vertical part of the trail bulges too.** Where a submenu's selected row is not level with the row that opened it, the strip joining the two now hangs a few pixels into the parent menu, rounded at its free end and outlined on its inner side, so the whole trail reads as one shape. Where the submenu's row is lower (or higher) than the parent menu reaches, the strip carries on past the parent's edge over the desktop, so it no longer disappears as you move down a long menu. When the rows are level there is no vertical part and nothing changes.

Since 1.0.17 (if you skipped it):
- **The selected row bulges out of the menu.** The row you are on sticks out a few pixels past the menu's outer edge, as a small outlined tab. It is on the edge away from the neighbouring menu, so it flips sides when a submenu opens on the other side of the screen.
- **Dark outline.** The selector has a one pixel dark outline that follows the whole trail.
- **Flat selector.** The selector is a single flat colour inside the outline. The light top edge and dark bottom edge are still available: turn off **Tracker preferences > Windows > Flat menu selector** to bring them back. The setting applies to Tracker and Deskbar menus, to every program's menus when SnakeControlLook is the control look, to menu bar titles and to the seam between submenu windows. hDesktop can override it with its `nav_snake_flat` setting while it runs.
