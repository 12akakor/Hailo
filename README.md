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

### Stuff you really need to know before using this thing:

While Hailo! is pretty stable, it's not perfect! It works very well for me and most other people, and have spent some serious time whumping away on the stability issues, and it's much improved... but there are still some improvements I can make.

To do this, I need your help: if Hailo! crashes on you, send me a stack crawl! This is actually pretty easy... I have included information on how to do it in the file named "In case of crashes..." Also, please send me bug reports when anything weird happens. Chances are I know about it, but the more info I can get the easier it is to fix.

What to do if Hailo! crashes:  
Check out the file named "In case of crashes..."

## Bug Reports!
It would bring me endless joy if you would submit bug reports when you find a problem. Include common sense stuff like,

1. What were you doing when the problem occurred?
2. Can you reproduce the problem reliably (a biggie!!)
3. Basic system information.

Please don't send me information about things that don't work yet; believe me, I know more about that than you do! But if you find something you think is a bug, by all means, submit it! Send all that to <support@nikisoft.one>.

## Contact Info
The Hailo! page is currently not available, but you can PM @nipos on the Haiku Community (https://discuss.haiku-os.org) or BeOS & Haiku City (https://beos.retro-os.live) or send a email to <support@nikisoft.one>.

Don't hesitate to send in suggestions, ideas... anything you think will be helpful. No, really! I love getting email from users... it makes me feel all warm and fuzzy. And sometimes I miss the most obvious ideas, so I need your input!
