# Hailo!

![Screenshot](Screenshot.jpg)

Hailo! is a modified version of [BumbleBe](https://codeberg.org/nikisoft/BumbleBe) 1.8.1 by Niklas Poslovski, licensed under GNU GPL v3. Forked by Akakor on 2026-11-28. Full change history: https://github.com/12akakor/Hailo/commits/main

## Disclaimer
Hailo! works pretty well, but it is not perfect. If you choose to use it, you take all responsibility for anything bad that might happen on yourself. It might crash your system. It might format your hard drive. It might eat your files. It might buy the Statue of Liberty and bill your credit card. It might puncture your tires. If it does any of the above, e-mail and let me know, as I'll be terribly impressed... but in any case, if that or anything else bad happens to you, I'm sorry, but it's not my fault! You have been warned.

Of course, if it actually does any of that stuff, there are probably major problems...  :-)

## Building
To build a (release) binary from source, simply run:
```
make
```
To build a debug binary with additional warnings and debugger symbols, run:
```
make debug
```
To build a HPKG that you can install on your system, run:
```
make package
```
Note that Hailo! will fail to find translations and sounds if no package of it is installed, unless you copy the catalogs and sounds at the correct `non-packaged` locations by hand.

## Changelog

[See CHANGELOG.md](CHANGELOG.md)
