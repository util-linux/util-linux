# Security policy

## Reporting a vulnerability

Report privately via GitHub:
<https://github.com/util-linux/util-linux/security/advisories/new>

Or by email to the maintainer: Karel Zak <kzak@redhat.com>. Plain text,
please.

A useful report states the affected version, which trust boundary is crossed
(see below), and includes a tested reproducer. Reports that do not identify a
boundary, or that cannot be reproduced, are handled as ordinary bugs on the
public issue tracker.

## What util-linux protects

util-linux is a collection of system utilities and libraries. Its security
boundaries are:

* **set-user-ID and set-group-ID programs.** `mount`, `umount` and `su` can be
  installed set-user-ID root; `wall` and `write` are installed set-group-ID
  tty; distributions commonly install `chsh`, `chfn` and `newgrp` set-user-ID
  as well. A bug that lets an unprivileged user gain privileges, reach files
  they may not access, or escape the restrictions the administrator
  configured, is a security bug.

* **Privileged programs acting on behalf of an unprivileged user.** For
  example libmount honouring user-controlled `fstab` entries, mount options or
  mount targets.

* **The login path.** `login`, `agetty`, `su`, `sulogin` and related helpers:
  authentication bypass, or a locked account becoming usable.

Everything else is an ordinary bug. We want ordinary bugs reported too, just
not privately.

## What is not a security bug

These classes are real bugs. We fix them. They are handled in public like any
other bug, and we do not embargo them.

* **Crafted disk metadata.** Partition tables, filesystem superblocks and
  similar on-disk structures parsed by libblkid, libfdisk, `blkid`, `partx`,
  `fdisk`, `lsblk` and friends.

  util-linux assumes the storage media is under the administrator's control.
  Every offset in such metadata is relative to the device it was read from, so
  a corrupted or deliberately malformed image can only make these tools report
  wrong values about *that image* — it cannot describe or reach any other
  device. Whoever supplies the image already controls everything the bad
  metadata can describe.

  Integer overflows, wraparounds, out-of-range offsets and similar defects in
  this code are therefore fixed as normal bugs. This has been the project's
  position for more than a decade. Where an advisory is published for one
  anyway, it carries a low severity.

  Note in particular that an automated consumer probing such an image is not
  the same as an automated decision to write to it. Tools that create
  filesystems or partitions do so according to configuration the administrator
  wrote, applied to devices the administrator designated.

  Memory safety is the exception, and a narrow one. A crash of the probing
  process is an ordinary bug; only memory corruption that may lead to code
  execution in a privileged context is treated as a security issue — for
  example a heap out-of-bounds write in a prober invoked by udev as root.
  Report that privately.

* **Excess of initial privileges.** Anything root can already do. A crash, a
  wrong result, or a file overwritten by a tool that root invoked with root's
  own privileges is not a privilege escalation.

* **Misconfiguration.** Permissions, `fstab` entries or `sudo` rules that
  explicitly grant a user more than intended. A tool behaving as configured is
  not a vulnerability.

* **Unsupported versions.** Only the current release and the maintained stable
  branches are in scope.

## Reports produced with AI assistance

We follow the Linux kernel's rule
(`Documentation/process/security-bugs.rst`):

> If you resorted to AI assistance to identify a bug, you must treat it as
> public.

Bugs found this way surface independently across multiple researchers, often
within days. An embargo protects nobody and only delays the fix.

* Low-impact findings — integer overflows, missing bounds checks, unchecked
  return values, and similar defects with no demonstrated exploit path — go to
  the public issue tracker or come as a pull request. By default we handle
  them in the open.
* Private reporting stays appropriate for a demonstrated privilege escalation
  across one of the boundaries above. Say that a reproducer exists rather than
  publishing it.
* Keep the report short and in plain text. State the affected version. Test
  the reproducer and test any proposed fix. Long reports that enumerate
  speculative consequences, or that carry an untested reproducer, are likely
  to be closed with little discussion.

## Advisories and CVEs

Advisories are published on GitHub. We do not request a CVE for every fix.

Severity reflects what an attacker actually gains on a correctly configured
system, not the worst case imaginable for the code pattern. In particular, a
severity proposed in a report is not adopted without review. Issues in the
classes listed above are published, if at all, with low severity.

Where an already published advisory carries a severity inconsistent with this
policy, we will correct it and ask downstream consumers to re-rate
accordingly. Distributions and scanners that mirror the upstream assessment
should track these updates.

Whether a given advisory applies to a particular system is for its
administrator to decide. We cannot know how a distribution builds, installs
and configures util-linux — in particular whether `mount`, `umount` and `su`
are installed set-user-ID at all.
