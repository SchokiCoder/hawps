- [ ] ebiten client: scroll TileSet when cursor goes below or above visible
- [ ] ebiten client: change TileSet to use mouse on release
This fixes accidentally changing mat or tool

- [ ] enable grains to absorb water, or add a water can wash away clay function?
Clay might be boring. Do something with it.

- [ ] add "Hammer" tool, which changes statics into grains?
- [ ] increase the resolution of available glow colors ?

- [ ] add per spawner temperature
- [ ] add temperature setting for new spawners

- [ ] ebiten client: find out how to make ebiten not use keyboard scancodes
- [ ] ebiten client: add non-numpad plus/minus to tickrate keybinds

- [ ] consider oxygen/air to be always there (not None) ?
But only for chemical reactions,
because otherwise displacement and thermal conduction would have to permanently run.
Add a roomtemperature?

# Full Release

- compat tests

- [ ] prepare flatpak files? or deb?
- [ ] desktop client: use proper identifier for SDL backend

- resolve all todos
- `git tag v1.0`

# Android Stuff

- [ ] ebiten client: hook up to c libs
- [ ] test android build
`sudo apt install google-android-ndk-r26d-installer or newer version`

- [ ] ebiten client: add "hold ALT key" to display what UI element uses which key bind?

# Beauty Update

- [ ] fix temperature glow (see black body radiation)
The visible result is different due to the colors mixing,
becoming a white eventually. Otherwise our sun would be green. It isn't...
which is kinda sad.

- [ ] change conduction so that the conductivity describes the rate at which a mat **loses** temperature?
A metal rod (high cond.) can ignite a gas (low cond.) quickly this way.
Thus redo all the conductivity values to remove the artifical flattening?

- [ ] libcore: add diluting acid in water?
`MAT_ACIDITY` -> `MAT_BASE_ACIDITY` + w->acidity + sim-math

- [ ] load image files instead of embedding them
- [ ] move mat property table to json or csv and provide an init function for package mat

- [ ] add make rule for optimized release binary
- [ ] ensure packaging and installation aligns with flatpaks
- [ ] add shader that uses the temperature glow to emit light around the glowing object

- [ ] unify approach to flag error prints
Some are panics, despite a graceful shutdown being implemented

# Transmission Update

- [x] libextra net: add basic header for networking
- [x] libextra net: separate client and server code
This also adds actual server code, supporting multiple clients.
This is a WIP and does not yet work.

- [x] ~libextra net: fix client not receiving a response in `Client_connect`~
Nevermind, suddenly just works, lmao

- [x] libextra net: fix buffer overflows when sending/receiving world arrs
- [x] libextra net: add tickrates to server and client mainloops
- [x] libextra net: add traffic metering to server
- [x] libextra net: fix one client having many active connection slots

- [x] libextra net: add connection candidate slots
These are just *2 slots for the normal server slot arrays,
which are NOT going to be filled with permanent connections.
So server has n * 2 slots, but will only fill n slots with actual connections,
refusing any more.
These are needed because one client needs multiple during the join process.

- [x] desktop client: replace `clock` with `clock_gettime`
`clock` is no longer a good fit, if it ever was.
`recv` shows its downfall.
When waiting, `clock` doesn't progress, desyncing it from real time passage.

- [x] libextra net: also replace `clock` with `clock_gettime`

- [x] libextra net: add a lifesignal system
After thirty seconds without sending one, the client gets kicked.
Also account for `sa_family` when printing ip addresses.

- [x] libextra net: fix uninitialized `recv_addr_len` in `Server_mainloop`
This caused the first package to become a *ghost* package,
where `recv_addr` is entirely null.

- [x] libextra net: add filter to server against non IP messages

- [x] libextra net: fix server handling connect msgs from connected clients

- [x] libextra net: fix overaggressive server housekeeping for new connections
The last seen was not set in the first part of the connection process.
Thus a client's first connection attempt could get cleared way too soon,
wasting time and causing two "Connection establishing" prints.
This print also got removed now. It was mostly of debugging use.

- [x] libextra net: remove connection candidate slot system
It is a crutch from a time without any input filtering.

- [x] libextra net: fix inactive clients getting world updates

- [x] libextra net: add timeout to client for active connection
Otherwise it will keep staying in a useless mainloop,
when server is unreachable.
Here we also DRY the "clock" or "now" value acquisition.

- [x] libextra net: add server optimization for active clients
Sending world arrs depends not on an if for each client,
but on a prepared list of active connections now.

- [x] libextra net: replace magic error codes with an enum

- [x] add basic dedicated server
Also fix missing `free` in `Server_mainloop` and on `Server.cl_last_seen`.

- [x] libextra net: replace mainloop functions with tick functions
This allows to avoid concurrency or being locked into just network processing.

- [x] server: add help command
- [x] server: add help flag
- [x] client and server: fix help prints using `APP_NAME` instead binary name
- [x] server: add about flag

- [x] libextra net: improve worldinfo exchange
It had no explicit message enum,
and was expected to arrive in a separate package after the "connected" signal,
which you can't do with UDP.
So this technically fixes `Client_connect` having corrupt world info,
in those cases.

- [x] desktop client: add flag for connecting to a server (ip or hostname)
WIP

- [x] libextra net: fix initial worldinfo exchange
Upon `Client_connect` world info should be received,
but any signal could use up the only `recv` call for it,
causing signal misinterpretation,
and an uninitialized world to be used for world array copies.
Now there is a loop for it.
This also adds a long overdue test case.

- [x] desktop client: add network logic
This completes 3b42f62cda5907ccd27455ea91743c590a2afc1d.

- [x] libextra net: add compile time option to remove printfs
Add `#define HAWPS_NET_NO_PRINT` before include to use.

- [x] libextra net: add static fileptr var for print target
- [x] libextra net: add timestamps to prints

- [x] libextra net: make struct for worldinfo msg
This replaces error-prone, direct assignments from/to buffers.
This also renames Message enum and its `MSG_` values,
because that prefix is already used by libc.

- [x] server: fix missing lib inits
- [x] desktop client: fix missing `free` calls for `net_` strings

- [x] ~libextra net: make struct for appversion msg~
It's a string

- [x] libextra net: let tick functions handle all pending msgs
It only handled one per tick, which can be very bad in many cases.
Many clients, low tickrate. It's also way easier to DOS.

- [x] desktop client: add cmd for connecting to a server
Also fix `pthread_join` crash.
The pthread Linux man-pages 6.13 says:
"If that thread has already terminated,
then pthread_join() returns immediately."
No, it just crashes!
Lies. Filthy lies.
I only noticed now because I tried to use it at actual runtime.

- [x] desktop client: add explicit tracking bool for thread being initialized
`pthread_t` CAN be 0, or even a non int type for that matter.
Also fix missing parameters for terminal backend.

- [x] desktop client: display only world or hostname in the statusbar
You're either offline OR online, not both,
and its none of the client's business to know the host's world name.

- [x] desktop client: when connect failed, free and NULL `net_host`
Causes ip addr to be shown in the statusbar, when not connected.

- [x] desktop client: fix statusbar not updating upon cmd connect
- [x] desktop client: fix segfault upon quit when connection never happened
"On success, pthread_kill() returns 0;
on error, it returns an error number, and no signal is sent."
...or it just crashes your shit... again :)
This commit removes reliance on pthread to detect if a pthread is active.

- [x] desktop client: fix too aggressive World free in `command_connect`
Caused crash when cmd connect fails,
because the temp-world swap would give a freed world.

- [x] desktop client: add command disconnect
This would then leave you with a local copy of that server's world.

- [x] desktop client: make command connect param optional

- [x] desktop client: fix commands new and load not disconnecting from a server
Caused crash when world size differs,
or overwriting local world with still incoming server data.

- [x] desktop client: fix command new not updating statusbar properly

- [x] libextra net: fix unguarded `freeaddrinfo` and `close(c->sockfd)`
Caused double frees.

- [x] desktop client: fix `cl->sockfd` handling
It CAN be 0.

- [x] desktop client: fix unguarded free calls on net strs in `command_connect`
Caused crashes on `STD_NET_HOST`.

- [x] desktop client: fix missing feedback when connection fails after n retries
- [x] desktop client: fix `getaddrinfo` memory leak when double connect
(When command connect while already connected.)

- [x] libextra net: add activity bool to client
- [x] ~libextra net: add activity bool to server~

- [x] libextra net: add disconnect signal
Sent by client when disconnecting, and by server when shutting down.

- [x] desktop client: fix pointer check during font opening

- [x] desktop client: fix client data memory leak when flagwise return

- [x] libextra net: fix server not using `active_cl` array optimization
Also fix super minor code smell.

- [x] libextra runtime: add NSecs type to replace raw `uint64_t`

- [x] libextra net: fix server never reactivating inactive clients

- [x] desktop client: fix memory leak from net strs
When default values are given explicitly,
the code thought it's a pointer to a built-in string, which mustn't be freed.

- [x] desktop client: fix missing statusbar updates with connect attempts

- [x] desktop client: add connection loss handling
`Client_tick` return value has never been checked, until now.

- [x] desktop client: set connected worldname for auto- and quicksave
This way using auto- or quicksave uses a "localcopy" name,
for worlds saved from an ongoing net connection.
Why disable features, when can fix / improve them?

- [x] desktop client: make world loading handle ongoing connection
Aka. just disconnecting.

- [x] libextra net: significantly speed up client connect procedure
Between the client sending a handshake signal
and receiving the response with `MSG_DONTWAIT` was no delay.
This would make it unrealistic for the first `recv` attempt to get something.
By adding a small sleep between `send` and `recv`, this is fixed.
I would use 0.2 to 0.5 seconds but `sleep` only takes seconds as integer.

- [x] libextra net: fix uninitialized `recv_mt` vars
Could cause undefined behavior.

- [x] libextra net: add brush tool signal
- [x] libextra net: add spawner tool signal
- [x] libextra net: add eraser tool signal
- [x] libextra net: add cooler tool signal
- [x] libextra net: add heater tool signal

- [x] desktop client: implement tool signals
This way clients can make changes to the world.

- [x] libextra net: rename `MT_WAT_*` to `MT_WLDARR_*`

- [x] desktop client: add deny msg to clear cmds during connections
- [x] desktop client: adjust defaults cmd for connections
- [x] desktop client: add deny msg to pause cmd during connections
- [x] desktop client: add deny msg to spawntemperature cmds during connections
- [x] desktop client: add deny msg to temperature cmds during connections
- [x] desktop client: add deny msg to tickrate cmd during connections

- [x] desktop client: add deny msg to simspeed keys during connections
- [x] desktop client: add deny msg to pause key during connections

- [x] libcore: reworked acidity so that acids are no longer invincible

- [x] server: add tickrate flag
- [x] server: add net tickrate flag
- [x] server: add net sendrate flag
- [x] server: add net slots flag
- [x] server: add port flag
- [x] server: add world width and height flags
- [x] server: add world filepath flag
- [x] server: add world temperature flag

- [x] server: add world save command
- [x] server: add world autosave
- [x] server: add autosave interval flag

- [x] server: add tickrate command
- [x] server: add net tickrate command
- [x] server: add net sendrate command

- [x] libextra net: add disconnect reason signals
- [x] server: add ban, kick, unban commands
- [x] server: add world temperature command

- [x] desktop client: remove concurrency
It was naive all along, adds complexity, and hinders optimization.
volatile does not help with memory sharing.
That it would is a false observation from an earlier project,
where it did look like it helped,
I think that was "remote_control" when it had its dual interface.
Atomicity is not in C99, and pthread mutex would help but locking is expensive.
Even if I got a marginal performance gain,
it's not worth the bugs that have yet to surface from it all.

- [x] server: remove concurrency
Same reasoning as above in a9ecd96f1d39090671a9a016111cdcf11eeb96ff
Net tickrate command and flag are casualties.

- [x] fix strict prototype warnings

- [x] enforce SDB c code style in lib core
You may take a look at the doc, though it might receive updates:
<https://github.com/SchokiCoder/smng/blob/c42ff313bce29636fd0bb3a56d894219c2027f3a/docs/c_code_style.md>

- [x] server: use `NET_logln` instead of printf for reocurring feedback
- [x] server: add log filepath flag

- [x] enforce SDB c code style in lib extra

- [x] server, desktop client: unify flag separator, by removing it altogether
This decision is guided by the Go compiler.

- [x] enforce SDB c code style in server

- [x] libextra net: speed up client connect procedure again
By replacing sleep() with usleep(),
we can shorten the forced net connect wait to 0.2 seconds,
addressing my complaint in d3c220e9ede068f0981f05da34e7ce80654447f8

- [x] Makefile: cut the "hawps_" part from the binary names
Doesn't affect installed binary names.
I changed the default install directory though.

- [x] releng: have different binary names for sdl and terminal client
Both get their own install target.
Also update README to mention this choice.

- [x] releng: add optimized target for server and it as install target
Also update README.

- [x] libextra net: fix some error logs strings

- [x] libextra net: add some log messages

- [x] libextra net: fix use of incorrect sockaddr type
This fixes optimizations AND IPv4 connection attempts failing.
`sockaddr` was too small for different address families.
`sockaddr_storage` is not.
It's a wonder that things even worked as well as they did, I think.

- [x] libextra net: remove wonky sockaddr compare function

- [x] Revert "libextra net: remove wonky sockaddr compare function"
This reverts commit dca88a05d9dc3241d02989408006f8945699700b.
`inet_ntop` is very expensive.
Comparing strings with always calling it is slower,
by a factor of roughly 30 to 120.

- [x] libextra net: dewonkify wonky sockaddr compare function

- [x] server: add list command

- [x] enforce SDB c code style in desktop client
Also other small clean ups.

- [x] add runtime info transfer to networking
Now we send world simrate and world temperature in a struct,
to each client per world update.

- [x] libextra net: add server sending spawner info

- [x] server: add banip command that allows IP subnet banning
By entering eg. "ban 192.168" every IP starting with "192.168" will be refused.
Same for IPv6 where "ban a00:" refuses "a00:ab60::" and "a00:d194::"
This is to address IPv6's constant changing of addresses.
A via specific IPv6 address banned client,
could simply reconnect without restarting... anything at all.
Unban command had been renamed to be in line with syntactic meaning.

- [x] libextra net: add blacklist file

- [x] redo flag and cmd min and max values
Most notably desktop framerate and server tickrate are now at least 0.5,
to prevent interface softlocks.

- [x] server: add blacklist path flag

- [x] libcore: fix incredibly, laughably broken spawner saving
Many times times when Y coord should have been read or written X was used.
The Y coordinate array was actually only really used in `WorldFileFree`.
This caused spawners to get saved in a diagonal line going down right.
This is proof of severe incompetence.

- [x] desktop client: fix unchecked spawner placement
This caused buffer overflows in World's spawner arrays.

- [x] libextra net: memcmp's size argument in sockaddrEqual
This caused the first slot to be overwritten by whoever joins later.

- [x] server: add ping display for clients to list command
This replaces the lifesignal with a thank you signal,
which is sent to server right after the basic worldinfo signal.
This way we can calc ping, keep the concept of the lifesignal,
and prevent adding too much complexity.

- [x] sdl client: fix compile errors
- [x] server: move settings to a new config header
- [x] desktop client: fix O3 compile warning
- [x] server: add NA value to ping display, and cap at 999ms

- [x] touch up Makefile and update README
This makes the Makefile a bit more granular.

- [x] update help texts to have proper full sentences and punctuation
- [x] desktop client: remove default target from cmd connect
- [x] desktop client: world resize not being properly handled when cmd connect
- [ ] server: add version flag

-----

# State Update

- [x] fix tool-size-change-binds redundancy in help text
The actions were already there, just lacked their hardcoded binds.

- [x] libcore: add saving world to file function
~Serialization stuff. Mind endianness.~
That's for nerds. The things I care about are little endian.

- [x] libcore: add loading world from file functionality

- [x] desktop client: add cmd for saving world to file
It saves in "$PWD/$WORLDNAME.wld".
PWD is derived from argv[0].
Start up creates world "new", if not exists.
Save cmd updates the displayed worldname.

- [x] make save cmd without parameter uses current worldname
That was easy.
I was afraid I would need to rework command parsing like hell,
but I can just put one command into both handling functions,
and it will just work.

- [x] desktop client: add cmd for loading world from file and autoload
Start up loads world "new", if it exists.
Load cmd updates the displayed worldname.
Load without explicit world name, acts as quick load from current world.

- [x] desktop client: add auto-saving for world "new"
Why not for others by default?
To not mess with their data.
Maybe they loaded a backup.

- [x] desktop client: add flag to enable autosave for all worlds
"autosave-all" "asva"

- [x] desktop client: add flag to disable autosave even for world "new"
"autosave-none" "asvn"

- [x] desktop client: add autosave on quit

- [x] terminal client: fix compile errors that piled up during recent commits

- [x] terminal client: add screenshot bind on F5
This implementation is incredibly fragile.
As soon as the drawing procedure changes, this will likely break.
In fact, I changed that very drawing code,
to make it easier to work around thermal bg color being there or not.
This takes the display buffer, and prints the visible parts to the file,
instead of redrawing the world in a clean separate buffer.
This also has the side effect of drawing the actual tool hover to file as well,
which might be just fine or even wanted.
Overall this could be improved,
as you might have already guessed from my previous two sentences.

- [x] desktop client: fix "pwd" being just binary dir
This replaces the hacked `argv[0]` with unistd.h's `getcwd`.

- [x] terminal client: fix world loading not adjusting draw range
This fixes a crash when loading world with different size from current one.

- [x] sdl client: fix world loading not adjusting world texture

- [x] desktop client: fix world loading not resetting tool cursor
Loading a smaller world could cause the cursor to go out of bounds.

- [x] desktop client: fix quick load cmd loading "new" instead of current world

- [x] sdl client: fix worlds with different aspect ratios
They breake mouse coords while input handling, and stretch dots.
They are no longer 1:1 as they should.
The terminal client's ability to generate differently sized worlds,
and then World loading, made that issue notable.

- [x] sdl client: fix world creation
A new world now will just fit the visible range,
or be smaller, capped at dot size.
Previous commit broke creation of new worlds,
since that depended on... utter non sense math.

- [x] sdl client: fix keyboard navigation not scrolling world when needed
This also renames `world_draw` to `world_dst`,
because it sufficiently pissed me off by now.
`SDL_RenderTexture` has a src rect and a dst rect,
and it was never really clear what `world_draw` is,
unless you have a cheat sheet of where `world_draw` was fed into
`SDL_RenderTexture`, while also knowing which one parameter is what.

- [x] sdl client: fix keyboard navigation scroll being unclamped
I could've done this with the prior commit already,
but I was overworked, grumpy, and hungry...
and now I am none of these. I just didn't sleep!
Don't call an ambulance, because I am very fine.

- [x] sdl client: fix world creation... again
a9c054bd73e0770932d9733f80123787e348ee32 aka the `world_draw` change,
haphazardly brought `world_area` vars to `new_world` vars,
which should have worked without issue, since it uses the same math,
but disregards the point of time of it completely.
*facepalm*

- [x] terminal client: futureproof screenshot code
By redrawing the world in a temporary separate buffer, and saving that,
instead of using the actual display buffer.
Once the drawing code changes, it would have broken.

- [x] sdl client: add screenshot bind on F5
This breaks the terminal client, due to carrying its screenshot code around.

- [x] desktop client: turn modules into single header files
This also fixes a lot function ordering mistakes,
that started to accumulate and annoy me.
Doesn't fix terminal client yet, but it's already an upgrade.

- [x] libcore: turn into header only lib
- [x] libextra: turn into header only lib

- [x] desktop client: unite backend headers into main
This finally makes terminal client compilable again.
The moment your modules get circular inclusion issues,
just mash 'em into a big soup.
Can't have inclusion issues, if you never include :)

- [x] desktop client: add quicksave bind on F6
- [x] desktop client: add feedback for successfully saving a world

- [x] desktop client: add quickload bind on F7

- [x] libcore: fix touch altproduct chance being n + 1 percent
This made the altproduct chance be 1 percent higher than intended,
effectively enabling 0% altproducts with a 1% chance.

- [x] libcore: add long overdue `world_clear` replacing manual implementations

- [x] libcore: make type based function names uppercase
- [x] libextra: normalize function names

- [x] terminal client: fix `word_draw_space` getting set improperly
The vars don't get reset before *conditionally* receiving a value.
This caused the view to get botched when loading a world bigger than current.

- [x] desktop client: add flag for loading world from file

- [x] desktop client: add command for new world

- [x] sdl client: fix scroll clamp using win size instead of world area size
This only caused a bug with vertical scroll for now,
since `world_area_w == win_w`.
When `win_h` is large enough for `world_dst.h`, scroll was clamped,
even when the bottom part is still overlapped by statusbar and cmdline.

- [x] terminal client: fix crash when creating new world on init
This also makes the general init code less annoying to look at.
Me like.

- [x] desktop client: remove brushmat, spawnermat cmds
By giving "brush" and "spawner" an optional text arg (as string to mat),
it functionally replaces the respective toolmat cmd.
The actual code basically didn't change.

- [x] rename `SDL_BACKEND` to `BACKEND_SDL` because it treads on SDL namespace

# Simple and Direct Update

- [x] add ability to opt out of statusbar elements at compile time
Using `ARRSIZE` instead of `SBE_COUNT` allows users to completely remove
statusbar elements in the config arrays.

- [x] terminal client: add world draw of SDL backend
- [x] terminal client: add statusbar draw of SDL backend
- [x] terminal client: add cmdline draw of SDL backend
- [x] terminal client: fix incorrect tool hover draw clamping of SDL backend
- [x] terminal client: add mouse input handling of SDL backend
- [x] terminal client: add cmdline input handling of SDL backend
- [x] terminal client: fix `cmdline_shift` and `win_w` not set in SDL backend
This caused the cmdline to not properly draw.
There were also some minor null termination issues in the draw func.

- [x] terminal client: add mat aggregate state draw change for SDL backend
- [x] terminal client: fix statusbar and cmdline draw pos for SDL backend
- [x] terminal client: add world drag handling for SDL backend
- [x] terminal client: rename to desktop client
Technically not a perfect name,
since the terminal backend can be used on things like Termux,
but that's the best fit.

- [x] SDL client: fix heat glow draw applying to void
- [x] SDL client: suppress libasan `SDL_EGL_LoadLibrary` false positive
- [x] SDL client: fix tool coords potentially being negative
This causes a crash, since we can't convert negative ints in `int_to_string.h`,
but attempt that with the same negative int that indexes an array.

- [x] terminal client: fix backspace not working
This regression was caused by me misunderstanding char names.
Backspace isn't always backspace. Praise the cruft.

- [x] SDL client: add world scaling flag
- [x] terminal client: update help text having a backend specific section
- [x] desktop client: make no-glow-color flag backend agnostic
- [x] SDL client: add font size flag
- [x] SDL client: add font path flag

- [x] desktop client: rework flag value parsing
This DRYs sanitization,
fixes flag value errors not printing the flagname,
fixes font-size and world-scaling flags having incorrect value checks.
The two check for negative values despite being `size_t`.
To prevent such mistakes in the future,
now it checks against the raw `float` input value,
instead of the return parameter and its type.

- [x] SDL client: add font size flag value cap
This could have caused integer overflows, and SDL errors.

- [x] SDL client: fix cmdline bounds checking in draw
It didn't account for the added indicator or the cursor.

- [x] desktop client: fix tool opts being initialized after flag parsing
This caused these flags to not do a thing.

- [x] terminal client: add thermo tool continuation buff for keyboard use
This equalizes real thermo rate for mouse and keyboard.
As long as use-key is registered within a certain time limit,
the delta will be adjusted to the last time the use-key was processed.
This will bridge over the system's key repeat rate,
which is usually slower than our tickrate.

- [x] SDL client: implement dynamic statusbar content
- [x] terminal client: fix compile error

- [x] SDL client: fix world scrolling
This also allows for smoother per pixel scrolling, rather than per dot.

- [x] SDL client: fix world scrolling being possible when all is visible
This also causes crashes when the mouse enters the void left or above,
because it tries to convert negative mouse coords into strings for statusbar,
again.

- [x] SDL client: fix world scrolling not being inverted

- [x] libcore: add test against gravity
- [x] libcore: add test against grain stack collapse
- [x] libcore: add liquid stack collapse test
- [x] libcore: add pyramid test to grain stack collapse test
Also ban logical ANDs from asserts, giving them their own ones,
to improve reporting.
Also add test subject success encouragement.

- [x] libcore: add gas stack collapse test
- [x] libcore: add thermal conduction test
- [x] libcore: add thermal nonconduction test
- [x] libcore: add melt decomposition test
- [x] libcore: add randomness test to melt decomposition test
- [x] libcore: add loss of mass upon heat up test
- [x] libcore: update tests to truncate floats instead of converting to int
- [x] libcore: add `trunc_float` test
- [x] libcore: add spawners test
- [x] libcore: ensure yoda notation in tests
- [x] libcore: add mat table property array length test
- [x] libextra: add color blend test
- [x] libextra: add heat glow test

- [x] libcore: fix some missing chemcial reaction checks to corners
Also finish and enable oxidation test.

- [x] libcore: finish and enable acidity test
- [x] libcore: add random oxidation test
- [x] libcore: finish touch test
- [x] libcore: add random touch reaction test

- [x] libcore: clean up oxidation check code
Also rename `IGN_P` property to `OXID_P`, since it's only for oxidations.

- [x] libcore: add non oxidation test
- [x] add test execution to Makefile's "run" target

- [x] ~SDL client: temperature commands t tk don't work~
- [x] fix `handle_normal_input` having its backend specific params at end
- [x] desktop client: update function declaration comments

- [x] desktop client: add missing mouse wheel actions to help text

- git tag to update APP_VERSION

# "Waiting for an update"-Anniversary Update

- [x] add some missing phonies to Makefile
- [x] unify critical errors into panics

- [x] move glow colors to a new extra package
- [x] rename mat to core
- [x] rename main to cross_platform and move ui into there

- [x] replace manual values with generation for glow color in-betweens

- [x] add mock up of desktop UI
This is a glade project file, which is for GTK3,
but if a switch to a different toolkit is desired,
this should still be used as reference then.

- [x] add desktop client base
- [x] add proper window close

- [x] rewrite desktop in C
Why C again? See docs/reworks.md.

- [x] rewrite core and extra in C
Why C again? See docs/reworks.md.

- [x] change signals being connected using glade handlers, not manually

- [x] add basic world draw to desktop client
This also undid glade handlers.
`gtk_builder_connect_signals` doesn't pass custom data, which I need for draw,
AND overrides all custom connections, which I did for draw.
Therefore it needs to go again.

- [x] add world_free and use it

- [x] add world simulation loop
- [x] add glowcolor draw to desktop
- [x] add brush hover draw

- [x] add content of tool- and materiallist
- [x] add materiallist entries update, based on selected tool
- [x] add materiallist entries update for spawner, based on temperature

- [x] change simulation ui
Change play, pause, and thermoview buttons into switches.
Change speed up/down buttons into a single slider.
This simplifies programming and use.

- [x] add default values being loaded into the widgets
- [x] add tool radius change upon scroll
- [x] add tool zone draw snapping to tiles
Also fix the tool hover size.

- [x] hide mousecursor when hovering on worldbox
This also causes toolhover to only draw when actually hovering on the worldbox.
This relies on the deprecated Gdk function `gdk_cursor_new`.
I heard GTK just eventually breaks deprecated stuff when convenient (for them),
but hopefully this doesn't apply to Gdk too.
- [x] fix type warning about tick return value

- [x] add mouse click handling for worldbox
- [x] fix retrieval of selected mat
- [x] add thermotool rate
This fixes them working as fast as your CPU allows.
- [x] add spawner drawing
- [x] add colorchange upon aggregate state change

- [x] add proper worldloop thread termination
Also fix mistimed thread creation.
This fixes many Gdk-Critical messages happening at start,
regarding an invalid window being used.

- [x] add callback for thermoview switch and thermal vision
- [x] add callback for pause switch
Also minor var name fix: "win -> "mainwin".
- [x] add callback for sim speed slider
- [x] decouple worldbox update from sim speed
This fixes the laggy appearance with low simspeed.
Oddly enough this simple change had no performance impact.
Also added an important chapter in docs/reworks.md.

- [x] revive ebiten client and port libs to Go
There are also some architectural differences.
mat is now a submodule of core,
to bring back the proper namespace use,
which is nicer to read.
The ebiten client also got renamed,
and changed to fit the new libs.
Also fix an old Makefile mistake from prior renaming attempt,
that messed with ldflags.

- [x] port over tick-sim-subsample system from tk to ebiten
With this I also reassessed what should be the default tick- and simrate.
I thought about getting back to the old 24 simrate,
but there are problems with that.
I wanted a user to easily increase and decrease the rate with 2 keys,
with which the simrate is doubled and halved.
24 as a base is very odd.
The tickrate would have to be (simrate * (factor of 2)).
The tickrate should be high for comfortable UI use.
That leaves a default tickrate of 192, which feels a bit high,
or 96, which is just too low.
I tested the performance of 120-30 vs 192-24, tickrate-simrate,
and the latter also used more CPU.
More updates, less simulation was heavier in that case.
I suppose base 30 aligns better with most screens update rate anyway.
In another thing, the cap for slow down also doesn't perfectly align with
full numbers. This is fine. Don't "fix" it.

- [x] add saving of selected mat of each tool

- [x] add tiled png-font and replace hard drawn text of mat symbols

- [x] add Coal and a oxidation product chance system
- [x] add Ironoxide, melt product system, and applied it to Sand/Glass too
- [x] add Aluminum and change Iron a bit
Iron 's thermal conductivity had a minor mistake,
and Iron's color got touched up to make it more distinct from Aluminum.
- [x] add Aluminumoxide
Also bring back the possibility for oxidation to have fixed products.
This has been applied to all oxidations except Coal.
- [x] add Thermite and touch reaction system
- [x] add Magnesium and Magnesiumoxide
- [x] add Sulfur, Sulfur trioxide, and Gunpowder
- [x] add Sulfuric acid and acidity system
- [x] ~~add Dirt~~
- [x] add Clay and Ceramic
Dirt is too impure and would be wonky to implement,
which is rich given that clay is implemented even.
Dirt is just even worse than clay.
Ceramic probably wouldn't melt and then eventually go back to being solid
ceramic. It apparently gets destroyed by heat. It seems to be mainly silicon,
therefore I just decided it becomes glass. Currently there is no
"random melting product" system,
and I don't feel adding it for just one edge case.

- [x] add Limestone and Cement

- [x] add world/dot scaling
Default scaling is 4.
- [x] add overall scaling
This removes the old magic numbers for scaling with flags and proper defaults.
- [x] add better labels for materials
This needed multiple things.
Changing the win- and worldscale, adding a scale for pngs (constant),
updating the TileSets in use, and updating the mat table.
Sadly "Al2Si2O5" and "Al2Si2O7" still don't fully fit,
but at least now one can see how things may transform.
Seeing "CaCO3" and then "CaO", obviously a "CO2" is missing,
which is released when burning it.
This may given an "aha" moment to the user.
Also thermite is not one molecule.
It's a mix and should technically be labelled "2 Al+Fe2O3",
which is obviously still too long as well.

- [x] create basic terminal client
What? Why?
I used to be a frontend dev like you, but then I took a GTK to the knee.
GUI has been the bane of my existence for the past year.
Qt is C++ = no.
Tk is sadly unfit due to performance issues and an unclear future,
regarding X11's impending death.
Hacking together widgets, whether in my own lib (C/Tk) or in Ebiten,
is just stinky.
The idea of TUI for hawps I mocked up turned out better than I expected,
and it even took less time than coming up with my GUI design.
Best of all, new features like save-load, networking, etc. will be easy...
Just add a flag to arg-parsing, done.
Now losing mouse input isn't trivial, I know, but so is losing my sanity.
"Proper" GUI was supposed to be a quick slam dunk and win for desktop users,
but it became a full on main quest with C/Tk.
While fun (most of the time) I lost 5 months for hawps.
No commits, no work.

- [x] terminal client: port to C
HUH?!
Yeah, let me squeeze that in real quick. Why?
Ebiten is just one client, next to Tk and potentially someday C/Tk (who knows?)
and it's only Ebiten that is written in Go.
The core and extra lib of hawps already have C versions that need to be dug out
and some features need to be backported.
Now if I'll ever use Ebiten client again, I'll just bind the C libs with CGo.

- [x] bring back C versions of core and extra and tie to terminal client
- [x] terminal client: add tick-sim-subsample system

- [x] backport to C libs: all new Materials and the property table
This is easier than doing it on a per commit basis.

- [x] backport to C libs: melt product system
From 723183c680ff94c65aa3a778d8a5b02bbc06ed83
and  325651e1b387cd7f3b3864bfc35039bbceee29ad

- [x] backport to C libs: oxidation product system
From a2a4e514a428a8bf8ca31a2611be57b1a90e2295

- [x] backport to C libs: touch reaction system
From 4c81602e3d641fcb7ba4b2873e33d997ac562867

- [x] backport to C libs: acidity system
From 79102fb2d936f8fa98411a8be4c79f73d8f54d17
Also update copyright.

- [x] remove plural from world array names
This has already been the case in the Go libs.

- [x] replace truth ints with stdbool
- [x] core: fix formatting and alphabetical ordering of functions
- [x] fix `CSI_CLEAR` leaving empty lines behind

- [x] terminal client: add input and mainloop
- [x] terminal client: fix input blocking

- [x] terminal client: fix not updating the world
Also add minor chapter to `docs/performance.md`.

- [x] terminal client: buf drawing output
This fixes a flickery appearance.

- [x] terminal client: add bind for vision switch

- [x] terminal client: performance: replace most sprintf calls

- [x] terminal client: fix last row not being cleared properly
- [x] terminal client: fix flag parsing
- [x] terminal client: fix flag int arg parsing

- [x] ~terminal client: consider removing tickrate (for a as fast as possible loop)~
No, the tickrate is need for device battery life.
I considered setting tickrate to 60 and sim-subsample to 2 to compensate,
so that on first glance nothing changes,
but this didn't really lower the power usage.
Also `cfsetispeed` seems to not affect keyboard input speed at all.

- [x] terminal client: add mouse input support
POV ebiten client:
Anything you can do, I can do better!
I can do anything better than you!

- [x] terminal client: add tool radius change via mouse wheel
Also buff thermo tools to roughly match ebiten thermo rate,
since input isn't as fast as the tickrate itself.

- [x] terminal client: fix SIGINT and SIGTSTP handling
- [x] terminal client: add bg coloration of thermoview
Also fix draw display having no null termination.
This can make the display fuller than intended,
and then output would be shifted upward permanently.

- [x] terminal client: add tool use when mouse button held down
- [x] terminal client: add spawner drawing
- [x] terminal client: improve color csi gen function robustness
- [x] terminal client: fix mouse release not being caught during lag
- [x] terminal client: fix laggy input
This decouples input from the tickrate.

- [x] terminal client: add dynamically sized display string
This HAS to be done.
Colored dots are quickly using up anything the stack can provide at all.

- [x] terminal client: add spawner color
Actually this was rather a giant rabbit hole of debugging.
Just look at the commit and what kind of stuff I wrote.

- [x] add "lib" prefix to core and extra and move binaries to bin
No, this doesn't give these libs proper namespaces, because I don't want to.

- [x] terminal client: add thermoview

- [x] ~replace world size `int` vars with `size_t`~
No, this can't be done because it adds `if`s.

- [x] move `struct Rgba` from libcore to libextra
- [x] tk client: update to current lib and update Makefile
- [x] terminal client: use libs' `enum Tool` and `struct Rgba`
- [x] terminal client: use `size_t` only for memory things anymore

- [x] fix: re-enable most melt conversions

- [x] terminal client: add dot color
This removes an entire alpha blend step for each dot in terminal client,
since we use a different char for aggregate states, not alpha loss.
Graphic clients such as ebiten can just assume full alpha.
Why haven't the RGB values changed to compensate?
I wanted to do that,
and by figuring out how the colors finally look in the ebiten client,
I found out that the color blending there never really worked as intended,
so the assumptions of the values haven't been met anyway.

- [x] terminal client: add dots with glow color to draw

- [x] terminal client: fixmouse cursor reporting
The terminal report is offset, starting at 1, not 0.
This also fixes a crash when the mouse moves o lower right corner.

- [x] terminal client: replace cursor draw with actual tool hover

- [x] ~terminal client: add tool hover color~
Not too sure about it anymore.
In the times of single point cursor, it was hard to see,
but now it's an actual zone, and visibility is not too bad.
Plus, the tool hover draw doesn't change the underlying colors,
so it is kind of transparent in a way.

- [x] terminal client: add binds for tool radius change
- [x] terminal client: fix radius change on spawner crash
- [x] terminal client: fix tool hover draw of spawner

- [x] terminal client: add arrow keys as alias for tool navigation
Also clean up csi.h quite a bit.

- [x] terminal client: replace own tool names with libextra's for draw
- [x] terminal client: add pgup, pgdn, home, end keys for tool navigation
- [x] terminal client: add uppercase vim nav keys for extreme tool navigation

- [x] terminal client: fix input buffer not getting null terminated
`read` doesn't care, so I have to.
This fixes certain nav methods disabling other nav methods
For example, mouse nav disabled everything else, except og vim nav.

- [x] libcore: change oxidation base condition from released heat to speed
I didn't even notice that. You may think I did,
because Iron and Alu oxidation have a small value given,
but that was just an easteregg, I swear.

- [x] terminal client: fix input buffer overflow crash
Thought it would stay theoretical but it didn't.
The `input_len` can practically be as long as the size.
Now it cannot fall onto my feet anymore.

- [x] terminal client: add binds for simspeed change
- [x] terminal client: add plus and minus keys as alias for simspeed change
...Remembering this as struggle from Ebiten... that was easy.

- [x] terminal client: add basic cmdline
- [x] terminal client: add mat switch binds
- [x] terminal client: fix missing comma in mat table, behind "Iron Oxide"
This caused a crash when switching to last mat, and name mismatches.

- [x] terminal client: add small snippet about static config in help text
This comes with a dev reminder in `config.h`.
If it is removed, compilation fails.

- [x] terminal client: add cmdline simple functionality and feedback
- [x] terminal client: add cmdline backspace
- [x] terminal client: add many simple cmds
Also make libcore's `world_clear_dot` public.

- [x] terminal client: add simspeed display to status bar
This bindings for runtime help texts from st bar display,
because the feature will also be scrapped.
Why bother when `-h` exists?

- [x] change license to MPL-2.0  and update copyright

- [x] terminal client: add a ':' to cmdline display
- [x] terminal client: fix cmdline feedback generating too many clear spaces
- [x] terminal client: fix old cmdline feedback persisting through new command
- [x] terminal client: add cursor during cmdline display
This is not using the "real" cursor,
because restoring that one is a non-trivial amount of work.

- [x] update license url in Makefile
- [x] add "clearall" command to also remove spawners
- [x] make cmdline ':' and '<' configurable
- [x] make status bar separator configurable
- [x] add more extreme / uppercase keybind versions

- [x] libcore: add Quicklime and Slaked Lime
This is much easier than actual Cement.

- [x] libcore: add random chance for alternative touch reaction product 2
This is so that the Slaked Lime + Carbon Dioxide -> Limestone reaction
doesn't always consume the Carbon Dioxide.
The creation of Quicklime also doesn't always create Carbon Dioxide.
The chance for both CO2 creation and consumption are now 5%.

- [x] ~libcore: remove chemical sim touch's parenting `if`~
It's NOT unnecessary. Without it, things react to `MAT_NONE`.

- [x] terminal client: add cmd for changing brush material
- [x] terminal client: add cmd for changing spawner material
- [x] terminal client: add toolswitch upon matswitch via command
- [x] terminal client: add cmd for changing material of current tool

- [x] terminal client: add cmd for setting the temperature of new dots
- [x] terminal client: rename temperature flag and variable to spawntemperature
- [x] terminal client: add app flags as constants / defines
- [x] terminal client: add cmd for setting the temperature of all current dots
- [x] terminal client: add cmd for setting the tickrate
- [x] terminal client: add cmd for setting the thermodelta

- [x] terminal client: add flags for various settings
- [x] terminal client: change short for thermo commands to contain "th"
This is to avoid incoming name collisions.

- [x] terminal client: add commands for tool radii
- [x] terminal client: add float parsing for various flags
- [x] terminal client: add newline char at end of error messages

- [x] move color blending from terminal client to libextra

- [x] terminal client: add flag to disable glowcolor
- [x] terminal client: add flag to disable all csi coloring

- [x] terminal client: add struct for tool options
- [x] terminal client: microoptimize an if

- [x] remove obsolete go workspace files

- [x] terminal client: add new flags to help text

- [x] terminal client: add cmds to set glowcolor

- [x] terminal client: add commands to help text
- [x] terminal client: add forgotten flag args to help text
- [x] terminal client: update keybinds in help text
Also split help string because ISO C99 supports only so much :/

- [x] ~terminal client: add a Tool overview to help text~
Tools are mentioned in the keybinds,
and it's pretty self explanatory what a "heater" does.

- [x] terminal client: add a Mat list to help text

- [x] terminal client: replace sscanf with strtoul for performance
- [x] terminal client: replace strtoul with custom conversion for performance
- [x] terminal client: add lookup table for int to str conversion
This replaces most snprintf calls in draw for performance.

- [x] terminal client: replace last snprintf with custom int to str conversion
Problem is it was sim speed, which was a float, not int.
I changed the display a bit.

- [x] ~performance: replace function pointers with ifs~
This **might** give about 2% performance with gcc -O3 and the likes... maybe,
but it screws tcc over big time.

- [x] terminal client: optimize `render_world`'s function pointer away
Will gcc devirtualize the function call? No. Does if work with tcc?
Fine, I'll do it myself.
Just have a loop for each case. No function pointers, no ifs, no tears.

- [x] terminal client: optimize `render_dot`'s no-color-ifs away
- [x] libcore: optimize `world_sim`'s body-sim-function-pointer away
- [x] terminal client: optimize `render_dot`'s switch for dot appearance away

- [x] add proper profiling procedure to Makefile
Also delete obsolete mock up file for terminal client.

- [x] update app variables in Makefile
Firstly prefix all names.
Secondly update the version to draw from most recent git tag.

- [x] terminal client: change about-print to be statically concatenated
This isn't super necessary but triggered me.

- [x] terminal client: DRY redundant resize code

- [x] terminal client: fix status-bar-overflow crash with too small terminals
It would overflow into the next line,
causing a heap-buffer-overflow on display string.
This adds a priority system for each label in the status bar.
The smaller the terminal gets, the more low priority things get hidden.

- [x] terminal client: fix cmdline-overflow crash with too small terminals
It would overflow, causing a heap-buffer-overflow on display string.
This shifts cmdline display, once it gets too long.

- [x] terminal client: fix tool-display-overflow crash with too small terminals
It would overflow, causing a heap-buffer-overflow on display string.
This just cuts tool-display off at the end.

- [x] terminal client: fix overflow crash from feedback with too small terminals
This just cuts feedback off at the end.

- [x] terminal client: fix missing int reset
This crashed resize code at a live resize.

- [x] terminal client: move world draw area calculation to resize code
I guess this is an optimization.

- [x] terminal client: fix world draw not spacing line remainders
If the world is smaller than the drawing area,
draw just keeps going instead of using spaces until next line.

- [x] terminal client: fix tool hover draw using total world width
This fixes live resize munting the tool hover draw.

- [x] terminal client: fix display string being allowed to shrink on resize
This fixes live resize crashes.

- [x] terminal client: fix tool hover size calculation using total world size
This fixes the tool hover draw going into next line after resizing down.

- [x] terminal client: add world view scrolling via right mouse button

- [x] terminal client: fix mouse scrolling not adjusting to scroll offset
- [x] terminal client: fix left mouse and hover not adjusting to scroll offset
- [x] terminal client: fix tool hover draw not adjusting to scroll offset
Funnily enough this bug only appeared after the previous two fixes,
because their wrong was its right.

- [x] terminal client: fix tool hover draw crash upon scroll close to border
This fixes a crash when scrolling the tool hover out of the screen.
This also moves tool hover points and its math where they are actually used.

- [x] terminal client: fix tool hover end point clasping
This fixes tool hover draw possibly overflowing line after scroll.
This also fixes a crash related to either rapid up-resizing,
or up-resizing with the cursor being near the border.

- [x] terminal client: fix crash when up-resizing after scroll

- [x] terminal client: remove warning about unused params
I initially added them,
because they were used and then not within a single change.
I then left them in regardless,
thinking I will use them for the other resize/scroll changes,
which didn't happen.

- [x] terminal client: remove warnings about functions with empty param lists

- [x] terminal client: add world view scrolling via keyboard input
h j k l keys can't get direct binds for this,
because ctrl-j literally just sends '\n'.
So for keyboard input, scrolling happens on demand,
when the cursor would leave the visible range.

- [x] terminal client: add material picking on middle mouse

- [x] terminal client: update help text, adding mouse actions

- [x] libcore: fix grains displacing each other

- [x] ~terminal client: fix `strncpy` misuse in `string_cat`~
This fixes an unnecessary gcc-only compile warning for the release build,
about `copy_len` not being worthy to be used in `strncpy`,
since its value isn't (based on?) `dst_size`.
Changing this would require putting a null byte in `src`,
which requires it to be not const anymore. This is dumb and annoying.
For this and another reason too, I just got back to using clang.

- [x] fix restrict pointer parameter formatting

- [x] terminal client: optimize `string_cat`, replacing `strncpy` with `memcpy`
This should be faster, without changing practical robustness,
since we always know how long the string is, thanks to the prior `strlen`.
This... *sigh* also fixes the dumb gcc stringop-truncation warning for good.

- [x] ~fix odd displacement of grains they fall into a warmer gas or liquid~
This just so happens to be fixed with 71d740c20bc197190d2f3a05e222c1c305efd825.

- [x] libcore: fix melt decomposition skip
When spawn temperature is high enough to boil,
the natural check for melt decomp doesn't run.
This check now also runs upon spawn explicitly.

- [x] terminal client: fix melt decomposition skip from temperature commands

- [x] update README and add a CONTRIBUTING text
- [x] add install procedure to Makefile and update the README

- [x] replace tickrate-sim-subsample system with classic frame- and tickrate
This changes things around to be probably a lot more understandable,
because it's so classic too.
From now on we have a framerate (prior tickrate),
and a tickrate (prior sim-subsample... kind of).

This decouples sim speed from the frame rate,
allowing Termux users to have a reasonable sim speed,
since its color interp, and therefore framerate, is too slow.

"But what about the imprecision concern,
that spawned sim-subsample in the first place?"
Pff, whatever.
That was an autistic need, kneecapping actual needs.

- [x] terminal client: add a framerate command

- [x] change `make install` to use the release build flags

- [x] fix thermotool speed depending on machine performance
This replaces the dopey thermo-delta, a relic from sim-subsample days,
with a thermo-rate.
The bug could also be achieved by manually lowering the FPS limit.

- [x] add demo video to README

- [x] buff default thermorate
Originally this felt more in line with v0.6, but it's just too slow.

- [x] change default frame- and tickrate for lower battery drain
Tickrate of 24 was the default forever, so it's restored.
An uncapped framerate for a terminal app is of questionable necessity.

- git tag to update APP_VERSION

# Pyro Update

- replace current arg handling with flag std lib package ?
No. Makes having shortcuts very weird. Doesn't decrease complexity. Too stiff.  

- [x] add scrollwheel to scroll ui.TileSet
- [x] add scrollwheel to increase/decrease tool radius

- [x] decouple world updates from general app updates
I want the ui to have at least 120 updates. This way brushe usages are nicer.
This also comes with a speed up of the default world update rate from 24 to 30.
This is done to keep the world update a fraction with the factor of 2.
Otherwise things aren't properly timed.

- [x] split World.Tick, into one for essential updates, one for simulation
Also put the pause sys back into main.
This also resolves some minor visual lag on low tickrates,
since World's color updates now match the ui updates.

- [x] add further mat weight loss for gases being heated up
Huzzah! Another fictional formula.
This one can even cause gases with negative weight,
if the temperature reaches the 5000C region.
It doesn't cause anti-gravity. So clearly it's fine.

- [x] add experimental fire
Also fix an issue with one-way chemical reactions.
Also add methane and carbon dioxide.
Fire still lacks visuals and reliability.

- [x] flatten conduction values
This mostly affects what is a gas under room temperature and pressure.
This brings them into the
"I can see heat exchange happen before I need to go to bed" realm,
and brings a much more realistic looking burning speed and consistency.

- [x] add glow via temperature system
Replace solid, liquid, and gas RGBs with a generic glow by temperature system
Draper point = 798 K = temperature at which things start to glow
Wiens displacement law = 2898000 / Kelvin = function to determine wavelength in nm
violet 380 - 440 nm | 7626.32 - 6586.36 K
blue   440 - 485 nm | 6586.36 - 5975.26 K
cyan   485 - 510 nm | 5975.26 - 5682.35 K
green  510 - 565 nm | 5682.35 - 5129.20 K
yellow 565 - 590 nm | 5129.20 - 4911.86 K
orange 590 - 625 nm | 4911.86 - 4636.80 K
red    625 - 740 nm | 4636.80 - 3916.22 K
Instead of doing expensive HSV stuff for temperature based glowing,
we prepare an array of glow colors,
which we then iterate through based on dot temperature.

- [x] fix glow far below draper point
Technically it's just working around ebitengine,
blending colors that have 0 alpha.

- [x] use Kelvin instead of Celsius in mat math
- [x] add check to cool brush against negative values
This replaces a check against negative glow colors.

- [x] update copyright

- [x] seperate tool hover drawing into own layer
Fixes tool hover zone being drawn over by glow.
Also adding transparency to tool hover draw.

- [x] fix world simulation zone size

- [x] optimize the row direction switch of world simulation

- [x] fix chemical reaction overreach

- [x] fix negative temperature given via flag
This also changes the interpreted temperature unit to Kelvin.

- [x] replace mat.None drawing with an actual background

- [x] decrease max alpha of glow
This greatly helps with visual distinction.

- [x] adjust blend factor for world image layers
To demonstrate and increase visuals the colors have been adjusted here.
Most gases had been a hard coded dark blue so far, assuming a black background.
Now that the background could change so should the gases look.

- [x] add dot alpha loss for aggregate state change
Plus adjusting dot colors once more.

- [x] fix some wrong melt- and boilpoints

- [x] fix panic when scrolling down on an empty ui.TileSet

- [x] generalize mat's oxidation reaction code
This allows for oxidation to be a declarative property.
This also removes Hydrogen's incorrect oxidation for now.

- CANCELLED: fix stack collapse bleeding through diagonal surfaces
Changing the stack collapse to move sideways then fall,
with more ifs solve the problem, but decrease performance.
The fix also differs quite a bit per aggregate state. This is annoying.
Just canonically accept diagonal surfaces to be open.

- [x] add proper hydrogen oxidation

- CANCELLED: use actual values for oxidation speed
Couldn't find data.

- [x] update demo.gif and description in README

- [x] set version to 0.6

# Thermo Update

- [x] make liquid and gas stack collapsing not ignore grains anymore
- [x] fix phys updates going from left to right instead of bottom to top
This showed most obviously in grain stack collapsing,
thus teleporting grains to the bottom right of the stack.

- [x] add + and - keybinds to change tickrate

- [x] add temperature to live dots

- [x] fix grain stack collapsing bias
It was following the horizontal "applyGravity" loop, which it still does,
but now the direction of which gets shuffled.

- [x] add aggregate state variation to live dots

- [x] add basic thermal conduction

- [x] fix improper dot clear on chemical reactions and erasing

- [x] add thermal conductivity values to material properties and calculation
- [x] add thermal vision

- [x] add world bg sys and specific thermal vision bg

- [x] fix non-gravity on every 2nd row of left border

- [x] add preview for tool hoverzone

- [x] fix pause skipping dot color updates

- [x] fix clicks on world's first col and row not doing anything

- [x] fix pause not effecting thermal conduction

- [x] add None to spawner mats
This also lead to the removal of the MsNone state,
which since dynamic temperatures got too error prone anyway.

- [x] add weight loss for warmer materials, upon state change
This comes with generalized displacement checks.

- [x] unify dot updates into world.Tick
This causes a reduction of individual loops, thus reducing None checks,
theoretically improving performance.

- [x] add tool to manipulate temperature of dots

- [x] add arg "-temperature"

- [x] add tool tile bg

- [x] set version to 0.5
Also add a new demo image.

# Solid Update

- [x] remove world size args
- [x] make all args single hyphen

- [x] make fullscreen default
- [x] add arg "-window" "-windowed"
- [x] add arg "-noborder"
Also fix "-window" flag stopping arg parsing.
- [x] add arg "-width" "-W"
- [x] add arg "-height" "-H"
- [x] update help text to show which arg needs a parameter

- [x] add UI base
- [x] refine UI base and add basic data structs
- [x] add basic tile drawing

- [x] nuke everything, begin again
- [x] rewrite world
Also I feel very dumb for how I used to think `go:generate` works.
Also also the chemical reactions in the C version must have been bugged,
without me knowing it.
The indexing was wrong, but it didn't trigger fsanitize... Too bad.

- [x] add tool images
- [x] add UI base
	- [x] add ui tileset
	- [x] add basic ui layout
- [x] precalculate geoMs of Tool- and Matbox
- [x] properly fit Matbox
- [x] add material images
- [x] add basic mat image generation
- [x] add color swapping to mat image generation

- [x] add click handling to TileSet
- [x] make game data mutable to its Update function
- [x] fix TileSet cursor drawing
- [x] fix TileSet click not applying an offset for Tile determination
- [x] fix TileSet click going past visible tiles
- [x] add a world instance back into the whole thing
- [x] add brush tool function
- [x] add eraser tool function
- [x] change mouse input to be instant and perpetual
Also increase eraser tool radius.

- [x] add Matbox filter (depending on current tool)
- [x] improve handling of visible tiles and mats
- [x] add spawner tool function

- [x] add arrow keys to control tool and mat switching

- [x] add arg "-wideui" and "-tallui" and update help
Also add missing help text for arrow keys.

- [x] fix args "-v" "-version" not cancelling further execution

- [x] set version to 0.4

# Gasy Update

- [x] add a none mat state for the none mat

- [x] add server client split
Server calculates dots.
Default client draws them to screen via SDL,
and is listens to localhost.
Other clients may draw them to a console or print them or whatever.
I won't tell you what to do.
	- [x] add actual networking

- [x] improve memory layout of world and TCP read/write of world

- [x] add argument for setting ip address on client
- [x] add argument for setting port on client and server

- [x] add iron and solid dots

- [x] change license to LGPL-2.1-only

- [x] add oxygen, hydrogen and gas behavior

- [x] add reaction to oxygen meeting hydrogen

- [x] fix arg --tickrate missing
I forgot to bring it from server.c.

- [x] set version to 0.3

# Liquid Update

- [x] add water

- [x] fix visual flickering

- [x] rework movement and collision to be MUCH simpler
No more floats. No velocities. Just a simple matrix.
A dot always tries to move every tick.

- [x] add material displacement

- [x] add more readable way of declaring material properties

- [x] fix sdl.Surface "frame" not being freed

- [x] add pause button

- [x] add stack collapsing via gravity
	- [x] fix liquid collapsing incorrectly iterating loops
	- [x] fix grain collapsing making grains jump up
	- [x] fix basic liquid collapsing
	- [x] fix grain collapsing being blocked by something
	- [x] fix grain collapsing letting dots disappear

- [x] add arguments for
	- [x] tickrate
	- [x] dotscale
	- [x] world_width
	- [x] world_height
	- [x] help print
	- [x] version info print

- [x] change dotscale to world_scale

- [x] set version to 0.2

# Base (done)

+ remove Godot implementation, see docs/reworks.md

Also add basic data models in Go.

+ add graphics

+ add dot velocity and movement

This also caused the implementation of a fixed tick- and framerate.
Velocity pretty much only makes sense as a float,
which caused the obsolescence of the world data type,
which was initially meant as a way to quickly index via position.

+ fix dot draw ignoring gfxScale in regards to pos
+ add gravity
+ add timescale
+ add bounds collision
+ add ground friction
+ check if gravity calculation makes sense

+ enforce new formatting for function declarations

Putting the first parameter already on a new line,
and the closing parenthesis with return type and opening bracket on a
new line fixes everything I disliked so far.
There is a clear cut between params and function start,
which often is var declarations.
No more weird alignment because of first param vs the other.

+ add dot collision

+ add about print argument

Also add quit keybind (ESC), and
set version to 0.1
