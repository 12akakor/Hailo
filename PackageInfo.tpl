name			$(NAME)
version			$(VERSION)-1
architecture	$(ARCH)
summary			"Instant messenger for RenkuOS/Haiku"
description		"Chat with your friends in nostalgia, feel the popular chat networks of the 90s again."
packager		"12akakor"
vendor			"12akakor"
licenses {
	"GNU GPL v3"
}
copyrights {
	"$(YEAR) 12akakor, based on Nikisoft Systems"
}
provides {
	$(NAME) = $(VERSION)-1
}
requires {
	haiku
	msttcorefonts
}
urls {
	"https://github.com/12akakor/Hailo"
}