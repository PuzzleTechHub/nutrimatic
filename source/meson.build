project(
  'nutrimatic', ['cpp'],
  version: '0.1',
  default_options: [
    'cpp_std=c++17',
    'warning_level=3',
    'werror=true',
  ],
)

# Disable warnings that openfst headers trigger
if meson.get_compiler('cpp').get_id() == 'clang'
  # clang-only args
  extra_toolchain_args = ['-Wno-deprecated-copy']
else
  # gcc-only args
  extra_toolchain_args = [
    '-Wno-dangling-pointer',
  ]
endif
project_args = [
  '-Wno-ignored-qualifiers',
  '-Wno-sign-compare',
  '-Wno-overloaded-virtual',
  '-Wno-unused-parameter',
  '-Wno-vla',
] + extra_toolchain_args

add_project_arguments(
  project_args,
  language: ['cpp'],
)

fst_dep = dependency('openfst')
icu_dep = dependency('icu-i18n')
tre_dep = dependency('tre')
xml2_dep = dependency('libxml-2.0')

index_lib = library(
  'index',
  ['index-reader.cpp', 'index-walker.cpp', 'index-writer.cpp'],
)

corpus_lib = library(
  'corpus',
  ['corpus-filter.cpp', 'corpus-reader.cpp'],
  dependencies: icu_dep,
)

search_lib = library(
  'search',
  ['search-driver.cpp', 'search-printer.cpp'],
  link_with: [index_lib],
)

expr_lib = library(
  'expr', [
    'expr-anagram.cpp',
    'expr-filter.cpp',
    'expr-intersect.cpp',
    'expr-optimize.cpp',
    'expr-parse.cpp'
  ],
  link_with: [search_lib],
  dependencies: fst_dep,
)

foreach p : ['remove-markup']
  executable(p, p + '.cpp', dependencies: [tre_dep, xml2_dep], install: true)
endforeach

index_exes = {
  'make-index': executable(
    'make-index', 'make-index.cpp',
    link_with: [corpus_lib, index_lib],
    install: true,
  ),
}
foreach p : ['merge-indexes', 'dump-index', 'explore-index']
  index_exes += {p: executable(p, p + '.cpp', link_with: index_lib, install: true)}
endforeach

foreach p : ['find-anagrams', 'find-phone-words']
  executable(p, p + '.cpp', link_with: search_lib, install: true)
endforeach

foreach p : ['find-expr', 'test-expr']
  executable(p, p + '.cpp', link_with: expr_lib, dependencies: fst_dep, install: true)
endforeach

python = import('python').find_installation()
test('fold', python, args: [
  files('test-fold.py'),
  index_exes['make-index'],
  index_exes['dump-index'],
  files('fold-cases.tsv'),
])
