# Changelog

### What's new in version 2.0.0:
- Rename and rebrand from BumbleBe to Hailo! for RenkuOS/Haiku.
- Add Akakor to the About window with a link to the source, and add a GPLv3 modification notice.
- Fix crashes from long chat messages, long HTML tags and attributes, long buddy names and bad login replies.
- Fix group deletion, a buddy-list lock deadlock and chat windows that were not all closed on logout.
- Write settings more safely: escape XML text, write to a temporary file first, keep edits when signing in again with the same name.
- Cap chat history, delete about 600 lines of dead code, and fix the smaller issues listed above.

### What's new in version 1.8.1:
- Implement text formatting toolbar in chat window.
- Remove old "Style" menu for formatting text from chat window.
- Add support for formatting text in the profile.
- Add support for formatting text in away messages.
- Make "is typing" and "has paused typing" strings translatable.
- Fix creating preferences folder, a bug was introduced there with the rename.

### What's new in version 1.8.0:
- **Rename and rebrand to BumbleBe.**
- No changes in functionality intended.

### What's new in version 1.7.1:
- Fix loading resources when running the application from a non-standard path.
- Fix crash when deleting a group that still has buddys.
- Allow shrinking chat windows again after messages have been sent.
	- This was broken before, so that every new message locked the minimum window size to the current one, you could then make it even bigger, but not smaller again.
- Show profile message and away message (if away) in the "Get User Info" window.
- Open links only on left click, do nothing on right/middle click.
- Switch to different color scheme as default if dark system colors are used.
	- If you have used BumbleBe before, the light default colors may have already been written to your configuration, so that you don't see a difference here.
- Fix some broken combinations of custom font face, size and color in the same message.
- Add "Get a Screen Name" and "Forgot Password?" links, shown only if the default server is used.
- Correctly load per-user settings and saved password when switching between accounts in the login window.
- Add translations for the new strings in English and German.

### What's new in version 1.7.0:
- **Rewrite the whole UI to make use of Haikus Layout Kit, rather than hardcoded coordinates.**
- Implement support for HiDPI screens by scaling everything depending on the font size.
- Move the Changelog into a separate file and reorder it to begin with the latest version.
- Replace custom `MakSplitterView` in the ChatWindow with native `BSplitView`.
- Integrate `PopupTextControl` to improve the combined text input+dropdown thingy for the username.
- Make sure new windows always open within the visible area.
- Let the TrayIcon scale based on the DeskBars `MaxItemWidth()` and `MaxItemHeight()`.

### What's new in version 1.6.3:
- Automatically detect https:// links just like the http:// ones, and make them open the browser on click.
- Enable the commented-out "Style" menu in chat windows and implement the missing pieces for it to work.
- Add support for strikethrough text (needs [hrev58553](https://git.haiku-os.org/haiku/tag/?h=hrev58553) at least).
- Add the previously unused Idle Detector input filter to the package.
- Make the login progress status text visible.
- Add translations for the new strings in English and German.

### What's new in version 1.6.2:
- Replace password input to solve a bug with Copy & Paste.
- Fall back to English if system language is unsupported.
- Add support for different font families in messages.
- Look for sounds at the right directories using `find_paths` - How could the old code ever have worked?
	- You still don't get sound yet as a [Pull Request](https://review.haiku-os.org/c/haiku/+/8776) to Haiku that implements `play_sound` still needs to be merged.
- Automate generation of debug builds and packages, and document building.

### What's new in version 1.6.1:
- Add support for Haiku system colors.
	- That means full support for dark mode!
- Switch from custom translation library to Haiku LocaleKit.
- Allow switching between system DNS and proxy DNS when using a proxy.
- Minor fix of the window size of the ColorPicker.

### What's new in version 1.6.0:
- New maintainer again, added me to the credits.
- Switch default server to [PhoenixIM](https://phoenixim.ddns.net) / `iwarg.ddns.net`, AOL AIM is dead.
- Change license to [GNU GPL 3.0](LICENSE), previously no license was specified.
- Add Spanish translation (thanks cocobean).
- Fix compiler error related to wrong function return types
- Fix tons of compiler warnings that appear with GCC 13.
- Fix application crash when opening the Setup window.
- Fix connection not working at all.
- Fix proxy port setting always resetting to default 80 or 1080 (only do that when switching between HTTP and SOCKS5 proxy if no custom port is set)
- Fix SOCKS5 proxy support, improve error handling for HTTPS proxy.
- Drop compatibility #ifdefs for pre-BONE BeOS - Everyone should be using Haiku nowadays.

### What's new in version 1.5.6:
- Enough with this -beta# nonsense.  This is 1.5.6.  The -beta# tag will only return in releases that are for testing only.
- First, some old bugs, all brought to me by NathanW (via BeShare):
	- Parts of the "Get Info" window were created in the wrong order, causing display errors on Dano and its ilk.
	- A fencepost error in the HTML parsing code made the formatting go screwy.
- The networking threads have been fixed to syncronise properly during logon.
- Semi-real rate limiting, for the internal components.  It's still possible for you to exceed the limit and get that nice message from the server.
- Local storage of the buddy list makes a return.  It turns out that I suck at this programming thing :)
- Because of this, you can once again set the order of the list.  But that's only locally, because SSI doesn't allow for rearranging very nicely.
- Useless update for this release: Add my name to the About box.  I deserve some credit, don't I?

### What's new in version 1.5.6-beta1:
- Server-Side-Information support added.  Yes, that means we load and store the buddy list from the Oscar servers.  w00t.
- Put a real fix in for the incompatible Dano (and Zeta?) system headers (thanks to scanty@BeShare)
- Subsequently, the "Dano Headers/" directory has been removed.
- Imported revised PrefsManager code from 1.5.5.  Now schtuff works.
- Invalidate the information window after loading, to ensure a screen refresh (again: scanty@BeShare)
- Blew away the BeIDE project files.  We use the makefile-engine now, which means that PPC support should work 'right out of the box.'

### What's new in version 1.5.6-beta0:
- Sorry about the crappiness of 1.5.5... 1.5.6-beta0 is 1.5.2 with enhancements from the 1.5.5 series rolled back in.
- Buddy information bubbles are re-enabled.  They even work on Dano.  Who the hell knows about Zeta.
- Logging and Buddy Icons have not been rolled in, a proper implementation having not yet been written.
- Logon fixed to not go too fast for AIM.
- Turkish language file added (thanks to bauhaus)
- Italian language file added (thanks to Mattia Tristo)
- MD5 code added for later logon method upgrade.
- Set up the Idle Time Filter for PPC compile.  ...and include it in the package builder.

### What's new in version 1.5.5-beta2:
- Reorganised the code.  All those files in a single directory wasn't easy to work with.
- Internationalised the Logging and Buddy Icon preference panels.
- Logging and Buddy Icon preference panels are finished and functional.
- Figured out the problem with Dano builds: Broken Be headers.  Look in `Hailo! 1.5.5 Source/Dano Headers/` for a fix.
- With the addition of more configuration, the language files need to be updated.
- No HTML option is now globally configurable.
- Logging can be turned off on a per-conversation basis.
- Finally added my name to the About box (because that's important :)).

### What's new in version 1.5.5-beta1:
- Sorry, the last release truly was beta.
- <, >, & can all be used without escaping, if the "No HTML" option is enabled. There's no global option for it, but under the Window menu of a chat window, it's there.
- Alt-H switches the "No HTML" mode.
- Adding configuration for logging (select the save directory).  It may or may not work.
- The default logging directory was changed, to lay things out cleanly.
- More code in the Buddy Icon area.  Chat windows have the icon "well" needed to display icons later.
- In the last version, the bubble that pops up when hovering over a buddy in the buddylist was disabled.  This is because of a bug on Dano and some BONE systems.
- Throw a translatable image in `/boot/home/hailo_icon` and watch the icon show up... :)
- Some Style code was re-enabled, which doesn't work yet.  It will be fixed.

### What's new in version 1.5.5-beta0:
- First release in nearly two years (so, we skip two versions)
- New maintainer (as it stands now): Kyle Donaldson <gile@uselink.net>
- Compiles (and runs!) on Dano and/or BONE
- A configuration bug made evident in Dano fixed (a BString problem).
- YLanguageClass replaced with a compatible, yet open-source version. This could possibly mean a PPC version, since YLanguageClass looks to be x86 only.
- Automatic conversation logging support.
- Configuration interface for Buddy Icons is there, without the backend support.  Yet.
- Random code cleanups.

### What's new in version 1.5.2:
- New German language file (courtesy of Daniel Warmuth)
- Now works on the latest copy of BONE (courtesy of Peter Folk)
- Some other minor bug fixes (courtesy of me)

### What's new in version 1.5.1:
- Fixed the really stupid "backwards /me" bug
- Fixed a UI problem with the French translation in the Buddy List Editor
- Now installs into `/boot/apps` instead of `/boot/beos/apps` (whoops!)
- Added "how to translate" file

### What's new in version 1.5:

A lot! Virtually every part of the code has been reworked, and the end result is *much* nicer than the previous version. Here's a short list of what's new:

- Many, many, many, many bugfixes
- New graphics and sounds that are AOL-free
- Drag-and-drop buddy list reordering (in the Buddy List Editor)
- Much more stable
- Can be translated into any language (comes with English and French)
- A bunch of user interface improvements
- And a whole lot more!