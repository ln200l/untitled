
<img src="img/logo.png" width="300">

A simple space text adventure game written in C, using ncurses library.

<img src="img/showcase.gif" width="720">

<br>

~[download](https://github.com/ln200l/untitled/releases)

<br>

~dependencies

- libncursesw
- libmenuw

<br>

~features

- Detailed ASCII art.
- A wordless story of a boy who wishes to leave his island for the real world.
- Branching story paths.

<br>

~development

Untitled is a terminal game built on ncursesw and libmenuw. A single main thread drives a state machine through scenes, no game loop, each scene is a blocking call that owns the screen until it advances.

Use terminals (Alacritty, Kitty, GNOME Terminal, etc...) that support UTF-8 and color for best experience.

Use a recommended font for Unicode symbols (JetBrains Mono, Iosevka, Nerd Fonts, etc...)


+From release
- install ncurses 
- open a terminal (where you downloaded it)
- play the game: 
```bash
./_
```

+Building by source
- install ncurses
- download repo
```bash
git clone https://github.com/200l/untitled
```
- open terminal (where you downloaded it)
- type: 
```bash
make
```
- play the game: 
```bash
./_
```

<br>

~usage

- k / <up>: move up
- j / <down>: move down
- z / <enter>: select
- q: quit


<br>

~inspiration

- Tales of the Little Big Crystal by X_Nobody_X (LittleBigPlanet)
- Wind by Pixar
- Radical Dreamers by Square
- Children of the Earth by Ayur

<br>

~credits

- [rexpaint](https://www.gridsagegames.com/rexpaint)
- [ascii image converter](https://github.com/TheZoraiz/ascii-image-converter)
- [gimp](https://gimp.org)
- [tldp.org](https://tldp.org/HOWTO/NCURSES-Programming-HOWTO)
- [invisible-island.net](https://invisible-island.net/ncurses)

<br>

~license

TFL
