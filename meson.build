project('util-linux', 'c',
        version : run_command('tools/git-version-gen', check: true).stdout(),
        meson_version: '>=0.60.0',
        license : 'GPLv2+',
        default_options : [
          'c_std=c99',
          'cpp_std=c++11',
          'default_library=both',
        ])

fs = import('fs')
pkgconfig = import('pkgconfig')

# soname versions; This never change because we use symbol versioning. There is also
# API version (LIB*_VERSION macros) and it follow package version.
libblkid_version = '1.1.0'
libblkid_date = '26-Feb-2026'
libuuid_version = '1.3.0'
liblastlog2_version = '2.0.0'
libmount_version = '1.1.0'
libsmartcols_version = '1.1.0'
libfdisk_version = '1.1.0'

prefixdir = get_option('prefix')
if not fs.is_absolute(prefixdir)
        error('Prefix is not absolute: "@0@"'.format(prefixdir))
endif
bindir = prefixdir / get_option('bindir')
sbindir = prefixdir / get_option('sbindir')
sysconfstaticdir = prefixdir / 'lib'
docdir = prefixdir / get_option('datadir') / 'doc' / 'util-linux'
mandir = prefixdir / get_option('mandir')
runstatedir = '/run'
localstatedir = '/var'
execprefixdir = prefixdir
sysconfdir = prefixdir / get_option('sysconfdir')
usrbin_exec_dir = execprefixdir / bindir
usrsbin_exec_dir = execprefixdir / sbindir
bash_completion = dependency('bash-completion', required : get_option('build-bash-completion'))

vendordir = get_option('vendordir')

add_project_arguments('-D_GNU_SOURCE', '-fsigned-char', language : 'c')

if host_machine.system() == 'darwin'
  add_project_arguments('-D_DARWIN_C_SOURCE', language : 'c')
endif

cc = meson.get_compiler('c')

conf = configuration_data()
conf.set_quoted('PACKAGE', meson.project_name())
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
package_string = '@0@ @1@'.format(meson.project_name(), meson.project_version())
conf.set_quoted('PACKAGE_STRING', package_string)

pc_version = []
pc_version = meson.project_version().split('-')[0].split('.')

if pc_version.length() < 3
    pc_version += '0'
endif

pc_version = '.'.join(pc_version)

conf.set('bindir', bindir)
conf.set('sbindir', sbindir)
conf.set('runstatedir', runstatedir)
conf.set('localstatedir', localstatedir)
conf.set('sysconfdir', sysconfdir)
conf.set('usrbin_execdir', usrbin_exec_dir)
conf.set('usrsbin_execdir', usrsbin_exec_dir)
conf.set('docdir', docdir)
conf.set_quoted('_PATH_SYSCONFDIR', sysconfdir)
conf.set_quoted('_PATH_SYSCONFSTATICDIR', sysconfstaticdir)
conf.set_quoted('_PATH_RUNSTATEDIR', runstatedir)
conf.set_quoted('_PATH_LOCALSTATEDIR', localstatedir)
conf.set_quoted('CONFIG_ADJTIME_PATH', '/etc/adjtime')
conf.set_quoted('ADJTIME_PATH', '/etc/adjtime') # yes, both are used :(

conf.set_quoted('_PATH_VENDORDIR', vendordir)
conf.set('USE_VENDORDIR', vendordir == '' ? false : 1)

headers = '''
        byteswap.h
        crypt.h
        endian.h
        err.h
        errno.h
        fcntl.h
        getopt.h
        inttypes.h
        langinfo.h
        lastlog.h
        libutil.h
        locale.h
        mntent.h
        paths.h
        pty.h
        semaphore.h
        shadow.h
        stdint.h
        stdio_ext.h
        stdlib.h
        string.h
        strings.h
        unistd.h
        utmp.h
        utmpx.h
        asm/io.h
        linux/blkpg.h
        linux/blkzoned.h
        linux/capability.h
        linux/cdrom.h
        linux/compiler.h
        linux/falloc.h
        linux/fd.h
        linux/fs.h
        linux/fiemap.h
        linux/gsmmux.h
        linux/if_alg.h
        linux/lp.h
        linux/kcmp.h
        linux/net_namespace.h
        linux/nsfs.h
        linux/openat2.h
        linux/mount.h
        linux/pr.h
        linux/rfkill.h
        linux/securebits.h
        linux/tiocl.h
        linux/version.h
        linux/vm_sockets_diag.h
        linux/watchdog.h
        mqueue.h
        net/if.h
        net/if_dl.h
        netinet/in.h
        security/openpam.h
        security/pam_appl.h
        security/pam_misc.h
        security/pam_modules.h
        sys/auxv.h
        sys/disk.h
        sys/disklabel.h
        sys/endian.h
        sys/epoll.h
        sys/file.h
        sys/io.h
        sys/ioccom.h
        sys/ioctl.h
        sys/klog.h
        sys/mkdev.h
        sys/mman.h
        sys/mount.h
        sys/param.h
        sys/pidfd.h
        sys/prctl.h
        sys/resource.h
        sys/sendfile.h
        sys/signalfd.h
        sys/socket.h
        sys/sockio.h
        sys/stat.h
        sys/statfs.h
        sys/swap.h
        sys/syscall.h
        sys/sysmacros.h
        sys/time.h
        sys/timex.h
        sys/ttydefaults.h
        sys/types.h
        sys/ucred.h
        sys/un.h
        sys/vfs.h
        sys/xattr.h
        ncursesw/ncurses.h
        ncursesw/term.h
        ncurses.h
        term.h
'''.split()

foreach header : headers
  have = cc.has_header(header)
  conf.set('HAVE_' + header.underscorify().to_upper(), have ? 1 : false)
endforeach

build_all_programs = get_option('build-all-programs')
summary('all-programs', build_all_programs, section : 'components')

build_libblkid = get_option('build-libblkid') \
  .disable_auto_if(build_all_programs.disabled()) \
  .allowed()
conf.set('HAVE_LIBBLKID', build_libblkid ? 1 : false)
summary('libblkid', build_libblkid ? 'enabled' : 'disabled', section : 'components')

build_libuuid = get_option('build-libuuid') \
  .disable_auto_if(build_all_programs.disabled()) \
  .allowed()
conf.set('HAVE_LIBUUID', build_libuuid ? 1 : false)
summary('libuuid', build_libuuid ? 'enabled' : 'disabled', section : 'components')

lib_sqlite3 = dependency(
  'sqlite3',
  required : get_option('build-liblastlog2') \
               .disable_auto_if(build_all_programs.disabled()))
build_liblastlog2 = get_option('build-liblastlog2') \
                    .disable_auto_if(build_all_programs.disabled()) \
                    .require(lib_sqlite3.found()) \
                    .require(conf.get('HAVE_LASTLOG_H').to_string() == '1') \
                    .allowed()
conf.set('HAVE_LIBLASTLOG2', build_liblastlog2 ? 1 : false)
summary('liblastlog2', build_liblastlog2 ? 'enabled' : 'disabled', section : 'components')

login_lastlogin = get_option('login-lastlogin')
conf.set('USE_LOGIN_LASTLOG', login_lastlogin ? 1 : false)
summary('login-lastlogin', login_lastlogin ? 'enabled' : 'disabled', section : 'components')

login_stat_mail = get_option('login-stat-mail')
conf.set('LOGIN_STAT_MAIL', login_stat_mail ? 1 : false)
summary('login-stat-mail', login_stat_mail ? 'enabled' : 'disabled', section : 'components')

login_chown_vcs = get_option('login-chown-vcs')
conf.set('LOGIN_CHOWN_VCS', login_chown_vcs ? 1 : false)
summary('login-chown-vcs', login_chown_vcs ? 'enabled' : 'disabled', section : 'components')

have = cc.has_type('struct fanotify_event_info_header', prefix : '#include <linux/fanotify.h>')
conf.set('HAVE_STRUCT_FANOTIFY_EVENT_INFO_HEADER', have ? 1 : false)

have_mountfd_api = cc.has_type('struct mount_attr', prefix : '#include <linux/mount.h>')
conf.set('HAVE_STRUCT_MOUNT_ATTR', have_mountfd_api ? 1 : false)
conf.set('HAVE_MOUNTFD_API', have_mountfd_api ? 1 : false)

have_struct_statx = false
have_statx_mnt_id = false
if host_machine.system() == 'linux'
  have_struct_statx = cc.has_type('struct statx', args : '-D_GNU_SOURCE', prefix : '#include <sys/stat.h>')
  if have_struct_statx
    have_statx_mnt_id = cc.has_member('struct statx', 'stx_mnt_id',
                                       args : '-D_GNU_SOURCE',
                                       prefix : '#include <sys/stat.h>')
  endif
endif
conf.set('HAVE_STRUCT_STATX', have_struct_statx ? 1 : false)
conf.set('HAVE_STRUCT_STATX_STX_MNT_ID', have_statx_mnt_id ? 1 : false)


have_statmount = cc.has_type('struct statmount', prefix : '#include <linux/mount.h>')
have_listmount = cc.has_header_symbol('linux/mount.h', 'LSMT_ROOT')

# kernel headers provides the syscall, but there is not SYS_xxx yet
if have_statmount and not cc.has_header_symbol('bits/syscall.h', 'SYS_statmount')
  conf.set('SYS_statmount', '__NR_statmount')
endif
if have_listmount and not cc.has_header_symbol('bits/syscall.h', 'SYS_listmount')
  conf.set('SYS_listmount', '__NR_listmount')
endif

conf.set('HAVE_STATMOUNT_API', have_statmount and have_listmount ? 1 : false)

have_landlock = cc.has_header_symbol('sys/syscall.h', '__NR_landlock_create_ruleset') \
            and cc.has_header_symbol('sys/syscall.h', '__NR_landlock_add_rule') \
            and cc.has_header_symbol('sys/syscall.h', '__NR_landlock_restrict_self')
conf.set('HAVE_LANDLOCK', have_landlock ? 1 : false)


have_sys_vfs_header = cc.has_header('sys/vfs.h')

build_libmount = get_option('build-libmount') \
  .disable_auto_if(build_all_programs.disabled()) \
  .require(build_libblkid and have_sys_vfs_header) \
  .allowed()

conf.set('HAVE_LIBMOUNT', build_libmount ? 1 : false)
conf.set('USE_LIBMOUNT_SUPPORT_NAMESPACES', 1)
conf.set('USE_LIBMOUNT_MOUNTFD_SUPPORT', have_mountfd_api ? 1 : false)
summary('libmount', build_libmount ? 'enabled' : 'disabled', section : 'components')

build_libsmartcols = get_option('build-libsmartcols') \
  .disable_auto_if(build_all_programs.disabled()) \
  .allowed()
summary('libsmartcols', build_libsmartcols ? 'enabled' : 'disabled', section : 'components')

build_libfdisk = get_option('build-libfdisk') \
  .disable_auto_if(build_all_programs.disabled()) \
  .require(build_libblkid) \
  .allowed()
summary('libfdisk', build_libfdisk ? 'enabled' : 'disabled', section : 'components')

build_uuidd = get_option('build-uuidd') \
              .disable_auto_if(build_all_programs.disabled()) \
              .require(conf.get('HAVE_SYS_SIGNALFD_H').to_string() == '1') \
              .allowed()
conf.set('HAVE_UUIDD', build_uuidd ? 1 : false)
summary('uuidd', build_uuidd ? 'enabled' : 'disabled', section : 'components')

static_programs = get_option('static-programs')
need_static_libs = static_programs.length() > 0 # a rough estimate...
summary('static programs', static_programs)

LINUX = host_machine.system() in ['linux']
BSD = host_machine.system() in ['dragonfly', 'freebsd', 'netbsd', 'openbsd']

############################################################

code = '''
#include <wchar.h>
#include <wctype.h>
#include <stdio.h>
#include <stdlib.h>
int main(void) {
  wchar_t wc;
  wint_t w;
  w = fgetwc(stdin);
  if (w == WEOF)
    return 1;
  wc = w;
  fputwc(wc,stdout);
  return 0;
}
'''
have = cc.compiles(code, name : 'wchar_t support')
if not have and get_option('widechar').enabled()
  error('widechar support requested but unavailable')
endif
if get_option('ncurses').enabled() and get_option('widechar').enabled()
  error('widechar support is incompatible with non-wide ncurses')
endif
conf.set('HAVE_WIDECHAR', have ? 1 : false)

# The "R" (SHF_GNU_RETAIN) section flag is only understood by binutils >= 2.36.
if cc.compiles(
        '__asm__(".pushsection .note.test, \\"aR\\", %note\\n.popsection\\n");',
        name : 'assembler supports the "R" (SHF_GNU_RETAIN) section flag')
        conf.set_quoted('_UL_ELF_NOTE_DLOPEN_SECTION_FLAGS', 'aGR')
else
        conf.set_quoted('_UL_ELF_NOTE_DLOPEN_SECTION_FLAGS', 'aG')
endif

lib_m = cc.find_library('m')

lib_tinfo = dependency(
  'tinfo',
  disabler : true,
  required : get_option('tinfo'))

lib_ncursesw = dependency(
  'ncursesw',
  required : get_option('ncursesw'))
if lib_ncursesw.found()
  lib_ncurses = disabler()
else
  lib_ncurses = dependency(
    'curses',
    disabler : true,
    required : get_option('ncurses'))
endif

conf.set('HAVE_LIBNCURSESW', lib_ncursesw.found() ? 1 : false)
conf.set('HAVE_LIBNCURSES', lib_ncurses.found() ? 1 : false)

lib_slang = dependency(
  'slang',
  required : get_option('slang'))
conf.set('HAVE_SLANG', lib_slang.found() ? 1 : false)
if lib_slang.found()
  foreach h : ['slang.h', 'slang/slang.h', 'slcurses.h', 'slang/slcurses.h']
    have = cc.has_header(h)
    conf.set('HAVE_' + h.underscorify().to_upper(), have ? 1 : false)
  endforeach
endif

foreach curses_libs : [lib_slang, lib_ncursesw, lib_ncurses]
  if curses_libs.found()
    have = cc.has_function('use_default_colors', dependencies : curses_libs)
    conf.set('HAVE_USE_DEFAULT_COLORS', have ? 1 : false)
    have = cc.has_function('resizeterm', dependencies : curses_libs)
    conf.set('HAVE_RESIZETERM', have ? 1 : false)
    have = cc.has_function('vw_printw', dependencies : curses_libs)
    conf.set('HAVE_VW_PRINTW', have ? 1 : false)
    break
  endif
endforeach

# tinfo or ncurses are optional
if lib_tinfo.found()
  tcolors_deps = [lib_tinfo]
elif lib_ncursesw.found()
  tcolors_deps = [lib_ncursesw]
elif lib_ncurses.found()
  tcolors_deps = [lib_ncurses]
else
  tcolors_deps = []
endif

if lib_ncursesw.found()
  ncurses_libs = lib_ncursesw
else
  ncurses_libs = lib_ncurses
endif
terminfo_libs = lib_tinfo.found() and ncurses_libs.found() ? lib_tinfo : ncurses_libs

lib_z = dependency(
  'zlib',
  disabler : true,
  required : get_option('zlib'))

lib_readline = dependency(
  'readline',
  required : get_option('readline'))
conf.set('HAVE_LIBREADLINE', lib_readline.found() ? 1 : false)

lib_readline_static = dependency(
  'readline',
  static : true,
  required : need_static_libs ? get_option('readline') : disabler())

if meson.version().version_compare('>= 0.59.0')
  lib_intl = dependency(
    'intl',
    required : get_option('nls'))
  conf.set('ENABLE_NLS', lib_intl.found() ? 1 : false)
else
  if get_option('nls').enabled()
    error('nls is not supported with meson before 0.59.0')
  endif
endif

lib_user = dependency(
  'libuser',
  version : '>= 0.58',
  required : get_option('libuser'))
conf.set('HAVE_LIBUSER', lib_user.found() ? 1 : false)

lib_util = cc.find_library(
  'util',
  required : get_option('libutil'))
conf.set('HAVE_LIBUTIL', lib_util.found() ? 1 : false)

lib_utempter = cc.find_library(
  'utempter',
  required : get_option('libutempter'))
conf.set('HAVE_LIBUTEMPTER', lib_utempter.found() ? 1 : false)

dl_requirement = get_option('cryptsetup-dlopen') or \
    get_option('econf-dlopen') or \
    get_option('selinux-dlopen') or \
    get_option('systemd-dlopen')
if meson.version().version_compare('>= 0.62.0')
  lib_dl = dependency('dl', required : dl_requirement)
else
  lib_dl = cc.find_library('dl', required : dl_requirement)
endif

systemd = dependency(
  'systemd',
  required : get_option('systemd'))

# Since systemd-257, which provides locked system user accounts.
if systemd.version().version_compare('>=257')
  conf.set('SYSTEMD_USER_LOCK', '!')
endif

lib_systemd = dependency(
  'libsystemd',
  required : get_option('systemd'))
conf.set('HAVE_LIBSYSTEMD', lib_systemd.found() ? 1 : false)
conf.set('USE_SYSTEMD', lib_systemd.found() ? 1 : false)
use_dlopen_systemd = get_option('systemd-dlopen') and lib_systemd.found()
conf.set('USE_DLOPEN_SYSTEMD', use_dlopen_systemd ? 1 : false)

summary('libsystemd',
        lib_systemd.found() ? 'enabled' : 'disabled',
        section : 'components')
summary('systemd dlopen',
        use_dlopen_systemd ? 'enabled' : 'disabled',
        section : 'components')

systemd_deps = []
if lib_systemd.found()
  if use_dlopen_systemd
    systemd_deps = [lib_systemd.partial_dependency(compile_args : true, includes : true),
                    lib_dl]
  else
    systemd_deps = [lib_systemd]
  endif
endif

# Since systemd-240, which provides basic functions in sd-device.
have = cc.has_function(
  'sd_device_new_from_syspath',
  dependencies : lib_systemd)
conf.set('HAVE_DECL_SD_DEVICE_NEW_FROM_SYSPATH', have ? 1 : false)

# Since systemd-251, which also newly provides sd_device_new_from_devname().
have = cc.has_function(
  'sd_device_open',
  dependencies : lib_systemd)
conf.set('HAVE_DECL_SD_DEVICE_OPEN', have ? 1 : false)

have = cc.has_function(
  'sd_session_get_username',
  dependencies : lib_systemd)
conf.set('HAVE_DECL_SD_SESSION_GET_USERNAME', have ? 1 : false)

have = cc.has_function(
  'sd_device_new_from_devname',
  dependencies : lib_systemd)
conf.set('USE_LIBMOUNT_UDEV_SUPPORT',
  get_option('build-libmount-udev-support').allowed() and have ? 1 : false)

if not (get_option('build-libmount-udev-support').allowed() and have)
  warning('libmount udev support is disabled; non-root tag resolution (LABEL=, UUID=) ' +
          'in mount/umount will not work')
endif

lib_udev = dependency(
  'libudev',
  required : get_option('systemd'))
conf.set('HAVE_LIBUDEV', lib_udev.found() ? 1 : false)

lib_crypt = cc.find_library(
  'crypt',
  required : get_option('build-newgrp') \
               .disable_auto_if(not build_all_programs.enabled()))
if not lib_crypt.found()
  lib_crypt = cc.find_library(
    'crypt',
    required : get_option('build-sulogin') \
                 .disable_auto_if(build_all_programs.disabled()))
endif

pam_requirement = get_option('build-login').enabled() or \
    get_option('build-chfn-chsh').enabled() or \
    get_option('build-su').enabled() or \
    get_option('build-runuser').enabled()
lib_pam = cc.find_library(
  'pam',
  disabler : true,
  required : pam_requirement)
if lib_pam.found()
  lib_pam_misc = cc.find_library(
    'pam_misc',
    disabler : true,
    required : pam_requirement)
  lib_pam = [lib_pam, lib_pam_misc]
else
  lib_pam_misc = declare_dependency()
endif

lib_cryptsetup = dependency(
  'libcryptsetup',
  required : get_option('cryptsetup'))
conf.set('HAVE_CRYPTSETUP', lib_cryptsetup.found() ? 1 : false)
use_dlopen_cryptsetup = get_option('cryptsetup-dlopen') and lib_cryptsetup.found()
conf.set('USE_DLOPEN_CRYPTSETUP', use_dlopen_cryptsetup ? 1 : false)

summary('cryptsetup support',
        lib_cryptsetup.found() ? 'enabled' : 'disabled',
        section : 'components')
summary('cryptsetup dlopen',
        use_dlopen_cryptsetup ? 'enabled' : 'disabled',
        section : 'components')

have = cc.has_function(
  'crypt_activate_by_signed_key',
  dependencies : lib_cryptsetup)
conf.set('HAVE_CRYPT_ACTIVATE_BY_SIGNED_KEY', have ? 1 : false)

cryptsetup_deps = []
if lib_cryptsetup.found()
  if use_dlopen_cryptsetup
    cryptsetup_deps = [lib_cryptsetup.partial_dependency(compile_args : true, includes : true),
                       lib_dl]
  else
    cryptsetup_deps = [lib_cryptsetup]
  endif
endif

lib_cap_ng = dependency(
  'libcap-ng',
  required : get_option('build-setpriv') \
               .disable_auto_if(build_all_programs.disabled()))
if not lib_cap_ng.found()
  lib_cap_ng = disabler()
endif

lib_selinux = dependency(
  'libselinux',
  version : '>= 2.5',
  required : get_option('selinux'))
conf.set('HAVE_LIBSELINUX', lib_selinux.found() ? 1 : false)
use_dlopen_selinux = get_option('selinux-dlopen') and lib_selinux.found()
conf.set('USE_DLOPEN_SELINUX', use_dlopen_selinux ? 1 : false)

summary('SELinux support',
        lib_selinux.found() ? 'enabled' : 'disabled',
        section : 'components')
summary('SELinux dlopen',
        use_dlopen_selinux ? 'enabled' : 'disabled',
        section : 'components')

selinux_deps = []
if lib_selinux.found()
  have = cc.has_function('security_get_initial_context',
                         dependencies : lib_selinux)
  conf.set('HAVE_SECURITY_GET_INITIAL_CONTEXT', have ? 1 : false)
  if use_dlopen_selinux
    selinux_deps = [lib_selinux.partial_dependency(compile_args : true, includes : true),
                    lib_dl]
  else
    selinux_deps = [lib_selinux]
  endif
endif

lib_magic = dependency(
  'libmagic',
  required : get_option('magic'))
conf.set('HAVE_MAGIC', lib_magic.found() ? 1 : false)

lib_econf = dependency(
  'libeconf',
  required : get_option('econf'))
conf.set('HAVE_LIBECONF', lib_econf.found() ? 1 : false)
use_dlopen_econf = get_option('econf-dlopen') and lib_econf.found()
conf.set('USE_DLOPEN_ECONF', use_dlopen_econf ? 1 : false)

summary('libeconf',
        lib_econf.found() ? 'enabled' : 'disabled',
        section : 'components')
summary('econf dlopen',
        use_dlopen_econf ? 'enabled' : 'disabled',
        section : 'components')

have = cc.has_function(
  'econf_readConfig',
  dependencies : lib_econf)
conf.set('HAVE_ECONF_READCONFIG', have ? 1 : false)

econf_deps = []
if lib_econf.found()
  if use_dlopen_econf
    econf_deps = [lib_econf.partial_dependency(compile_args : true, includes : true),
                  lib_dl]
  else
    econf_deps = [lib_econf]
  endif
endif

lib_audit = dependency(
  'audit',
  required : get_option('audit'))
conf.set('HAVE_LIBAUDIT', lib_audit.found() ? 1 : false)

lib_fuse = dependency(
  'fuse',
  version : '>= 2.6',
  required : get_option('fuse'))
conf.set('HAVE_LIBFUSE', lib_fuse.found() ? 1 : false)

summary('libfuse',
        lib_fuse.found() ? 'enabled' : 'disabled',
        section : 'components')

conf.set('HAVE_SMACK', get_option('smack').allowed())

header = 'linux/btrfs.h'
enable_btrfs = cc.has_header(header,
                             required : get_option('btrfs'))
conf.set('HAVE_' + header.underscorify().to_upper(), enable_btrfs ? 1 : false)
conf.set('HAVE_BTRFS_SUPPORT', enable_btrfs ? 1 : false)

prefix = conf.get('HAVE_LINUX_COMPILER_H') ? '#include <linux/compiler.h>' : ''
foreach header : [
  'linux/blkpg.h',
  'linux/major.h',
]
  have = cc.has_header(header,
                       prefix : prefix)
  conf.set('HAVE_' + header.underscorify().to_upper(), have ? 1 : false)
endforeach

have = cc.has_header('sched.h')
conf.set10('HAVE_DECL_CPU_ALLOC', have)
have_cpu_set_t = cc.has_type('cpu_set_t', args : '-D_GNU_SOURCE', prefix : '#include <sched.h>')
conf.set('HAVE_CPU_SET_T', have_cpu_set_t ? 1 : false)

have = cc.has_header_symbol('unistd.h', 'environ', args : '-D_GNU_SOURCE')
conf.set('HAVE_ENVIRON_DECL', have ? 1 : false)

have = cc.has_header_symbol('signal.h', 'sighandler_t', args : '-D_GNU_SOURCE')
conf.set('HAVE_SIGHANDLER_T', have ? 1 : false)

# checking sigset_t defined in the kernel header
have = cc.has_header_symbol('asm/signal.h', 'sigset_t', args : '-D_GNU_SOURCE')
conf.set('HAVE_SIGSET_T', have ? 1 : false)

have = cc.has_function('strsignal')
conf.set10('HAVE_STRSIGNAL_DECL', have)

have = cc.has_type('union semun',
                   prefix : '#include <sys/sem.h>')
conf.set('HAVE_UNION_SEMUN', have ? 1 : false)

have = cc.has_type('loff_t',
                   args : '-D_GNU_SOURCE',
                   prefix : '#include <sys/types.h>')
conf.set('HAVE_LOFF_T', have ? 1 : false)

have = cc.compiles('''
   #define _GNU_SOURCE 1
   #include <langinfo.h>
   int main(void) {
        char *str;
        str = nl_langinfo (ALTMON_1);
        str = nl_langinfo (ALTMON_2);
        str = nl_langinfo (ALTMON_3);
        str = nl_langinfo (ALTMON_4);
        str = nl_langinfo (ALTMON_5);
        str = nl_langinfo (ALTMON_6);
        str = nl_langinfo (ALTMON_7);
        str = nl_langinfo (ALTMON_8);
        str = nl_langinfo (ALTMON_9);
        str = nl_langinfo (ALTMON_10);
        str = nl_langinfo (ALTMON_11);
        str = nl_langinfo (ALTMON_12);
        return 0;
   }
   ''',
  name : 'langinfo.h defines ALTMON_x constants')
conf.set('HAVE_LANGINFO_ALTMON', have ? 1 : false)

have = cc.compiles('''
   #define _GNU_SOURCE 1
   #include <langinfo.h>
   int main(void) {
        char *str;
        str = nl_langinfo (_NL_ABALTMON_1);
        str = nl_langinfo (_NL_ABALTMON_2);
        str = nl_langinfo (_NL_ABALTMON_3);
        str = nl_langinfo (_NL_ABALTMON_4);
        str = nl_langinfo (_NL_ABALTMON_5);
        str = nl_langinfo (_NL_ABALTMON_6);
        str = nl_langinfo (_NL_ABALTMON_7);
        str = nl_langinfo (_NL_ABALTMON_8);
        str = nl_langinfo (_NL_ABALTMON_9);
        str = nl_langinfo (_NL_ABALTMON_10);
        str = nl_langinfo (_NL_ABALTMON_11);
        str = nl_langinfo (_NL_ABALTMON_12);
        return 0;
   }
   ''',
  name : 'langinfo.h defines _NL_ABALTMON_x constants')
conf.set('HAVE_LANGINFO_NL_ABALTMON', have ? 1 : false)

have = cc.compiles('''
   #define _GNU_SOURCE 1
   #include <langinfo.h>
   int main(void) {
        char *str;
        str = nl_langinfo (_NL_TIME_WEEK_1STDAY);
        return 0;
   }
   ''',
  name : 'langinfo.h defines _NL_TIME_WEEK_1STDAY constant')
conf.set('HAVE_DECL__NL_TIME_WEEK_1STDAY', have ? 1 : false)

funcs = '''
        cachestat
        clearenv
        close_range
        copy_file_range
        __fpurge
        fpurge
        __fpending
        sched_getscheduler
        secure_getenv
        __secure_getenv
        eaccess
        err
        errx
        explicit_bzero
        fallocate
        fchmodat2
        fnmatch
        fseeko
        fsconfig
        fsmount
        fsopen
        fspick
        fsync
        getttynam
        utimensat
        getauxval
        getdomainname
        getdtablesize
        getexecname
        getmntinfo
        getrandom
        getrlimit
        getsgnam
        inotify_init
        jrand48
        lchown
        lgetxattr
        llistxattr
        llseek
        newlocale
        mkostemp
        move_mount
        mount_setattr
        nanosleep
        ntp_gettime
        open_tree
        personality
        pidfd_getfd
        pidfd_open
        pidfd_send_signal
        posix_fadvise
        posix_fallocate
        prctl
        qsort_r
        reallocarray
        renameat2
        rpmatch
        scandirat
        setprogname
        sendfile
        setns
        setresgid
        setresuid
        sched_setattr
        sched_setscheduler
        sigqueue
        srandom
        strnchr
        strndup
        strnlen
        strtod_l
        strtold_l
        sysconf
        sysinfo
        swapon
        swapoff
        timegm
        unshare
        usleep
        uselocale
        utimensat
        vwarnx
        warn
        warnx
        prlimit

        openat
        fstatat
        unlinkat
        ioperm
        iopl
        futimens
        inotify_init1
        open_memstream
        reboot
        getusershell
        fts_open
'''.split()

foreach func: funcs
  have = cc.has_function(func)
  # For autotools compatibility, use either #define FOO 1 or #undef FOO.
  # This makes little sense, but is necessary to avoid warnings about
  # redefined macros from Python.h, which uses this convention.
  conf.set('HAVE_' + func.to_upper(), have ? 1 : false)
endforeach

have_statx = false
if host_machine.system() == 'linux'
  have_statx = cc.has_function('statx')
endif
conf.set('HAVE_STATX', have_statx ? 1 : false)

# scandirat() may exist in the SDK but be gated behind availability
# annotations (e.g. macOS); verify it is actually usable at compile time.
if conf.get('HAVE_SCANDIRAT') in [1]
  if not cc.links('''
      #include <dirent.h>
      int main(void) { return scandirat(0, ".", (void*)0, (void*)0, (void*)0); }
    ''', args : ['-D_GNU_SOURCE', '-Werror'], name : 'scandirat (compile test)')
    conf.set('HAVE_SCANDIRAT', false)
  endif
endif

have_mempcpy = cc.has_function('mempcpy', prefix: '#include <string.h>', args: '-D_GNU_SOURCE')
conf.set('HAVE_MEMPCPY', have_mempcpy ? 1 : false)

have = conf.get('HAVE_FUTIMENS') in [1] and conf.get('HAVE_INOTIFY_INIT1') in [1]
conf.set('AGETTY_RELOAD', have ? 1 : false)
if not have
  warning('futimens or inotify_init1 not found; agetty(8) will not provide --reload functionality')
endif
agetty_reload_enabled = have

# mirrors the #if defined(RTMGRP_IPV4_IFADDR) && defined(RTMGRP_IPV6_IFADDR)
# guard in agetty.h that enables USE_NETLINK
agetty_netlink_enabled = agetty_reload_enabled \
    and cc.has_header_symbol('linux/rtnetlink.h', 'RTMGRP_IPV4_IFADDR') \
    and cc.has_header_symbol('linux/rtnetlink.h', 'RTMGRP_IPV6_IFADDR')

have_dirfd = (cc.has_function('dirfd') or
              cc.has_header_symbol('dirent.h', 'dirfd',
                                   prefix : '#include <sys/types.h>'))
conf.set('HAVE_DIRFD', have_dirfd ? 1 : false)

have_ddfd = cc.has_member('DIR', 'dd_fd',
                          prefix : '''
                          #include <sys/types.h>
                          #include <dirent.h>
                          ''')
conf.set('HAVE_DECL_DDFD', have_ddfd ? 1 : false)

have = cc.has_member('struct tm', 'tm_gmtoff',
                     args : '-D_GNU_SOURCE',
                     prefix : '''
                     #include <time.h>
                     #include <unistd.h>
                     ''')
conf.set('HAVE_TM_GMTOFF', have ? 1 : false)



have = cc.has_type('enum fsconfig_command', prefix : '#include <linux/mount.h>')
conf.set('HAVE_ENUM_FSCONFIG_COMMAND', have ? 1 : false)

have = cc.has_member('struct termios', 'c_line',
                     prefix : '#include <termios.h>')
conf.set('HAVE_STRUCT_TERMIOS_C_LINE', have ? 1 : false)

have = cc.has_member('struct stat', 'st_mtim.tv_nsec',
                     args : '-D_GNU_SOURCE',
                     prefix : '#include <sys/stat.h>')
conf.set('HAVE_STRUCT_STAT_ST_MTIM_TV_NSEC', have ? 1 : false)

# replacement for AC_STRUCT_TIMEZONE
have = cc.has_member('struct tm', 'tm_zone',
                     args : '-D_GNU_SOURCE',
                     prefix : '#include <time.h>')
conf.set('HAVE_STRUCT_TM_TM_ZONE', have ? 1 : false)

have = cc.has_header_symbol('time.h', 'tzname', args: '-D_GNU_SOURCE')
conf.set('HAVE_DECL_TZNAME', have ? 1 : false)

have = cc.has_header_symbol('linux/blkzoned.h', 'BLK_ZONE_REP_CAPACITY')
conf.set('HAVE_DECL_BLK_ZONE_REP_CAPACITY', have ? 1 : false)

have = cc.has_header_symbol('linux/pr.h', 'PR_REP_CAPACITY')
conf.set('HAVE_DECL_PR_REP_CAPACITY', have ? 1 : false)

code = '''
#include <time.h>
#if !@0@
extern char *tzname[];
#endif
int main(void) {
  return tzname ? 0 : 1;
}
'''.format(have ? 1 : 0)
have = cc.compiles(code, name : 'using tzname[]')
conf.set('HAVE_TZNAME', have ? 1 : false)

have = cc.sizeof('time_t', prefix : '#include <time.h>')
if have < 8
  add_global_arguments('-D_TIME_BITS=64', language : 'c')
  have = cc.sizeof('time_t', args : '-D_TIME_BITS=64', prefix : '#include <time.h>')
  if have < 8
    if get_option('allow-32bit-time')
      warning('Could not make time_t 64bits wide')
    else
      error('Could not make time_t 64bits wide')
    endif
  endif
endif

socket_libs = []
if not cc.has_function('socket')
  socket_libs += cc.find_library('socket', required : true)
  have = cc.has_function('socket',
                         dependencies : socket_libs)
  if not have
    error('socket() function not available')
  endif
endif

lib_rt = cc.find_library('rt', required : false)
realtime_libs = []
have = cc.has_function('clock_gettime')
if not have
  if lib_rt.found()
    realtime_libs += lib_rt
    have = cc.has_function('clock_gettime',
                          dependencies : realtime_libs)
  endif
endif
conf.set('HAVE_CLOCK_GETTIME', have ? 1 : false)

thread_libs = dependency('threads', required: false)
if thread_libs.found() and not cc.has_function(
  'pthread_atfork', prefix : '#include <pthread.h>', dependencies : thread_libs)
  thread_libs = dependency('', required : false)
endif
conf.set('HAVE_LIBPTHREAD', thread_libs.found() ? 1 : false)

have = cc.has_function('timer_create')
if not have
  if lib_rt.found()
    realtime_libs = [lib_rt]
    have = cc.has_function('timer_create',
                           dependencies : realtime_libs)
  endif
  if not have
    realtime_libs += thread_libs
    have = cc.has_function('timer_create',
                           dependencies : realtime_libs)
  endif
endif
conf.set('HAVE_TIMER_CREATE', have ? 1 : false)
if not have
  have = cc.has_function('setitimer')
  conf.set('HAVE_SETITIMER', have ? 1 : false)
endif

rtas_libs = cc.find_library('rtas', required : false)
conf.set('HAVE_LIBRTAS', rtas_libs.found() ? 1 : false)

math_libs = []
if not cc.has_header_symbol('math.h', 'isnan')
  lib = cc.find_library('m', required : true)
  if (cc.has_function('isnan', dependencies : lib) and
      cc.has_function('__isnan', dependencies : lib))
    math_libs += lib
  endif
endif

have = cc.has_header_symbol('errno.h', 'program_invocation_short_name',
                            args : '-D_GNU_SOURCE')
conf.set('HAVE_PROGRAM_INVOCATION_SHORT_NAME', have ? 1 : false)

code = '''
extern char *__progname;
int main(void) {
    return (*__progname != 0);
}
'''
have = cc.compiles(code, name : 'using __progname')
conf.set('HAVE___PROGNAME', have ? 1 : false)

have_pty = conf.get('HAVE_PTY_H').to_string() == '1' \
           and conf.get('HAVE_SYS_SIGNALFD_H').to_string() == '1'
conf.set('HAVE_PTY', have_pty ? 1 : false)

have_opal_get_status= cc.has_header_symbol('linux/sed-opal.h', 'IOC_OPAL_GET_STATUS')
conf.set('HAVE_OPAL_GET_STATUS', have_opal_get_status ? 1 : false)

build_plymouth_support = get_option('build-plymouth-support')
have_tiocglcktrmios = cc.has_header_symbol(
  'sys/ioctl.h', 'TIOCGLCKTRMIOS',
  required : build_plymouth_support.enabled())
have_sock_cloexec = cc.has_header_symbol(
  'sys/socket.h', 'SOCK_CLOEXEC',
  prefix : '#include <sys/types.h>',
  required : build_plymouth_support.enabled())
have_sock_nonblock = cc.has_header_symbol(
  'sys/socket.h', 'SOCK_NONBLOCK',
  prefix : '#include <sys/types.h>',
  required : build_plymouth_support.enabled())
have_so_passcred = cc.has_header_symbol(
  'sys/socket.h', 'SO_PASSCRED',
  args : ['-D_GNU_SOURCE'],
  prefix : '#include <sys/types.h>',
  required : build_plymouth_support.enabled())

have = cc.has_header_symbol('linux/vm_sockets.h', 'VMADDR_CID_LOCAL',
                            prefix : '#include <sys/socket.h>')
conf.set('HAVE_DECL_VMADDR_CID_LOCAL', have ? 1 : false)

build_plymouth_support = (build_plymouth_support.allowed() and
                          have_tiocglcktrmios and
                          have_sock_cloexec and
                          have_sock_nonblock and
                          have_so_passcred)
conf.set('USE_PLYMOUTH_SUPPORT', build_plymouth_support ? 1 : false)
summary('plymouth support',
        build_plymouth_support  ? 'enabled' : 'disabled',
        section : 'components')

use_hwclock_cmos = host_machine.cpu_family() in ['x86', 'x86_64']
message('Use CMOS clock: @0@'.format(use_hwclock_cmos))
conf.set('USE_HWCLOCK_CMOS', use_hwclock_cmos ? 1 : false)

use_hwclock_gplv3 = get_option('hwclock-gplv3')
conf.set('USE_HWCLOCK_GPLv3_DATETIME', use_hwclock_gplv3 ? 1 : false)

conf.set('HAVE_TLS', get_option('use-tls') ? 1 : false)
conf.set('PG_BELL', get_option('pg-bell') ? 1 : false)
conf.set('USE_COLORS_BY_DEFAULT', get_option('colors-default') ? 1 : false)

is_glibc = cc.has_header_symbol('limits.h', '__GLIBC__')

have = cc.has_type('struct nsfs_file_handle', prefix : '#include <linux/nsfs.h>')
conf.set('HAVE_STRUCT_NSFS_FILE_HANDLE', have ? 1 : false)

############################################################


fs_search_path = get_option('fs-search-path')
fs_search_path_extra = get_option('fs-search-path-extra')
if fs_search_path_extra != ''
  fs_search_path = ':'.join(fs_search_path, fs_search_path_extra)
endif
conf.set_quoted('FS_SEARCH_PATH', fs_search_path)

systemdsystemunitdir = ''
if systemd.found()
  systemdsystemunitdir = systemd.get_variable(pkgconfig : 'systemdsystemunitdir')
endif

systemd_sysusers_dir = ''
if systemd.found()
  systemd_sysusers_dir = systemd.get_variable(pkgconfig : 'sysusers_dir')
endif

systemd_tmpfiles_dir = ''
if systemd.found()
  systemd_tmpfiles_dir = systemd.get_variable(pkgconfig : 'tmpfiles_dir')
endif

sysvinit = get_option('sysvinit').enabled()
sysvinitrcdir = sysconfdir + '/init.d'

program_tests = get_option('program-tests')

chfn_chsh_password = get_option('chfn-chsh-password') or lib_user.found()
conf.set('CHFN_CHSH_PASSWORD', chfn_chsh_password ? 1 : false)

have = get_option('chsh-only-listed')
conf.set('ONLY_LISTED_SHELLS', have ? 1 : false)

have = get_option('use-tty-group')
conf.set('USE_TTY_GROUP', have ? 1 : false)

bison = find_program('bison')
flex = find_program('flex')
sed = find_program('sed')

build_hwclock = get_option('build-hwclock') \
  .disable_auto_if(build_all_programs.disabled()) \
  .require(LINUX) \
  .allowed()
bison_gen = generator(
  bison,
  output : ['@BASENAME@.tab.c', '@BASENAME@.tab.h'],
  arguments : ['@INPUT@', '--defines=@OUTPUT1@', '--output=@OUTPUT0@'])

python_program = find_program('python3', 'python', native : true)

meson_make_symlink = meson.current_source_dir() + '/tools/meson-make-symlink.sh'
meson_make_manpage_stub = meson.current_source_dir() + '/tools/meson-make-manpage-stub.sh'

configure_file(
  output : 'config.h',
  configuration : conf)

add_project_arguments('-include', meson.current_build_dir() / 'config.h', language : 'c')

compiler_flags = [
  '-fno-common',

  '-Waddress-of-packed-member',
  '-Wdiscarded-qualifiers',
  '-Wembedded-directive',
  '-Wextra-semi',
  '-Wformat-security',
  '-Wimplicit-function-declaration',
  '-Wmissing-declarations',
  '-Wmissing-parameter-type',
  '-Wmissing-prototypes',
  '-Wnested-externs',
  '-Wno-missing-field-initializers',
  '-Wold-style-definition',
  '-Wpointer-arith',
  '-Wredundant-decls',
  '-Wsign-compare',
  '-Wstrict-prototypes',
  '-Wtype-limits',
  '-Wuninitialized',
  '-Wunused-but-set-parameter',
  '-Wunused-but-set-variable',
  '-Wunused-parameter',
  '-Wunused-result',
  '-Wunused-variable',
  '-Wvla',
  '-Walloca',
]
foreach compiler_flag : compiler_flags
  if cc.has_argument(compiler_flag)
    add_project_arguments(compiler_flag, language : 'c')
  endif
endforeach

manadocs = []
manlinks = {}

bashcompletions = []
bashcompletionslinks = {}

subdir('include')
subdir('lib')

if use_dlopen_selinux or use_dlopen_cryptsetup or use_dlopen_systemd or use_dlopen_econf
  common_dl_sources = [dl_utils_c]
else
  common_dl_sources = []
endif
selinux_sources = use_dlopen_selinux ? [dl_selinux_c] : []
cryptsetup_sources = use_dlopen_cryptsetup ? [dl_cryptsetup_c] : []
systemd_sources = use_dlopen_systemd ? [dl_systemd_c] : []
econf_sources = use_dlopen_econf ? [dl_econf_c] : []

subdir('libblkid')
subdir('libmount')
subdir('libsmartcols')
subdir('libuuid')
subdir('liblastlog2')
subdir('libfdisk')
subdir('pam_lastlog2')
subdir('login-utils')
subdir('sys-utils')
subdir('disk-utils')
subdir('man-common')
subdir('misc-utils')
subdir('schedutils')
subdir('text-utils')
subdir('term-utils')
subdir('agetty-cmd')
subdir('lsfd-cmd')
subdir('lsblk-cmd')
subdir('po')

includes = [dir_include,
            dir_libsmartcols,
            dir_libfdisk,
            dir_libuuid,
            dir_liblastlog2,
            dir_sys_utils]

exes = []

# Install mode for the setuid-root programs. Keep the list of programs in
# sync with the autotools install-exec-hook rules; only su, mount and umount
# are installed setuid, everything else is left to the distribution.
#
# "false" means no override, so the mode follows the install_umask option
# as for any other program; do not spell out 'rwxr-xr-x' here, that would
# force 0755 even when install_umask asks for something else.
if get_option('makeinstall-setuid')
  suid_install_mode = 'rwsr-xr-x'
else
  suid_install_mode = false
endif

opt = get_option('build-chfn-chsh') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SHADOW_H').to_string() == '1',
               error_message : 'shadow.h header not found') \
      .require(conf.get('HAVE_GETUSERSHELL').to_string() == '1',
               error_message : 'getusershell() not found') \
      .allowed()
exe = executable(
  'chfn',
  chfn_sources,
  chfn_chsh_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : chfn_chsh_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)

exe2 = executable(
  'chsh',
  'login-utils/chsh.c',
  shells_c,
  chfn_chsh_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : chfn_chsh_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += [exe, exe2]
  manadocs += chfn_chsh_manadocs
  bashcompletions += ['chfn', 'chsh']
endif

exe = executable(
  'test_islocal',
  test_islocal_sources,
  include_directories : includes,
  c_args : '-DTEST_PROGRAM',
  build_by_default : program_tests)
exes += exe

exe = executable(
  'test-consoles',
  test_consoles_sources,
  c_args : ['-DTEST_PROGRAM'],
  include_directories : includes,
  link_with : lib_common,
  build_by_default : program_tests)
exes += exe

opt = get_option('build-last') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'last',
  last_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  meson.add_install_script(meson_make_symlink,
                           'last',
                           usrbin_exec_dir / 'lastb')
  manadocs += last_manadocs
  manlinks += {'lastb.1': 'last.1'}
  bashcompletions += ['last']
  bashcompletionslinks += {'lastb': 'last'}
endif

opt = get_option('build-nologin') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'nologin',
  'login-utils/nologin.c',
  include_directories : includes,
  install_dir : sbindir,
  link_with : [lib_common],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += nologin_manadocs
endif

opt = get_option('build-utmpdump') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'utmpdump',
  'login-utils/utmpdump.c',
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += utmpdump_manadocs
  bashcompletions += ['utmpdump']
endif

opt = get_option('build-su') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_pty) \
      .allowed()
exe = executable(
  'su',
  'login-utils/su.c',
  'login-utils/su-common.c',
  'login-utils/su-common.h',
  logindefs_c,
  shells_c,
  econf_sources, common_dl_sources,
  pty_session_c,
  monotonic_c,
  caputils_c,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_pam,
                  lib_pam_misc,
                  lib_util,
                  realtime_libs] + econf_deps,
  install_mode : suid_install_mode,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += su_manadocs
  bashcompletions += ['su']
endif

opt = get_option('build-newgrp') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .allowed()
exe = executable(
  'newgrp',
  'login-utils/newgrp.c',
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_crypt],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += newgrp_manadocs
  bashcompletions += ['newgrp']
endif

opt = get_option('build-lslogins') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SHADOW_H').to_string() == '1') \
      .allowed()
exe = executable(
  'lslogins',
  'login-utils/lslogins.c',
  logindefs_c,
  selinux_sources, systemd_sources, econf_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols] +
               (build_liblastlog2 ? [lib_lastlog2] : []),
  dependencies : systemd_deps + selinux_deps + econf_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lslogins_manadocs
  bashcompletions += ['lslogins']
endif

opt = get_option('build-vipw') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .require(conf.get('HAVE_SHADOW_H').to_string() == '1') \
      .allowed()
exe = executable(
  'vipw',
  'login-utils/vipw.c',
  'login-utils/setpwnam.h',
  selinux_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : selinux_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  meson.add_install_script(meson_make_symlink,
                           'vipw',
                           usrbin_exec_dir / 'vigr')
  manadocs += vipw_manadocs
  meson.add_install_script(meson_make_symlink,
                           'vipw.8',
                           mandir / 'man8/vigr.8')
endif

opt = get_option('build-runuser') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_pty) \
      .allowed()
exe = executable(
  'runuser',
  'login-utils/runuser.c',
  'login-utils/su-common.c',
  'login-utils/su-common.h',
  logindefs_c,
  shells_c,
  econf_sources, common_dl_sources,
  pty_session_c,
  monotonic_c,
  caputils_c,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_pam,
                  lib_pam_misc,
                  lib_util,
                  realtime_libs] + econf_deps,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += runuser_manadocs
  bashcompletionslinks += {'runuser': 'su'}
endif

############################################################

opt = get_option('build-bits') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_cpu_set_t) \
      .allowed()
exe = executable(
  'bits',
  bits_sources,
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += bits_manadocs
  bashcompletions += ['bits']
endif

opt = get_option('build-col') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(is_glibc) \
      .allowed()
exe = executable(
  'col',
  col_sources,
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += col_manadocs
  bashcompletions += ['col']
endif

opt = get_option('build-colcrt') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'colcrt',
  colcrt_sources,
  include_directories : includes,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += colcrt_manadocs
  bashcompletions += ['colcrt']
endif

opt = get_option('build-colrm') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'colrm',
  colrm_sources,
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += colrm_manadocs
  bashcompletions += ['colrm']
endif

opt = get_option('build-rev') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'rev',
  rev_sources,
  include_directories : includes,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += rev_manadocs
  bashcompletions += ['rev']
endif

opt = get_option('build-column') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(build_libsmartcols, error_message : 'build-libsmartcols is disabled') \
      .allowed()
exe = executable(
  'column',
  column_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols,
               lib_tcolors],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += column_manadocs
  bashcompletions += ['column']
endif

opt = get_option('build-line') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .allowed()
exe = executable(
  'line',
  line_sources,
  include_directories : includes,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += line_manadocs
endif

opt = get_option('build-pg') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .allowed()
exe = executable(
  'pg',
  pg_sources,
  link_with : lib_common,
  include_directories : includes,
  dependencies : [ncurses_libs,
                  terminfo_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += pg_manadocs
  bashcompletions += ['pg']
endif

opt = get_option('build-ul') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'ul',
  ul_sources,
  include_directories : includes,
  dependencies : [terminfo_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += ul_manadocs
  bashcompletions += ['ul']
endif

opt = get_option('build-more') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SYS_SIGNALFD_H').to_string() == '1') \
      .allowed()
build_more_enabled = opt
exe = executable(
  'more',
  more_sources,
  link_with : [lib_common],
  include_directories : includes,
  dependencies : [terminfo_libs,
		  lib_magic],
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'test_more',
  more_sources,
  link_with : [lib_common],
  include_directories : includes,
  c_args : '-DTEST_PROGRAM',
  dependencies : [terminfo_libs,
		  lib_magic],
  build_by_default : opt and program_tests)
if opt and not is_disabler(exe)
  exes += [exe, exe2]
  manadocs += more_manadocs
  bashcompletions += ['more']
endif

opt = get_option('build-hexdump') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'hexdump',
  hexdump_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_tcolors],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
    exes += exe
    manadocs += hexdump_manadocs
    bashcompletions += ['hexdump']
endif

opt = get_option('build-lsmem') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'lsmem',
  lsmem_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsmem_manadocs
  bashcompletions += ['lsmem']
endif

opt = get_option('build-chmem') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'chmem',
  chmem_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += chmem_manadocs
  bashcompletions += ['chmem']
endif

opt = get_option('build-choom') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'choom',
  choom_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += choom_manadocs
  bashcompletions += ['choom']
endif

has_seminfo_type = cc.has_type('struct seminfo', args : '-D_GNU_SOURCE', prefix : '#include <sys/sem.h>')

posixipc_libs = []
if not cc.has_function('shm_open') and conf.get('HAVE_SYS_MMAN_H').to_string() == '1'
  posixipc_libs += cc.find_library('rt', required : true)
endif

if not cc.has_function('sem_close') and conf.get('HAVE_SEMAPHORE_H').to_string() == '1'
  posixipc_libs += cc.find_library('pthread', required : true)
endif

opt = get_option('build-ipcmk') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(has_seminfo_type) \
      .allowed()
exe = executable(
  'ipcmk',
  ipcmk_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : posixipc_libs,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += ipcmk_manadocs
  bashcompletions += ['ipcmk']
endif

opt = get_option('build-ipcrm') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(has_seminfo_type) \
      .allowed()
exe = executable(
  'ipcrm',
  ipcrm_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : posixipc_libs,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += ipcrm_manadocs
  bashcompletions += ['ipcrm']
endif

opt = get_option('build-ipcs') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(has_seminfo_type) \
      .allowed()
exe = executable(
  'ipcs',
  ipcs_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : posixipc_libs,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += ipcs_manadocs
  bashcompletions += ['ipcs']
endif

opt = get_option('build-rfkill') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_LINUX_RFKILL_H').to_string() == '1') \
      .allowed()
exe = executable(
  'rfkill',
  rfkill_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += rfkill_manadocs
  bashcompletions += ['rfkill']
endif

opt = get_option('build-renice') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'renice',
  renice_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += renice_manadocs
  bashcompletions += ['renice']
endif

opt = get_option('build-setpgid') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'setpgid',
  setpgid_sources,
  include_directories: includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += setpgid_manadocs
  bashcompletions += ['setpgid']
endif

opt = get_option('build-setsid') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'setsid',
  setsid_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += setsid_manadocs
  bashcompletions += ['setsid']
endif

opt = get_option('build-readprofile') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX, error_message : 'only supported on Linux') \
      .allowed()
exe = executable(
  'readprofile',
  readprofile_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += readprofile_manadocs
  bashcompletions += ['readprofile']
endif

opt = get_option('build-tunelp') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .require(conf.get('HAVE_LINUX_LP_H').to_string() == '1') \
      .allowed()
exe = executable(
  'tunelp',
  tunelp_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += tunelp_manadocs
  bashcompletions += ['tunelp']
endif

opt = build_fstrim
exe = executable(
  'fstrim',
  fstrim_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [mount_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fstrim_manadocs
  bashcompletions += ['fstrim']
endif

opt = get_option('build-dmesg') \
     .disable_auto_if(build_all_programs.disabled()) \
     .require(conf.get('HAVE_SYS_KLOG_H').to_string() == '1') \
     .allowed()
exe = executable(
  'dmesg',
  dmesg_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_tcolors],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += dmesg_manadocs
  bashcompletions += ['dmesg']
endif

exe = executable(
  'test_dmesg',
  dmesg_sources,
  include_directories : dir_include,
  c_args : '-DTEST_DMESG',
  link_with : [lib_common,
               lib_tcolors],
  build_by_default : opt and program_tests)
if opt and not is_disabler(exe)
  exes += exe
endif

opt = get_option('build-ctrlaltdel') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'ctrlaltdel',
  ctrlaltdel_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += ctrlaltdel_manadocs
  bashcompletions += ['ctrlaltdel']
endif

have_linux_fs_h = conf.get('HAVE_LINUX_FS_H').to_string() == '1'

opt = get_option('build-fsfreeze') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_linux_fs_h) \
      .allowed()
exe = executable(
  'fsfreeze',
  fsfreeze_sources,
  include_directories : includes,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fsfreeze_manadocs
  bashcompletions += ['fsfreeze']
endif

opt = get_option('build-blkdiscard') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_linux_fs_h) \
      .allowed()
exe = executable(
  'blkdiscard',
  blkdiscard_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [blkid_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += blkdiscard_manadocs
  bashcompletions += ['blkdiscard']
endif

have_linux_blkzoned_h = conf.get('HAVE_LINUX_BLKZONED_H').to_string() == '1'

opt = get_option('build-blkzone') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_linux_blkzoned_h) \
      .allowed()
exe = executable(
  'blkzone',
  blkzone_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += blkzone_manadocs
  bashcompletions += ['blkzone']
endif

opt = get_option('build-blkpr') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(cc.has_header('linux/pr.h')) \
      .allowed()
exe = executable(
  'blkpr',
  blkpr_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += blkpr_manadocs
  bashcompletions += ['blkpr']
endif

opt = get_option('build-ldattach') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(cc.has_header('linux/if.h')) \
      .allowed()
exe = executable(
  'ldattach',
  ldattach_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += ldattach_manadocs
  bashcompletions += ['ldattach']
endif

have_linux_rtc_h = cc.has_header('linux/rtc.h')

opt = get_option('build-rtcwake') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_linux_rtc_h) \
      .allowed()
exe = executable(
  'rtcwake',
  rtcwake_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += rtcwake_manadocs
  bashcompletions += ['rtcwake']
endif

opt = get_option('build-setarch') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(cc.has_header('sys/personality.h')) \
      .allowed()
exe = executable(
  'setarch',
  setarch_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += setarch_manadocs
  bashcompletions += ['setarch']
endif

if opt
  setarch_links = ['uname26', 'linux32', 'linux64']
  setarch_links_arch = {
    's390x' :   ['s390', 's390x'],
    'x86' :     ['i386'],
    'x86_64' :  ['i386', 'x86_64'],
    'ppc64' :   ['ppc', 'ppc64', 'ppc32'],
    'space64' : ['sparc', 'sparc64', 'sparc32', 'sparc32bash'],
    'mips64' :  ['mips', 'mips64', 'mips32'],
    'ia64' :    ['i386', 'ia64'],
    'hppa' :    ['parisc', 'parisc64', 'parisc32'],
  }
  setarch_links += setarch_links_arch.get(host_machine.cpu_family(), [])

  foreach link: setarch_links
    meson.add_install_script(meson_make_symlink,
                            'setarch',
                            usrbin_exec_dir / link)
    manlinks += {link + '.8': 'setarch.8'}
  endforeach
endif

opt = get_option('build-eject') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'eject',
  eject_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [mount_dep],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exe = exe
  manadocs += eject_manadocs
  bashcompletions += ['eject']
endif

opt = get_option('build-losetup') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'losetup',
  losetup_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  manadocs += losetup_manadocs
  exes += exe
  bashcompletions += ['losetup']
endif

opt = opt and 'losetup' in static_programs
exe = executable(
  'losetup.static',
  losetup_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common,
               lib_smartcols_static],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
endif

opt = get_option('build-zramctl') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'zramctl',
  zramctl_sources,
  systemd_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : systemd_deps,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += zramctl_manadocs
  bashcompletions += ['zramctl']
endif

opt = get_option('build-prlimit') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_PRLIMIT').to_string() == '1') \
      .allowed()
exe = executable(
  'prlimit',
  prlimit_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += prlimit_manadocs
  bashcompletions += ['prlimit']
endif

opt = get_option('build-lsns') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'lsns',
  lsns_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [mount_dep],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsns_manadocs
  bashcompletions += ['lsns']
endif

opt = get_option('build-mount') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mount',
  mount_sources,
  selinux_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [mount_dep] + selinux_deps,
  install_mode : suid_install_mode,
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'umount',
  umount_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [mount_dep],
  install_mode : suid_install_mode,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += [exe, exe2]
  manadocs += [fstab_manadocs,
              mount_manadocs,
	            umount_manadocs]
  bashcompletions += ['mount', 'umount']
endif

opt2 = opt and 'mount' in static_programs
exe = executable(
  'mount.static',
  mount_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common],
  dependencies : [mount_static_dep],
  install : opt2,
  build_by_default : opt2)
if opt2 and not is_disabler(exe)
  exes += exe
endif

opt2 = opt and 'umount' in static_programs
exe = executable(
  'umount.static',
  umount_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common],
  dependencies : [mount_static_dep],
  install : opt2,
  build_by_default : opt2)
if opt2 and not is_disabler(exe)
  exes += exe
endif

# setuid?

opt = get_option('build-swapon') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'swapon',
  swapon_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [blkid_dep, mount_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += swapon_manadocs
  bashcompletions += ['swapon']
endif

opt = get_option('build-swapoff') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'swapoff',
  swapoff_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [blkid_dep, mount_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manlinks += {'swapoff.8': 'swapon.8'}
  bashcompletions += ['swapoff']
endif

opt = get_option('build-lscpu') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .require(conf.get('HAVE_CPU_SET_T').to_string() == '1') \
      .allowed()
exe = executable(
  'lscpu',
  lscpu_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [rtas_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lscpu_manadocs
  bashcompletions += ['lscpu']
endif

opt = get_option('build-chcpu') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_cpu_set_t) \
      .allowed()
exe = executable(
  'chcpu',
  chcpu_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += chcpu_manadocs
  bashcompletions += ['chcpu']
endif

opt = get_option('build-wdctl') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_LINUX_WATCHDOG_H').to_string() == '1') \
      .allowed()
exe = executable(
  'wdctl',
  wdctl_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += wdctl_manadocs
  bashcompletions += ['wdctl']
endif

opt = get_option('build-mountpoint') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mountpoint',
  mountpoint_sources,
  include_directories : includes,
  dependencies : [mount_dep],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += mountpoint_manadocs
  bashcompletions += ['mountpoint']
endif

opt = get_option('build-fallocate') \
    .disable_auto_if(build_all_programs.disabled()) \
    .require(LINUX) \
    .require(conf.get('HAVE_FALLOCATE').to_string() == '1') \
    .require(conf.get('HAVE_POSIX_FALLOCATE').to_string() == '1') \
    .allowed()
exe = executable(
  'fallocate',
  fallocate_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fallocate_manadocs
  bashcompletions += ['fallocate']
endif

opt = get_option('build-pivot_root') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'pivot_root',
  pivot_root_sources,
  include_directories : includes,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += pivot_root_manadocs
  bashcompletions += ['pivot_root']
endif

opt = get_option('build-switch_root') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_dirfd or have_ddfd) \
      .require(conf.get('HAVE_SYS_STATFS_H').to_string() == '1') \
      .allowed()
exe = executable(
  'switch_root',
  switch_root_sources,
  include_directories : includes,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += switch_root_manadocs
endif

opt = get_option('build-unshare') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'unshare',
  unshare_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [mount_dep],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += unshare_manadocs
  bashcompletions += ['unshare']
endif

opt = opt and 'unshare' in static_programs
exe = executable(
  'unshare.static',
  unshare_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [mount_dep],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
endif

opt = get_option('build-nsenter') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SYS_STATFS_H').to_string() == '1') \
      .allowed()
exe = executable(
  'nsenter',
  nsenter_sources,
  selinux_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : selinux_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += nsenter_manadocs
  bashcompletions += ['nsenter']
endif

opt = opt and 'nsenter' in static_programs
exe = executable(
  'nsenter.static',
  nsenter_sources,
  selinux_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : selinux_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
endif

opt = get_option('build-setpriv') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed() \
      and lib_cap_ng.found() \
      and cc.has_header('linux/seccomp.h')
exe = executable(
  'setpriv',
  setpriv_sources,
  logindefs_c,
  econf_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_cap_ng] + econf_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += setpriv_manadocs
  bashcompletions += ['setpriv']
endif

opt = get_option('build-flock') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'flock',
  flock_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : realtime_libs,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += flock_manadocs
  bashcompletions += ['flock']
endif

opt = get_option('build-lsirq') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_CPU_SET_T').to_string() == '1') \
      .allowed()
exe = executable(
  'lsirq',
  lsirq_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsirq_manadocs
  bashcompletions += ['lsirq']
endif

opt = get_option('build-irqtop') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SYS_EPOLL_H').to_string() == '1') \
      .require(conf.get('HAVE_CPU_SET_T').to_string() == '1') \
      .allowed()
exe = executable(
  'irqtop',
  irqtop_sources,
  include_directories : includes,
  dependencies : [realtime_libs, curses_libs],
  link_with : [lib_common,
               lib_smartcols,
	       lib_tcolors],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += irqtop_manadocs
  bashcompletions += ['irqtop']
endif

opt = get_option('build-lsipc') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX, error_message : 'only supported on Linux') \
      .require(build_libsmartcols, error_message : 'build-libsmartcols is disabled') \
      .allowed()
exe = executable(
  'lsipc',
  lsipc_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : posixipc_libs,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsipc_manadocs
  bashcompletions += ['lsipc']
endif

opt = build_hwclock
exe = executable(
  'hwclock',
  hwclock_sources,
  include_directories : includes,
  link_with :    [lib_common],
  dependencies : [lib_m,
                  lib_audit],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs +=  hwclock_manadocs
  bashcompletions += ['hwclock']
endif

opt = get_option('build-mkfs') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mkfs',
  mkfs_sources,
  include_directories : includes,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += mkfs_manadocs
  bashcompletions += ['mkfs']
endif

opt = get_option('build-bfs') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mkfs.bfs',
  mkfs_bfs_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += mkfs_bfs_manadocs
  bashcompletions += ['mkfs.bfs']
endif

opt = get_option('build-isosize') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'isosize',
  isosize_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += isosize_manadocs
  bashcompletions += ['isosize']
endif

opt = get_option('build-mkswap') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mkswap',
  mkswap_sources,
  include_directories : includes,
  link_with : [lib_common] + (build_libuuid ? [lib_uuid] : []),
  dependencies : (build_libblkid ? [blkid_dep] : []) + selinux_deps,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += mkswap_manadocs
  bashcompletions += ['mkswap']
endif

opt = get_option('build-swaplabel') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(build_libblkid, error_message : 'build-libblkid is disabled') \
      .allowed()
exe = executable(
  'swaplabel',
  swaplabel_sources,
  include_directories : includes,
  link_with : [lib_common] + (build_libuuid ? [lib_uuid] : []),
  dependencies : [blkid_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += swaplabel_manadocs
  bashcompletions += ['swaplabel']
endif

opt = get_option('build-fsck') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'fsck',
  fsck_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [blkid_dep, mount_dep, realtime_libs],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fsck_manadocs
  bashcompletions += ['fsck']
endif

opt = get_option('build-minix') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mkfs.minix',
  mkfs_minix_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'test_mkfs_minix',
  mkfs_minix_sources,
  include_directories : includes,
  c_args : '-DTEST_SCRIPT',
  link_with : [lib_common],
  build_by_default : opt and program_tests)
exe3 = executable(
  'fsck.minix',
  fsck_minix_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += [exe, exe2, exe3]
  manadocs += [mkfs_minix_manadocs, fsck_minix_manadocs]
  bashcompletions += ['mkfs.minix', 'fsck.minix']
endif

opt = get_option('build-cramfs') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mkfs.cramfs',
  mkfs_cramfs_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_z],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'fsck.cramfs',
  fsck_cramfs_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_z],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += [exe, exe2]
  manadocs += [mkfs_cramfs_manadocs, fsck_cramfs_manadocs]
  bashcompletions += ['mkfs.cramfs', 'fsck.cramfs']
endif

opt = get_option('build-raw') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX, error_message : 'only supported on Linux') \
      .require(cc.has_header('linux/raw.h'),
               error_message : 'linux/raw.h header not found') \
      .allowed()
exe = executable(
  'raw',
  raw_sources,
  include_directories : includes,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += raw_manadocs
  bashcompletions += ['raw']
endif

opt = get_option('build-fdformat') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .require(LINUX, error_message : 'only supported on Linux') \
      .allowed()
exe = executable(
  'fdformat',
  fdformat_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fdformat_manadocs
  bashcompletions += ['fdformat']
endif

opt = get_option('build-blockdev') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'blockdev',
  blockdev_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += blockdev_manadocs
  bashcompletions += ['blockdev']
endif

opt = get_option('build-fdisks') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
if opt and not have_dirfd and not have_ddfd
  error('neither dirfd nor ddfd are available')
endif
exe = executable(
  'fdisk',
  fdisk_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_fdisk,
               lib_smartcols,
               lib_tcolors],
  dependencies : [lib_readline],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  bashcompletions += ['fdisk']
endif

opt2 = opt and 'fdisk' in static_programs
exe = executable(
  'fdisk.static',
  fdisk_sources,
  link_args : ['--static'],
  include_directories : includes,
  link_with : [lib_common,
               lib_tcolors,
               lib_fdisk_static,
               lib_smartcols_static],
  dependencies : [lib_readline_static],
  install_dir : sbindir,
  install : opt2,
  build_by_default : opt2)
if opt2 and not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sfdisk',
  sfdisk_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_fdisk,
               lib_smartcols,
               lib_tcolors],
  dependencies : [lib_readline],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  bashcompletions += ['sfdisk']
endif

opt2 = opt and 'sfdisk' in static_programs
exe = executable(
  'sfdisk.static',
  sfdisk_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_tcolors,
               lib_fdisk_static,
               lib_smartcols_static],
  dependencies : [lib_readline_static],
  install_dir : sbindir,
  install : opt2,
  build_by_default : opt2)
if opt2 and not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'cfdisk',
  cfdisk_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_fdisk,
               lib_smartcols,
               lib_tcolors],
  dependencies : [curses_libs, mount_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += cfdisk_manadocs + fdisk_manadocs + sfdisk_manadocs
  bashcompletions += ['cfdisk']
endif

opt = get_option('build-partx') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_LINUX_BLKPG_H').to_string() == '1') \
      .allowed()
exe = executable(
  'addpart',
  addpart_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'delpart',
  delpart_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe3 = executable(
  'resizepart',
  resizepart_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe4 = executable(
  'partx',
  partx_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [blkid_dep],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += [exe, exe2, exe3, exe4]
  manadocs += addpart_manadocs + delpart_manadocs + resizepart_manadocs + partx_manadocs
  bashcompletions += ['addpart', 'delpart', 'resizepart', 'partx']
endif
opt = opt and 'partx' in static_programs
exe = executable(
  'addpart.static',
  addpart_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'delpart.static',
  delpart_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe3 = executable(
  'resizepart.static',
  resizepart_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe4 = executable(
  'partx.static',
  partx_sources,
  include_directories : includes,
  link_args : ['--static'],
  link_with : [lib_common,
               lib_smartcols_static],
  dependencies : [blkid_static_dep],
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)

if opt and not is_disabler(exe)
  exes += [exe, exe2, exe3, exe4]
endif

############################################################

opt = get_option('build-script') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_pty) \
      .allowed()
exe = executable(
  'script',
  script_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_util,
                  lib_utempter,
                  realtime_libs,
                  math_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += script_manadocs
  bashcompletions += ['script']
endif

exe = executable(
  'test_script',
  script_sources,
  include_directories : includes,
  c_args : '-DTEST_SCRIPT',
  link_with : [lib_common],
  dependencies : [lib_util,
                  lib_utempter,
                  realtime_libs,
                  math_libs],
  build_by_default : opt and program_tests)
if opt and not is_disabler(exe)
  exes += exe
endif

opt = get_option('build-scriptutils') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_pty) \
      .allowed()
exe = executable(
  'scriptlive',
  scriptlive_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_util,
                  realtime_libs,
                  math_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += scriptlive_manadocs
  bashcompletions += ['scriptlive']
endif

exe = executable(
  'scriptreplay',
  scriptreplay_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [math_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += scriptreplay_manadocs
  bashcompletions += ['scriptreplay']
endif

opt = get_option('build-agetty') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(cc.has_header_symbol('paths.h', '_PATH_UTMP')) \
      .allowed()
exe = executable(
  'agetty',
  agetty_sources,
  logindefs_c,
  systemd_sources, econf_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [BSD ? lib_util : []] + systemd_deps + econf_deps,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += agetty_manadocs
endif

opt = get_option('build-setterm') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SYS_KLOG_H').to_string() == '1') \
      .allowed()
exe = executable(
  'setterm',
  setterm_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [terminfo_libs],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += setterm_manadocs
  bashcompletions += ['setterm']
endif

opt = get_option('build-mesg') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mesg',
  mesg_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += mesg_manadocs
  bashcompletions += ['mesg']
endif

tty_setgid = get_option('tty-setgid')
if tty_setgid
  tty_install_mode = [ 'rwxr-sr-x', 'root', 'tty' ]
else
  tty_install_mode = [ false, false, false ]
endif

opt = get_option('build-wall') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'wall',
  wall_sources,
  systemd_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : systemd_deps,
  install_dir : usrbin_exec_dir,
  install_mode : tty_install_mode,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += wall_manadocs
  bashcompletions += ['wall']
endif

# chgrp tty $(DESTDIR)$(usrbin_execdir)/wall
# chmod g+s $(DESTDIR)$(usrbin_execdir)/wall

opt = get_option('build-write') \
      .disable_auto_if(not build_all_programs.enabled()) \
      .require(cc.has_header_symbol('paths.h', '_PATH_UTMP')) \
      .allowed()
exe = executable(
  'write',
  write_sources,
  systemd_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : systemd_deps,
  install_dir : usrbin_exec_dir,
  install_mode : tty_install_mode,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += write_manadocs
  bashcompletions += ['write']
endif

# chgrp tty $(DESTDIR)$(usrbin_execdir)/write
# chmod g+s $(DESTDIR)$(usrbin_execdir)/write

opt = get_option('build-login') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'login',
  login_sources,
  logindefs_c,
  shells_c,
  econf_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_pam,
                  lib_audit] + econf_deps,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += login_manadocs
endif

opt = get_option('build-sulogin') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SHADOW_H').to_string() == '1') \
      .allowed()
exe = executable(
  'sulogin',
  sulogin_sources,
  selinux_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [lib_crypt] + selinux_deps,
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += sulogin_manadocs
endif

opt = get_option('build-cal') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'cal',
  cal_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_tcolors],
  dependencies : tcolors_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += cal_manadocs
  bashcompletions += ['cal']
endif

opt = get_option('build-logger') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'logger',
  logger_sources,
  systemd_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : systemd_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += logger_manadocs
  bashcompletions += ['logger']
endif

exe = executable(
  'test_logger',
  logger_sources,
  systemd_sources, common_dl_sources,
  include_directories : includes,
  c_args : '-DTEST_LOGGER',
  link_with : [lib_common],
  dependencies : systemd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

opt = get_option('build-look') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'look',
  look_sources,
  include_directories : includes,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += look_manadocs
  bashcompletions += ['look']
endif

opt = get_option('build-mcookie') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'mcookie',
  mcookie_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += mcookie_manadocs
  bashcompletions += ['mcookie']
endif

if build_liblastlog2
  manadocs += lib_lastlog2_manadocs
  opt = build_lastlog2
  exe = executable(
    'lastlog2',
    lastlog2_sources,
    include_directories : includes,
    link_with : [lib_common, lib_lastlog2],
    install_dir : usrbin_exec_dir,
    install : opt,
    build_by_default : opt)
  if opt and not is_disabler(exe)
    exes += exe
    manadocs += lastlog2_manadocs
    bashcompletions += ['lastlog2']
  endif
endif

opt = get_option('build-namei') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'namei',
  namei_sources,
  selinux_sources, common_dl_sources,
  include_directories : includes,
  dependencies : selinux_deps,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += namei_manadocs
  bashcompletions += ['namei']
endif

opt = get_option('build-whereis') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'whereis',
  whereis_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += whereis_manadocs
  bashcompletions += ['whereis']
endif

opt = get_option('build-lslocks') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'lslocks',
  lslocks_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [mount_dep],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lslocks_manadocs
  bashcompletions += ['lslocks']
endif

opt = get_option('build-lsblk') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'lsblk',
  lsblk_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_tcolors,
               lib_smartcols],
  dependencies : [blkid_dep, lib_udev, mount_dep],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsblk_manadocs
  bashcompletions += ['lsblk']
endif

errnos_h = custom_target('errnos.h',
  input : 'tools/all_errnos',
  output : 'errnos.h',
  command : ['tools/all_errnos', sed.full_path(), '@OUTPUT@',
             cc.cmd_array(), get_option('c_args')],
)

opt = get_option('build-lsfd') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(lib_rt.found()) \
      .allowed() \
      and cc.has_header_symbol('linux/bpf.h', 'BPF_OBJ_NAME_LEN') \
      and cc.has_header_symbol('linux/bpf.h', 'BPF_TAG_SIZE')
exe = executable(
  'lsfd',
  lsfd_sources, errnos_h,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [lib_rt],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsfd_manadocs
  bashcompletions += ['lsfd']
endif

opt = get_option('build-uuidgen') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(build_libuuid, error_message : 'build-libuuid is disabled') \
      .allowed()
exe = executable(
  'uuidgen',
  uuidgen_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_uuid],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += uuidgen_manadocs
  bashcompletions += ['uuidgen']
endif

opt = get_option('build-uuidparse') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(build_libuuid, error_message : 'build-libuuid is disabled') \
      .require(build_libsmartcols, error_message : 'build-libsmartcols is disabled') \
      .allowed()
exe = executable(
  'uuidparse',
  uuidparse_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_uuid,
               lib_smartcols],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += uuidparse_manadocs
  bashcompletions += ['uuidparse']
endif

opt = build_uuidd
exe = executable(
  'uuidd',
  uuidd_sources,
  systemd_sources, common_dl_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_uuid],
  dependencies : [realtime_libs] + systemd_deps,
  install_dir : usrsbin_exec_dir,
  install : opt,
  build_by_default : opt)
exe2 = executable(
  'test_uuidd',
  test_uuidd_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_uuid],
  dependencies : thread_libs,
  build_by_default : opt and program_tests)
if opt and not is_disabler(exe)
  exes += [exe, exe2]
  manadocs += uuidd_manadocs
  bashcompletions += ['uuidd']
endif

opt = get_option('build-blkid') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(build_libblkid, error_message : 'build-libblkid is disabled') \
      .allowed()
exe = executable(
  'blkid',
  blkid_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [blkid_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += blkid_manadocs
  bashcompletions += ['blkid']
endif

opt = opt and 'blkid' in static_programs
exe = executable(
  'blkid.static',
  blkid_sources,
  include_directories : includes,
  link_with : [lib_common],
  dependencies : [blkid_static_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
endif

have_copy_file_range = conf.get('HAVE_COPY_FILE_RANGE').to_string() == '1' \
  or cc.has_header_symbol('sys/syscall.h', 'SYS_copy_file_range')
opt = get_option('build-copyfilerange') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX and have_copy_file_range) \
      .allowed()
exe = executable(
  'copyfilerange',
  copyfilerange_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += copyfilerange_manadocs
  bashcompletions += ['copyfilerange']
endif

exe = executable(
  'sample-mkfs',
  'libblkid/samples/mkfs.c',
  include_directories : includes,
  dependencies : [blkid_dep],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-partitions',
  'libblkid/samples/partitions.c',
  include_directories : includes,
  dependencies : [blkid_dep],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-superblocks',
  'libblkid/samples/superblocks.c',
  include_directories : includes,
  dependencies : [blkid_dep],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-topology',
  'libblkid/samples/topology.c',
  include_directories : includes,
  dependencies : [blkid_dep],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_blkid_fuzz_sample',
  'libblkid/src/fuzz.c',
  include_directories: includes,
  dependencies : [blkid_dep],
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

############################################################

opt = get_option('build-findfs') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'findfs',
  findfs_sources,
  include_directories : includes,
  dependencies : [blkid_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += findfs_manadocs
  bashcompletions += ['findfs']
endif

opt = get_option('build-wipefs') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(build_libblkid, error_message : 'build-libblkid is disabled') \
      .require(build_libsmartcols, error_message : 'build-libsmartcols is disabled') \
      .allowed()
exe = executable(
  'wipefs',
  wipefs_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [blkid_dep],
  install_dir : sbindir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += wipefs_manadocs
  bashcompletions += ['wipefs']
endif

opt = get_option('build-findmnt') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'findmnt',
  findmnt_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  dependencies : [blkid_dep, lib_udev, mount_dep],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += findmnt_manadocs
  bashcompletions += ['findmnt']
endif

opt = get_option('build-kill') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'kill',
  kill_sources,
  include_directories : includes,
  link_with : [lib_common],
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += kill_manadocs
endif

opt = get_option('build-rename') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'rename',
  rename_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += rename_manadocs
  bashcompletions += ['rename']
endif

opt = build_getopt
exe = executable(
  'getopt',
  getopt_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += getopt_manadocs
  bashcompletions += ['getopt']
endif

opt = get_option('build-fincore') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX) \
      .allowed()
exe = executable(
  'fincore',
  fincore_sources,
  include_directories : includes,
  link_with : [lib_common,
               lib_smartcols],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fincore_manadocs
  bashcompletions += ['fincore']
endif

opt = get_option('build-hardlink') \
      .disable_auto_if(build_all_programs.disabled()) \
      .allowed()
exe = executable(
  'hardlink',
  hardlink_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += hardlink_manadocs
  bashcompletions += ['hardlink']
endif

opt = get_option('build-pipesz') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(cc.has_header_symbol('fcntl.h', 'F_GETPIPE_SZ',
                                    args : '-D_GNU_SOURCE')) \
      .allowed()
exe = executable(
  'pipesz',
  pipesz_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += pipesz_manadocs
  bashcompletions += ['pipesz']
endif

exe = executable(
  'test_cal',
  cal_sources,
  include_directories : includes,
  c_args : '-DTEST_CAL',
  link_with : [lib_common,
               lib_tcolors],
  dependencies : tcolors_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

have_posix_fadvise = conf.get('HAVE_POSIX_FADVISE').to_string() == '1'

opt = get_option('build-fadvise') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_posix_fadvise) \
      .allowed()
exe = executable(
  'fadvise',
  fadvise_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += fadvise_manadocs
  bashcompletions += ['fadvise']
endif

opt = get_option('build-waitpid') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX and conf.get('HAVE_PIDFD_OPEN').to_string() == '1') \
      .allowed()
exe = executable(
  'waitpid',
  waitpid_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += waitpid_manadocs
  bashcompletions += ['waitpid']
endif

syscalls_h = custom_target('syscalls.h',
  input : 'tools/all_syscalls',
  output : 'syscalls.h',
  command : ['tools/all_syscalls', sed.full_path(), '@OUTPUT@',
             cc.cmd_array(), get_option('c_args')],
)

have_linux_audit_h = cc.has_header('linux/audit.h')
have_linux_seccomp_h = cc.has_header('linux/seccomp.h')
have_audit_arch_native = cc.compiles(fs.read('include/audit-arch.h'), name : 'has AUDIT_ARCH_NATIVE')

opt = get_option('build-enosys') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_linux_audit_h and have_linux_seccomp_h and have_audit_arch_native) \
      .allowed()
exe = executable(
  'enosys',
  'misc-utils/enosys.c', syscalls_h, errnos_h,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += enosys_manadocs
  bashcompletions += ['enosys']
endif

opt = get_option('build-lsclocks') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(have_linux_rtc_h) \
      .allowed()
exe = executable(
  'lsclocks',
  lsclocks_sources,
  include_directories : includes,
  link_with : [lib_common, lib_smartcols],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += lsclocks_manadocs
  bashcompletions += ['lsclocks']
endif

opt = get_option('build-exch') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_RENAMEAT2').to_string() == '1') \
      .allowed()
exe = executable(
  'exch',
  exch_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += exch_manadocs
  bashcompletions += ['exch']
endif

opt = get_option('build-getino') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(LINUX and conf.get('HAVE_PIDFD_OPEN').to_string() == '1' \
        and conf.get('HAVE_STATX').to_string() == '1' \
        and conf.get('HAVE_STRUCT_STATX').to_string() == '1') \
      .allowed()
exe = executable(
  'getino',
  getino_sources,
  include_directories : includes,
  link_with : [lib_common],
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)
if opt and not is_disabler(exe)
  exes += exe
  manadocs += getino_manadocs
  bashcompletions += ['getino']
endif

############################################################

opt = get_option('build-schedutils') \
      .disable_auto_if(build_all_programs.disabled()) \
      .require(conf.get('HAVE_SCHED_GETSCHEDULER').to_string() == '1') \
      .require(conf.get('HAVE_SYS_PRCTL_H').to_string() == '1') \
      .require(conf.get('HAVE_CPU_SET_T').to_string() == '1') \
      .allowed()
exe = executable(
  'chrt',
  'schedutils/chrt.c',
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)

exe2 = executable(
  'ionice',
  'schedutils/ionice.c',
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)

exe3 = executable(
  'taskset',
  'schedutils/taskset.c',
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)

exe4 = executable(
  'uclampset',
  'schedutils/uclampset.c',
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)

exe5 = executable(
  'coresched',
  'schedutils/coresched.c',
  include_directories : includes,
  link_with : lib_common,
  install_dir : usrbin_exec_dir,
  install : opt,
  build_by_default : opt)

if opt and not is_disabler(exe)
  exes += [exe, exe2, exe3, exe4, exe5]
  manadocs += schedutils_manadocs
  bashcompletions += ['chrt', 'ionice', 'taskset', 'uclampset', 'coresched']
endif

############################################################

# TODO: when autotools compat is not needed, s/_/-/g in file names?

exe = executable(
  'test_ttyutils',
  'lib/ttyutils.c',
  c_args : ['-DTEST_PROGRAM_TTYUTILS'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_blkdev',
  'lib/blkdev.c',
  c_args : ['-DTEST_PROGRAM_BLKDEV'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_ismounted',
  'lib/ismounted.c',
  c_args : ['-DTEST_PROGRAM_ISMOUNTED'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_mangle',
  'lib/mangle.c',
  c_args : ['-DTEST_PROGRAM_MANGLE'],
  include_directories : dir_include,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_strutils',
  'lib/strutils.c',
  c_args : ['-DTEST_PROGRAM_STRUTILS'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_colors',
  'lib/colors.c',
  'lib/color-names.c',
  c_args : ['-DTEST_PROGRAM_COLORS'],
  include_directories : dir_include,
  link_with : [lib_common, lib_tcolors],
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_randutils',
  'lib/randutils.c',
  c_args : ['-DTEST_PROGRAM_RANDUTILS'],
  include_directories : dir_include,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_parsepid',
  'lib/pidutils.c',
  c_args : ['-DTEST_PROGRAM_PARSEPID'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_remove_env',
  'lib/env.c',
  c_args : ['-DTEST_PROGRAM_ENV'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

if conf.get('HAVE_OPENAT').to_string() == '1' \
   and conf.get('HAVE_DIRFD').to_string() == '1'
  exe = executable(
    'test_procfs',
    'lib/procfs.c',
    c_args : ['-DTEST_PROGRAM_PROCFS'],
    include_directories : dir_include,
    link_with : lib_common,
    build_by_default: program_tests)
  if not is_disabler(exe)
    exes += exe
  endif

  exe = executable(
    'test_path',
    'lib/path.c',
    c_args : ['-DTEST_PROGRAM_PATH'],
    include_directories : dir_include,
    link_with : lib_common,
    build_by_default: program_tests)
  if not is_disabler(exe)
    exes += exe
  endif
endif

if have_pty
  exe = executable(
    'test_pty',
    pty_session_c,
    monotonic_c,
    c_args : ['-DTEST_PROGRAM_PTY'],
    include_directories : dir_include,
    link_with : [lib_common],
    dependencies : [realtime_libs,
                    lib_util],
    build_by_default: program_tests)
  if not is_disabler(exe)
    exes += exe
  endif
endif

if LINUX
  exe = executable(
    'test_cpuset',
    'lib/cpuset.c',
    c_args : ['-DTEST_PROGRAM_CPUSET'],
    include_directories : dir_include,
    link_with : lib_common,
    build_by_default: program_tests)
  if not is_disabler(exe)
    exes += exe
  endif
endif

exe = executable(
  'test_sysfs',
  'lib/sysfs.c',
  c_args : ['-DTEST_PROGRAM_SYSFS'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_pager',
  'lib/pager.c',
  c_args : ['-DTEST_PROGRAM_PAGER'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_linux_version',
  'lib/linux_version.c',
  c_args : ['-DTEST_PROGRAM_LINUXVERSION'],
  include_directories : dir_include,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_fileutils',
  'lib/fileutils.c',
  c_args : ['-DTEST_PROGRAM_FILEUTILS'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_canonicalize',
  'lib/canonicalize.c',
  'lib/fileutils.c',
  c_args : ['-DTEST_PROGRAM_CANONICALIZE'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_timeutils',
  'lib/timeutils.c',
  c_args : ['-DTEST_PROGRAM_TIMEUTILS'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_configs',
  'lib/configs.c',
  c_args : ['-DTEST_PROGRAM_CONFIGS'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_pwdutils',
  'lib/pwdutils.c',
  c_args : ['-DTEST_PROGRAM'],
  include_directories : dir_include,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_logindefs',
  'lib/logindefs.c',
  econf_sources, common_dl_sources,
  c_args : ['-DTEST_PROGRAM'],
  include_directories : dir_include,
  link_with : lib_common,
  dependencies : econf_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

############################################################

exe = executable(
  'test_uuid_parser',
  'libuuid/src/test_uuid.c',
  include_directories : [dir_include, dir_libuuid],
  link_with : lib_uuid,
  dependencies : socket_libs,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_uuid_time',
  test_uuid_time_sources,
  include_directories : [dir_include],
  link_with : lib_uuid,
  c_args : '-DTEST_PROGRAM',
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

############################################################

libfdisk_tests_cflags = ['-DTEST_PROGRAM']
libfdisk_tests_ldadd = [lib_fdisk_static, lib_uuid]
libfdisk_tests_ldadd_deps = [blkid_dep]

exe = executable(
  'test_fdisk_ask',
  'libfdisk/src/ask.c',
  c_args : libfdisk_tests_cflags,
  include_directories : lib_fdisk_includes,
  link_with : libfdisk_tests_ldadd,
  dependencies : libfdisk_tests_ldadd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_fdisk_gpt',
  'libfdisk/src/gpt.c',
  c_args : libfdisk_tests_cflags,
  include_directories : lib_fdisk_includes,
  link_with : libfdisk_tests_ldadd,
  dependencies : libfdisk_tests_ldadd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_fdisk_utils',
  'libfdisk/src/utils.c',
  c_args : libfdisk_tests_cflags,
  include_directories : lib_fdisk_includes,
  link_with : libfdisk_tests_ldadd,
  dependencies : libfdisk_tests_ldadd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_fdisk_script',
  'libfdisk/src/script.c',
  c_args : libfdisk_tests_cflags,
  include_directories : lib_fdisk_includes,
  link_with : libfdisk_tests_ldadd,
  dependencies : libfdisk_tests_ldadd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_fdisk_version',
  'libfdisk/src/version.c',
  c_args : libfdisk_tests_cflags,
  include_directories : lib_fdisk_includes,
  link_with : libfdisk_tests_ldadd,
  dependencies : libfdisk_tests_ldadd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_fdisk_item',
  'libfdisk/src/item.c',
  c_args : libfdisk_tests_cflags,
  include_directories : lib_fdisk_includes,
  link_with : libfdisk_tests_ldadd,
  dependencies : libfdisk_tests_ldadd_deps,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

sample_fdisk_ldadd = [lib_common, lib_fdisk]

exe = executable(
  'sample-fdisk-mkpart',
  'libfdisk/samples/mkpart.c',
  include_directories : lib_fdisk_includes,
  link_with : sample_fdisk_ldadd,
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-fdisk-mkpart-fullspec',
  'libfdisk/samples/mkpart-fullspec.c',
  include_directories : lib_fdisk_includes,
  link_with : sample_fdisk_ldadd,
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

############################################################

exe = executable(
  'test_cap',
  'tests/helpers/test_cap.c',
  include_directories : includes,
  dependencies : [lib_cap_ng],
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_mbsencode',
  'tests/helpers/test_mbsencode.c',
  include_directories : includes,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_byteswap',
  'tests/helpers/test_byteswap.c',
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_md5',
  'tests/helpers/test_md5.c',
  md5_c,
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_sha1',
  'tests/helpers/test_sha1.c',
  sha1_c,
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_pathnames',
  'tests/helpers/test_pathnames.c',
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_strerror',
  'tests/helpers/test_strerror.c',
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_sysinfo',
  'tests/helpers/test_sysinfo.c',
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_sigreceive',
  'tests/helpers/test_sigreceive.c',
  include_directories : includes,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_sigstate',
  'tests/helpers/test_sigstate.c',
  include_directories : includes,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_tiocsti',
  'tests/helpers/test_tiocsti.c',
  include_directories : includes,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_uuid_namespace',
  'tests/helpers/test_uuid_namespace.c',
  predefined_c,
  unpack_c,
  unparse_c,
  include_directories : includes,
  build_by_default: program_tests)
exes += exe

exe = executable(
  'test_kill_pidfdino',
  'tests/helpers/test_kill_pidfdino.c',
  include_directories : includes,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

if LINUX
  test_mkfds_c_args = []
  test_mkfds_deps = []
  test_mkfds_sources = [
    'tests/helpers/test_mkfds.c',
    'tests/helpers/test_mkfds.h',
    'tests/helpers/test_mkfds_ppoll.c',
  ]
  if lib_rt.found()
    test_mkfds_deps += [lib_rt]
  endif
  if cc.has_header_symbol('linux/bpf.h', 'BPF_LINK_CREATE')
    test_mkfds_c_args += ['-DHAVE_BPF_LINK_CREATE']
  endif
  if cc.has_header_symbol('linux/bpf.h', 'BPF_F_MMAPABLE')
    test_mkfds_c_args += ['-DHAVE_BPF_F_MMAPABLE']
  endif
  if cc.has_header('linux/io_uring.h')
    test_mkfds_c_args += ['-DHAVE_LINUX_IO_URING_H']
  endif
  if lib_fuse.found()
    test_mkfds_sources += ['tests/helpers/test_mkfds_hungfs.c']
    test_mkfds_deps += [lib_fuse]
  endif
  exe = executable(
    'test_mkfds',
    test_mkfds_sources,
    include_directories : includes,
    link_with : lib_smartcols_static,
    dependencies : test_mkfds_deps,
    c_args : test_mkfds_c_args,
    build_by_default: program_tests)
  exes += exe
endif

opt = conf.get('HAVE_FALLOCATE').to_string() == '1'
exe = executable(
  'test_enosys',
  'tests/helpers/test_enosys.c',
  include_directories : includes,
  build_by_default: opt and program_tests)
if opt and not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_open_twice',
  'tests/helpers/test_open_twice.c',
  include_directories : includes,
  build_by_default: program_tests)
exes += exe

exe = executable(
  'test_scols_termreduce',
  'tests/helpers/test_scols_termreduce.c',
   include_directories : includes,
   link_with : [lib_smartcols],
   build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_threads_create',
  'tests/helpers/test_threads_create.c',
  include_directories : includes,
  dependencies : thread_libs,
  link_with : lib_common,
  build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

opt = conf.get('HAVE_SYS_PRCTL_H').to_string() == '1'
exe = executable(
  'test_child_create',
  'tests/helpers/test_child_create.c',
  include_directories : includes,
  link_with : lib_common,
  build_by_default: opt and program_tests )
if opt and not is_disabler(exe)
  exes += exe
endif

############################################################

if conf.get('HAVE_OPENAT').to_string() == '1'
  exe = executable(
    'sample-scols-tree',
    'libsmartcols/samples/tree.c',
    include_directories : includes,
    link_with : [lib_smartcols, lib_common],
    build_by_default: program_tests)
  if not is_disabler(exe)
    exes += exe
  endif
endif

exe = executable(
  'sample-scols-title',
  'libsmartcols/samples/title.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-wrap',
  'libsmartcols/samples/wrap.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-continuous',
  'libsmartcols/samples/continuous.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-continuous-json',
  'libsmartcols/samples/continuous-json.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-maxout',
  'libsmartcols/samples/maxout.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-fromfile',
  'libsmartcols/samples/fromfile.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-grouping-simple',
  'libsmartcols/samples/grouping-simple.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-grouping-tree',
  'libsmartcols/samples/grouping-tree.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-scols-grouping-overlay',
  'libsmartcols/samples/grouping-overlay.c',
  include_directories : includes,
  link_with : [lib_smartcols, lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'sample-mount-overwrite',
  'libmount/samples/overwrite.c',
  include_directories : includes,
  dependencies : [mount_dep],
  link_with : [lib_common],
  build_by_default : program_tests)
if not is_disabler(exe)
  exes += exe
endif

exe = executable(
  'test_boilerplate',
  'Documentation/boilerplate.c',
   include_directories : includes,
   build_by_default: program_tests)
if not is_disabler(exe)
  exes += exe
endif

############################################################

# Let the test runner know whether we're running under asan and export
# some paths. We use a file on disk so that it is possible to run the
# test scripts from commandline without setting any variables.
configure_file(output : 'meson.conf',
               capture : true,
               command : ['echo',
                          '''asan=@0@
PYTHON=@1@
'''.format(get_option('b_sanitize')=='address' ? 'yes' : '',
           python_program.full_path())])

run_sh = find_program('tests/run.sh')
run_target(
  'check',
  command : [run_sh,
             '--srcdir=' + meson.current_source_dir(),
             '--builddir=' + meson.current_build_dir(),
             '--parallel',
             '--nonroot'],
  depends : exes)


manadocs += lib_tcolors_manadocs
if build_libblkid
  manadocs += lib_blkid_manadocs
endif

if build_libsmartcols
  manadocs += lib_smartcols_manadocs
endif

if build_libuuid
  manadocs += lib_uuid_manadocs
  manlinks += {
    'uuid_generate_random.3': 'uuid_generate.3',
    'uuid_generate_time.3': 'uuid_generate.3',
    'uuid_generate_time_safe.3': 'uuid_generate.3',
  }
endif

asciidoctor = find_program('asciidoctor', required : false)
if asciidoctor.found()
  foreach adoc : manadocs
    page = fs.stem(adoc)
    section = page.split('.')[-1]
    mandirn = mandir / 'man' + section
    input = adoc

    custom_target(
      page,
      command : [ asciidoctor,
	  '-b', 'manpage',
	  '-a', 'VERSION=' + meson.project_version(),
	  '-a', 'release-version=' + meson.project_version(),
	  '-a', 'ADJTIME_PATH=/etc/adjtime',
	  '-a', 'package-docdir=' + docdir,
	  '--base-dir=' + meson.current_source_dir(),
          '--destination-dir=' + meson.current_build_dir(),
          '--load-path', '@SOURCE_ROOT@/tools',
          '--require', 'asciidoctor-includetracker',
	  '@INPUT@'],
      input : input,
      output : [page],
      depfile : page + '.deps',
      install: true,
      install_dir : mandirn)
  endforeach

  foreach link_name, target : manlinks
    link_section = link_name.split('.')[-1]
    target_section = target.split('.')[-1]
    meson.add_install_script(meson_make_manpage_stub,
      'man' + target_section / target,
      mandir / 'man' + link_section / link_name)
  endforeach

  subdir('po-man')
endif

if bash_completion.found()
  foreach completion : bashcompletions
    install_data(
      'bash-completion' / completion,
      install_dir : bash_completion.get_variable(pkgconfig : 'completionsdir')
    )
  endforeach
  foreach link_name, target : bashcompletionslinks
    meson.add_install_script(meson_make_symlink,
      target,
      bash_completion.get_variable(pkgconfig : 'completionsdir') / link_name)
  endforeach
endif

# util-linux.pc exposes build-time paths and tool specific feature availability
# via `pkg-config --variable=` for other projects that embed us.
util_linux_pc_vars = {
  'localstatedir' : localstatedir,
  'runstatedir' : runstatedir,
  'sysconfdir' : sysconfdir,
  'sysconfstaticdir' : sysconfstaticdir,
  'systemd_support' : lib_systemd.found() ? '1' : '0',
  'libeconf_support' : lib_econf.found() ? '1' : '0',
  'btrfs_support' : enable_btrfs ? '1' : '0',
  'lastlog2_support' : build_liblastlog2 ? '1' : '0',
  'libcryptsetup_support' : lib_cryptsetup.found() ? '1' : '0',
  'more_secure_pager_support' : build_more_enabled ? '1' : '0',
  'agetty_reload_support' : agetty_reload_enabled ? '1' : '0',
  'agetty_netlink_support' : agetty_netlink_enabled ? '1' : '0',
}

# vendordir/tmpfilesdir could be empty and passing an empty-string
# variable value to pkg.generate() requires Meson 1.4.0, which is
# newer than this project's minimum supported version.
if vendordir != ''
  util_linux_pc_vars += {'vendordir' : vendordir}
endif
if systemd_tmpfiles_dir != ''
  util_linux_pc_vars += {'tmpfilesdir' : systemd_tmpfiles_dir}
endif

pkgconfig.generate(
  name : 'util-linux',
  description : 'A random collection of Linux utilities',
  version : pc_version,
  install_dir : prefixdir / get_option('libdir') / 'pkgconfig',
  variables : util_linux_pc_vars)
