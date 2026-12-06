# DM Tic 2.01.29

DM Tic is a [FidoNet](https://en.wikipedia.org/wiki/FidoNet) file echo processor written by me between 1997-1999. File
echos were a way to share files to subscribers by sending them [uuencoded](https://en.wikipedia.org/wiki/Uuencoding)
among regular text messages. Even new versions of DMTic itself were distributed that way.

This checkout is a native POSIX port of the source. The historical makefiles in `legacy/` are reference material, not
supported build targets.

Those were the times when I was learning how to write in C and this project was my exploration path. It was inspired by
the same desire to create something more suitable for my case, that drives many creations in the AI area. Improvements
to the existing software, like AllFix, was noticeable enough though and made it popular among Russian FidoNet nodes.

I used the "DM Soft" as a copyright holder name, which was a collaboration between me and my friend. Together we had a
handful of fit-purpose utilities written, like MP3-tagger, but most of it was lost to obsolence.

## License

DM Tic is licensed under the GNU General Public License, version 3 only (`GPL-3.0-only`). See [LICENSE](LICENSE) for the full text.

## Build and try it

Use a C compiler and Make. Python 3 is needed only for tests. The port was verified on arm64 macOS.

```sh
make
./build/dmtic --help
make test

make stage TEMPLATE_LANG=ru TEMPLATE_STYLE=advanced
DMTICPATH="$PWD/build/run/ru/advanced" ./build/dmtic HAND 2:999/2 %HELP
```

The example uses fictitious addresses and writes its reply to `build/run/ru/advanced/outmail/`. It does not need a
mailer or Internet access. Set `DMTICPATH` to the directory containing `DMTIC.INI`, `DMTLINKS.INI`, and `DMTAREAS.INI`
for commands other than help. Use POSIX paths and exact filename case in config files and `.TIC` payload references, and
keep paths short: the original program still has fixed-size buffers.

## Templates and encoding

`make stage` copies one set of runtime templates, rather than compiling them into the executable. It defaults to
`TEMPLATE_LANG=en` and `TEMPLATE_STYLE=basic`; the available languages are `en` and `ru` and the styles are `advanced`,
`basic`, and `simple`. Each combination gets its own directory under `build/run/`, and staging does not overwrite
existing `.INI` files. For an existing installation, point the template entries in its config at the staged `.tpl`
files. Plain-text announcements look for `templates/announce.tpl` under `DMTICPATH`.

The recovered source comments and original templates were decoded from CP866. The Russian and English templates are
paired by relative filename under `templates/ru/` and `templates/en/`; both are UTF-8 with LF line endings. The existing
Russian and English runtime message tables are in `src/language.c`. English translations of the original Russian code
comments are in [the source comment guide](docs/source-comments.md).

Generated text can contain UTF-8. The port does not negotiate legacy character sets with FTN peers or convert old
message bodies from CP866/Windows-1251. Do not mix these UTF-8 runtime files with the original DOS executable without
transcoding copies. Build and template tests do not establish interoperability with historical mailers, Linux, or all
`.MSG`/`.PKT` and outbound modes. Use a disposable spool and trusted configurations for testing; legacy archiver and
automation settings can run external commands.
