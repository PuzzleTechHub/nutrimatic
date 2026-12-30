# The source for [Nutrimatic](http://nutrimatic.org/)

### Build from source (the easy scripted way)

(If this doesn't work for you, see the manual steps below.)

1. You'll need a working C++ build system; for Debian/Ubuntu:
   ```
   sudo apt install build-essential curl pkg-config
   ```

2. Install [mise-en-place](https://mise.jdx.dev/) as a tool installer:
   `curl https://mise.run | sh` (or see
   [other install methods](https://mise.jdx.dev/getting-started.html))

3. Run `./dev_setup.py` which will install various dependencies locally

4. Then run `conan build .` which will leave binaries in `build/`

### Build from source (the hard manual way)

(The scripted path above is easier! But maybe that's too magical,
or you don't like mise...)

1. As above, you'll need C++ build tools

2. Use a modern version of Python (this was tested on Python 3.14)

3. You probably want to set up a
   [Python venv](https://docs.python.org/3/library/venv.html)

4. Install [Conan](https://docs.conan.io/2/), [CMake](https://cmake.org/), etc:
   `pip install -r dev_requirements.txt`

5. Configure Conan to build on your machine (if you haven't already)
   ```
   conan profile detect
   conan profile path default  # note the path this outputs
   ```

   Edit the file listed by `conan profile path default` to set
   `compiler.cppstd=17` (or `gnu17`)

6. Install C++ dependencies: `conan install . --build=missing`

7. Then run `conan build .` which will leave binaries in `build/`

### To build an index

To actually use Nutrimatic, you will need to build an index from Wikipedia.

1. Download the latest Wikipedia database dump (this is a ~20GB file!):

     ```
     wget https://dumps.wikimedia.org/enwiki/latest/enwiki-latest-pages-articles.xml.bz2
     ```

     (If this looks like it'll take hours, Wikimedia may be throttling you;
     you can look for a
     [mirror closer to you](https://dumps.wikimedia.org/mirrors.html).)

2. Extract the text from the articles using
   [ruwex](https://crates.io/crates/ruwex)
   (this generates ~12GB, and can take a while).
   First install Rust's `cargo` if you don't have it,
   using [rustup](https://rustup.rs/):
   `curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh`.
   Then:

     ```
     cargo install ruwex
     wikiextractor --no-templates enwiki-latest-pages-articles.xml.bz2
     ```

   This will write many files named `text/??/wiki_??`.

3. Index the text (this generates ~100GB of data, and also takes hours!):

     ```
     find text -type f | split -n l/8 - shard.
     for s in shard.*; do
       xargs cat < $s | build/make-index wikipedia-${s#shard.} &
     done; wait
     rm shard.*
     ```

   This splits the input into 8 shards and indexes them in parallel
   (change the 8 to suit your CPU cores), and will write many files named
   `wikipedia-??.?????.index`.

   `make-index` reads the text as UTF-8 and indexes ASCII letters and digits.
   Other letters are folded to ASCII where they have an ASCII form (with ICU:
   Unicode NFKD, accents dropped, then the Latin-ASCII transliteration), so
   `Beyoncé` is indexed as `beyonce` and `Straße` as `strasse`. Symbols (`™`,
   `©`) separate words, and text in other scripts isn't indexed.
   `source/fold-cases.tsv` has examples, which `meson test -C build` checks.

4. Merge the indexes; I normally do this in two stages:

     ```
     for x in 0 1 2 3 4 5 6 7 8 9
     do build/merge-indexes 2 wikipedia-*.????$x.index wiki-merged.$x.index
     done
     ```

     followed by

     ```
     build/merge-indexes 5 wiki-merged.*.index wiki-merged.index
     ```

   There's nothing magical about this 10-batch approach, you can use
   any strategy you like. The 2 and 5 numbers are phrase frequency cutoffs
   (how many times a string must occur to be included).

5. Enjoy your new index:

     ```
     build/find-expr wiki-merged.index '<aciimnrttu>'
     ```

### Serving the web interface

If you want to run the [nutrimatic.org](https://nutrimatic.org/) style
interface, point a web server at the `web_static/` directory, and for
root requests have it launch `cgi_scripts/cgi-search.py` with
`$NUTRIMATIC_FIND_EXPR` set to the `find-expr` binary and `$NUTRIMATIC_INDEX`
set to the index you built.

(You might want to use `install_to_dir.py` which will copy executables,
CGI scripts, and static content to the directory of your choice.)

For example, you could adapt this [nginx](https://www.nginx.com/) config:

```
location /my-nutrimatic/ {
  # Serve static files (change /home/me/nutrimatic_install to your install dir)
  alias /home/me/nutrimatic_install/web_static/;

  # For root requests, run the CGI script
  location = /my-nutrimatic/ {
    fastcgi_pass unix:/var/run/fcgiwrap.socket;
    fastcgi_buffering off;  # send results as soon as we find them
    include /etc/nginx/fastcgi_params;
    gzip off;  # gzip compression also causes buffering

    # (change /home/me/nutrimatic_install to your install dir)
    fastcgi_param SCRIPT_FILENAME /home/me/nutrimatic_install/cgi_scripts/cgi-search.py;
    fastcgi_param NUTRIMATIC_FIND_EXPR /home/me/nutrimatic_install/bin/find-expr;

    # (change to wherever you put your index file)
    fastcgi_param NUTRIMATIC_INDEX /home/me/nutrimatic_install/wiki-merged.index;
  }
}
```

### Reproducing public versions

If you want to reproduce historical results from the website, you need
to build an index from the corresponding Wikipedia data dump using
compatible index building and searching logic:

* [nutrimatic.org/2016](https://nutrimatic.org/2016) (Dec 2016 - Feb 2024):
  [historical code](https://github.com/PuzzleTechHub/nutrimatic/tree/0026122178539734d49d5654499879d8fc1709a7)
  with [enwiki-20161101](https://archive.org/details/enwiki-20161101)
  ([discussion](https://github.com/PuzzleTechHub/nutrimatic/issues/14))
* [nutrimatic.org/2024](https://nutrimatic.org/2024) (Feb 2024 - current):
  [main branch](https://github.com/PuzzleTechHub/nutrimatic/)
  with [enwiki-20231201](https://dumps.wikimedia.org/enwiki/20231201/)
