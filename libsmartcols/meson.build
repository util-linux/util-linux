dir_libsmartcols = include_directories('.', 'src')
dir_tre_regex = include_directories('../lib/regex')

defs = configuration_data()
defs.set('LIBSMARTCOLS_VERSION', pc_version)

subdir('src')

scols_bison = generator(
  bison,
  output : ['@BASENAME@.c', '@BASENAME@.h'],
  arguments : ['@INPUT@', '--output=@OUTPUT0@', '--defines=@OUTPUT1@'])
scols_parser_c = scols_bison.process('src/filter-parser.y')

scols_flex = generator(
  flex,
  output : ['@BASENAME@.c', '@BASENAME@.h'],
  arguments : ['--outfile=@OUTPUT0@', '--header-file=@OUTPUT1@', '@INPUT@'])
scols_scanner_c = scols_flex.process('src/filter-scanner.l')

lib_smartcols_sources = '''
  src/smartcolsP.h
  src/iter.c
  src/symbols.c
  src/cell.c
  src/column.c
  src/line.c
  src/table.c
  src/print.c
  src/print-api.c
  src/version.c
  src/calculate.c
  src/grouping.c
  src/walk.c
  src/init.c
  src/filter.c
  src/filter-param.c
  src/filter-expr.c
'''.split() \
  + scols_parser_c + scols_scanner_c

lib_tre_regex_sources = files(
  '../lib/regex/regcomp.c',
  '../lib/regex/regexec.c',
  '../lib/regex/regerror.c',
  '../lib/regex/tre-ast.c',
  '../lib/regex/tre-compile.c',
  '../lib/regex/tre-match-approx.c',
  '../lib/regex/tre-match-backtrack.c',
  '../lib/regex/tre-match-parallel.c',
  '../lib/regex/tre-mem.c',
  '../lib/regex/tre-parse.c',
  '../lib/regex/tre-stack.c',
  '../lib/regex/tre-filter.c',
  '../lib/regex/xmalloc.c',
)


libsmartcols_sym = 'src/libsmartcols.sym'
libsmartcols_sym_path = '@0@/@1@'.format(meson.current_source_dir(), libsmartcols_sym)

libsmartcols_link_depends = []
libsmartcols_link_args = []

if cc.has_link_argument('-Wl,--version-script=@0@'.format(libsmartcols_sym_path))
	libsmartcols_link_depends += [libsmartcols_sym]
	libsmartcols_link_args += ['-Wl,--version-script=@0@'.format(libsmartcols_sym_path)]
endif

lib__smartcols = static_library(
  '_smartcols',
  list_h,
  lib_smartcols_sources,
  lib_tre_regex_sources,
  include_directories : [dir_include, dir_libsmartcols, dir_tre_regex],
  dependencies : build_libsmartcols ? [] : disabler())

lib_smartcols = library(
  'smartcols',
  link_whole : lib__smartcols,
  link_depends : libsmartcols_link_depends,
  version : libsmartcols_version,
  link_args : libsmartcols_link_args,
  link_with : lib_common,
  install : build_libsmartcols)
smartcols_dep = declare_dependency(link_with: lib_smartcols, include_directories: '.')

lib_smartcols_static = static_library(
  'smartcols_static',
  link_whole : lib__smartcols,
  link_with : lib_common,
  install : false)

if build_libsmartcols
  pkgconfig.generate(lib_smartcols,
                     description : 'table or tree library',
                     subdirs : 'libsmartcols',
                     version : pc_version)
  if meson.version().version_compare('>=0.54.0')
    meson.override_dependency('smartcols', smartcols_dep)
  endif
endif

if build_libsmartcols
  lib_smartcols_manadocs = files('scols-filter.5.adoc')
endif
