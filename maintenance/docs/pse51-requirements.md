# PSE51: the interfaces and definitions that the profile requires

The list below was extracted from the draft IEEE P1003.13/D2.1 of February 2003
(`P1003.13-posix_D2.1.pdf`, in this folder), for the Minimal Realtime System
Profile (PSE51), C-language option. It lists what the draft requires; it does
not say what µOS++ provides (for that see `posix-layer-mapping.md`).

The draft is unapproved, and its text could differ from the standard of 2003,
which was not available. The Ada option (POSIX.5c) is not covered.

## How the list was made

- The units of functionality are those of Table 6-1; their functions are those
  of Table 1-1 of the draft.
- The options are those of Table 6-2; their functions are those of Table B-1
  (Annex B), and the rows that depend on another option are listed only where
  all the options of the condition are required by the profile, or are implied
  by the unit `POSIX_THREADS_BASE` (`_POSIX_THREADS`).
- The text of the PDF was extracted with a script (the PDF has no tools in this
  environment); the result was not compared page by page with the printed draft,
  only checked for consistency (for example, the unit `POSIX_THREADS_BASE` and
  the option `_POSIX_THREADS` give the same functions). Where the draft has an
  obvious misprint, the name was corrected, and the correction is listed in
  "Anomalies of the draft".

## Identification of the profile

- `_POSIX_AEP_REALTIME_MINIMAL`, defined in `<unistd.h>`, indicates conformance
  to PSE51 (6.1.2).
- `_POSIX_AEP_REALTIME_LANG_C99` and `_POSIX_AEP_REALTIME_LANG_Ada95`, defined
  in `<unistd.h>`, indicate the language options (6.1.3).

## Units of functionality (Table 6-1)

The functions, and the other names, that Table 1-1 lists for each unit. When a
referenced standard specifies more, only the services of these units are
required.

### `POSIX_C_LANG_JUMP`

2 names:

`longjmp`, `setjmp`

### `POSIX_C_LANG_SUPPORT`

105 names:

`abs`, `asctime`, `asctime_r`, `atof`, `atoi`, `atol`, `atoll`, `bsearch`,
`calloc`, `ctime`, `ctime_r`, `difftime`, `div`, `feclearexcept`, `fegetenv`,
`fegetexceptflag`, `fegetround`, `feholdexcept`, `feraiseexcept`, `fesetenv`,
`fesetexceptflag`, `fesetround`, `fetestexcept`, `feupdateenv`, `free`,
`gmtime`, `gmtime_r`, `imaxabs`, `imaxdiv`, `isalnum`, `isalpha`, `isblank`,
`iscntrl`, `isdigit`, `isgraph`, `islower`, `isprint`, `ispunct`, `isspace`,
`isupper`, `isxdigit`, `labs`, `ldiv`, `llabs`, `lldiv`, `localeconv`,
`localtime`, `localtime_r`, `malloc`, `memchr`, `memcmp`, `memcpy`, `memmove`,
`memset`, `mktime`, `qsort`, `rand`, `rand_r`, `realloc`, `setlocale`,
`snprintf`, `sprintf`, `srand`, `sscanf`, `strcat`, `strchr`, `strcmp`,
`strcoll`, `strcpy`, `strcspn`, `strerror`, `strerror_r`, `strftime`, `strlen`,
`strncat`, `strncmp`, `strncpy`, `strpbrk`, `strrchr`, `strspn`, `strstr`,
`strtod`, `strtof`, `strtoimax`, `strtok`, `strtok_r`, `strtol`, `strtold`,
`strtoll`, `strtoul`, `strtoull`, `strtoumax`, `strxfrm`, `time`, `tolower`,
`toupper`, `tzname`, `tzset`, `va_arg`, `va_copy`, `va_end`, `va_start`,
`vsnprintf`, `vsprintf`, `vsscanf`

### `POSIX_C_LIB_EXT`

Table 1-1 of the draft does not define this unit (see "Anomalies of the draft").

### `POSIX_DEVICE_IO`

37 names:

`clearerr`, `close`, `fclose`, `fdopen`, `feof`, `ferror`, `fflush`, `fgetc`,
`fgets`, `fileno`, `fopen`, `fprintf`, `fputc`, `fputs`, `fread`, `freopen`,
`fscanf`, `fwrite`, `getc`, `getchar`, `gets`, `open`, `perror`, `printf`,
`putc`, `putchar`, `puts`, `read`, `scanf`, `setbuf`, `setvbuf`, `ungetc`,
`vfprintf`, `vfscanf`, `vprintf`, `vscanf`, `write`

### `POSIX_FILE_LOCKING`

7 names:

`flockfile`, `ftrylockfile`, `funlockfile`, `getc_unlocked`, `getchar_unlocked`,
`putc_unlocked`, `putchar_unlocked`

### `POSIX_PRIORITY_RANGES`

3 names:

`sched_get_priority_max`, `sched_get_priority_min`, `sched_rr_get_interval`

### `POSIX_SIGNALS`

16 names:

`abort`, `alarm`, `kill`, `pause`, `raise`, `sigaction`, `sigaddset`,
`sigdelset`, `sigemptyset`, `sigfillset`, `sigismember`, `signal`, `sigpending`,
`sigprocmask`, `sigsuspend`, `sigwait`

### `POSIX_SINGLE_PROCESS`

6 names:

`confstr`, `getenv`, `setenv`, `sysconf`, `uname`, `unsetenv`

### `POSIX_THREADS_BASE`

41 names:

`pthread_atfork`, `pthread_attr_destroy`, `pthread_attr_getdetachstate`,
`pthread_attr_getschedparam`, `pthread_attr_init`,
`pthread_attr_setdetachstate`, `pthread_attr_setschedparam`, `pthread_cancel`,
`pthread_cleanup_pop`, `pthread_cleanup_push`, `pthread_cond_broadcast`,
`pthread_cond_destroy`, `pthread_cond_init`, `pthread_cond_signal`,
`pthread_cond_timedwait`, `pthread_cond_wait`, `pthread_condattr_destroy`,
`pthread_condattr_init`, `pthread_create`, `pthread_detach`, `pthread_equal`,
`pthread_exit`, `pthread_getspecific`, `pthread_join`, `pthread_key_create`,
`pthread_key_delete`, `pthread_kill`, `pthread_mutex_destroy`,
`pthread_mutex_init`, `pthread_mutex_lock`, `pthread_mutex_trylock`,
`pthread_mutex_unlock`, `pthread_mutexattr_destroy`, `pthread_mutexattr_init`,
`pthread_once`, `pthread_self`, `pthread_setcancelstate`,
`pthread_setcanceltype`, `pthread_setspecific`, `pthread_sigmask`,
`pthread_testcancel`

### `XSI_THREAD_MUTEX_EXT`

2 names:

`pthread_mutexattr_gettype`, `pthread_mutexattr_settype`

### `XSI_THREADS_EXT`

6 names:

`pthread_attr_getguardsize`, `pthread_attr_getstack`,
`pthread_attr_setguardsize`, `pthread_attr_setstack`, `pthread_getconcurrency`,
`pthread_setconcurrency`

## Options (Table 6-2)

Each option must be supported "by defining the associated symbol with a value
greater than zero" (6.2.1). The 19 required options are:

`_POSIX_CLOCK_SELECTION`, `_POSIX_FSYNC`, `_POSIX_MEMLOCK`,
`_POSIX_MEMLOCK_RANGE`, `_POSIX_MONOTONIC_CLOCK`, `_POSIX_NO_TRUNC`,
`_POSIX_REALTIME_SIGNALS`, `_POSIX_SEMAPHORES`, `_POSIX_SHARED_MEMORY_OBJECTS`,
`_POSIX_SYNCHRONIZED_IO`, `_POSIX_THREAD_ATTR_STACKADDR`,
`_POSIX_THREAD_ATTR_STACKSIZE`, `_POSIX_THREAD_CPUTIME`,
`_POSIX_THREAD_PRIO_INHERIT`, `_POSIX_THREAD_PRIO_PROTECT`,
`_POSIX_THREAD_PRIORITY_SCHEDULING`, `_POSIX_THREAD_SPORADIC_SERVER`,
`_POSIX_TIMEOUTS`, `_POSIX_TIMERS`

The functions that Table B-1 lists under the options are below, grouped by the
condition of the row. `_POSIX_THREADS` is not in Table 6-2, since the profile
requires it through the unit `POSIX_THREADS_BASE`.

### `_POSIX_CLOCK_SELECTION`

1 function:

`clock_nanosleep`

### `_POSIX_CLOCK_SELECTION` and `_POSIX_THREADS`

2 functions:

`pthread_condattr_getclock`, `pthread_condattr_setclock`

### `_POSIX_FSYNC`

1 function:

`fsync`

### `_POSIX_MAPPED_FILES` or `_POSIX_SHARED_MEMORY_OBJECTS`

2 functions:

`mmap`, `munmap`

### `_POSIX_MEMLOCK`

2 functions:

`mlockall`, `munlockall`

### `_POSIX_MEMLOCK_RANGE`

2 functions:

`mlock`, `munlock`

### `_POSIX_MONOTONIC_CLOCK`

Table B-1 lists no functions under this option.

### `_POSIX_NO_TRUNC`

Table B-1 lists no functions under this option.

### `_POSIX_PRIORITY_SCHEDULING` or `_POSIX_THREADS`

1 function:

`sched_yield`

### `_POSIX_REALTIME_SIGNALS`

3 functions:

`sigqueue`, `sigtimedwait`, `sigwaitinfo`

### `_POSIX_SEMAPHORES`

9 functions:

`sem_close`, `sem_destroy`, `sem_getvalue`, `sem_init`, `sem_open`, `sem_post`,
`sem_trywait`, `sem_wait`, `sem_unlink`

### `_POSIX_SEMAPHORES` and `_POSIX_TIMEOUTS`

1 function:

`sem_timedwait`

### `_POSIX_SHARED_MEMORY_OBJECTS`

2 functions:

`shm_open`, `shm_unlink`

### `_POSIX_SYNCHRONIZED_IO`

1 function:

`fdatasync`

### `_POSIX_THREADS`

41 functions:

`pthread_atfork`, `pthread_attr_destroy`, `pthread_attr_getdetachstate`,
`pthread_attr_getschedparam`, `pthread_attr_init`,
`pthread_attr_setdetachstate`, `pthread_attr_setschedparam`, `pthread_cancel`,
`pthread_cleanup_pop`, `pthread_cleanup_push`, `pthread_cond_broadcast`,
`pthread_cond_destroy`, `pthread_cond_init`, `pthread_cond_signal`,
`pthread_cond_timedwait`, `pthread_cond_wait`, `pthread_condattr_destroy`,
`pthread_condattr_init`, `pthread_create`, `pthread_detach`, `pthread_equal`,
`pthread_exit`, `pthread_getspecific`, `pthread_join`, `pthread_key_create`,
`pthread_key_delete`, `pthread_kill`, `pthread_mutex_destroy`,
`pthread_mutex_init`, `pthread_mutex_lock`, `pthread_mutex_trylock`,
`pthread_mutex_unlock`, `pthread_mutexattr_destroy`, `pthread_mutexattr_init`,
`pthread_once`, `pthread_self`, `pthread_setcancelstate`,
`pthread_setcanceltype`, `pthread_setspecific`, `pthread_sigmask`,
`pthread_testcancel`

### `_POSIX_THREADS` and `_POSIX_THREAD_ATTR_STACKADDR`

2 functions:

`pthread_attr_getstackaddr`, `pthread_attr_setstackaddr`

### `_POSIX_THREADS` and `_POSIX_THREAD_ATTR_STACKADDR` and `_POSIX_THREAD_ATTR_STACKSIZE`

2 functions:

`pthread_attr_getstack`, `pthread_attr_setstack`

### `_POSIX_THREADS` and `_POSIX_THREAD_ATTR_STACKSIZE`

2 functions:

`pthread_attr_getstacksize`, `pthread_attr_setstacksize`

### `_POSIX_THREADS` and `_POSIX_THREAD_CPUTIME`

1 function:

`pthread_getcpuclockid`

### `_POSIX_THREADS` and `_POSIX_THREAD_PRIORITY_SCHEDULING`

9 functions:

`pthread_attr_getinheritsched`, `pthread_attr_getschedpolicy`,
`pthread_attr_getscope`, `pthread_attr_setinheritsched`,
`pthread_attr_setschedpolicy`, `pthread_attr_setscope`, `pthread_getschedparam`,
`pthread_setschedparam`, `pthread_setschedprio`

### `_POSIX_THREADS` and `_POSIX_THREAD_PRIO_INHERIT`

2 functions:

`pthread_mutexattr_getprotocol`, `pthread_mutexattr_setprotocol`

### `_POSIX_THREADS` and either `_POSIX_THREAD_PRIO_INHERIT` or `_POSIX_THREAD_PRIO_PROTECT`

2 functions:

`pthread_mutexattr_getprotocol`, `pthread_mutexattr_setprotocol`

### `_POSIX_THREADS` and `_POSIX_THREAD_PRIO_PROTECT`

6 functions:

`pthread_mutex_getprioceiling`, `pthread_mutex_setprioceiling`,
`pthread_mutexattr_getprioceiling`, `pthread_mutexattr_getprotocol`,
`pthread_mutexattr_setprioceiling`, `pthread_mutexattr_setprotocol`

### `_POSIX_THREADS` and `_POSIX_TIMEOUTS`

1 function:

`pthread_mutex_timedlock`

### `_POSIX_THREAD_SPORADIC_SERVER`

Table B-1 lists no functions under this option.

### `_POSIX_TIMERS`

9 functions:

`clock_getres`, `clock_gettime`, `clock_settime`, `nanosleep`, `timer_create`,
`timer_delete`, `timer_getoverrun`, `timer_gettime`, `timer_settime`

Options of Table 6-2 without functions in Table B-1: `_POSIX_MONOTONIC_CLOCK`,
`_POSIX_NO_TRUNC`, and `_POSIX_THREAD_SPORADIC_SERVER`; the draft does not list
the policy or the attributes that the sporadic server needs.

## Values and limits (6.2.1)

- `_POSIX_TIMER_MAX` is at least 64.
- `_POSIX_RTSIG_MAX` is at least 16.
- The range of priorities of `SCHED_RR` has at least 31 distinct values that are
  less than the maximum priority of `SCHED_FIFO`; `SCHED_FIFO` and `SCHED_RR`
  are the policies named by the draft.
- A mechanism, defined by the implementation, configures the system so that the
  scheduling allocation domain has size one, and the binding of threads to the
  domains remains static.
- `CHILD_MAX` is zero for a conforming application; `_POSIX_VDISABLE` is not
  supported (the Ada text, 1.6, states it for PSE51, PSE52, and PSE53).
- The file mode creation mask is `S_IRWXU`: an object is fully accessible to the
  creator.

## Constraints of the applications (6.3.1)

The profile has one process and no general file system; a strictly conforming
application:

- does not call `sysconf()` with `_POSIX_VERSION`;
- does not call `kill()` with a negative argument other than -1;
- is erroneous if a signal terminates the process abnormally;
- does not create files with `open()`, `fopen()`, or `freopen()`, and uses a
  file name only as the name of an object, without file system semantics;
- does not require that the input and output functions update the access,
  creation, or modification times;
- does not call, from a signal handler, any function that is not in the list
  below.

The functions required to be async-signal-safe (Table 6-5):

`alarm`, `clock_gettime`, `kill`, `raise`, `sem_post`, `sigaction`, `sigaddset`,
`sigdelset`, `sigemptyset`, `sigfillset`, `sigismember`, `signal`, `sigpending`,
`sigprocmask`, `sigqueue`, `sigset`, `sysconf`, `time`, `timer_getoverrun`,
`timer_gettime`, `timer_settime`, `times`, `uname`

## What the profile does not require

Not in Tables 6-1 and 6-2, so not required, among others:
`_POSIX_MESSAGE_PASSING` (the message queues), `_POSIX_THREAD_SAFE_FUNCTIONS`,
`_POSIX_BARRIERS`, `_POSIX_SPIN_LOCKS`, `_POSIX_READER_WRITER_LOCKS` (the unit
`POSIX_RW_LOCKS`), `_POSIX_THREAD_PROCESS_SHARED`, `_POSIX_PRIORITY_SCHEDULING`
(only its thread form, `_POSIX_THREAD_PRIORITY_SCHEDULING`, and the unit
`POSIX_PRIORITY_RANGES`), `_POSIX_SPAWN`, `_POSIX_MAPPED_FILES`,
`_POSIX_ASYNCHRONOUS_IO`, `_POSIX_CPUTIME` (only `_POSIX_THREAD_CPUTIME`),
`_POSIX_TRACE`, `_POSIX_TYPED_MEMORY_OBJECTS`, and the units
`POSIX_C_LANG_MATH`, `POSIX_C_LANG_WIDE_CHAR`, `POSIX_FILE_SYSTEM`,
`POSIX_MULTI_PROCESS`, `POSIX_SIGNAL_JUMP`, and `POSIX_NETWORKING`.

## Anomalies of the draft

- `POSIX_C_LIB_EXT` is required by Table 6-1, but is not defined in Table 1-1,
  so its functions are not in the draft; the later editions of POSIX define it.
- The text has misprints, corrected here: `pthread_setcalcelstate` for
  `pthread_setcancelstate`, `timer_detele` for `timer_delete`, and
  `pthread_attr_g etdetachstate` for `pthread_attr_getdetachstate`.
- Table B-1 lists `pthread_attr_getstacksize()` and
  `pthread_attr_setstacksize()` under `_POSIX_THREAD_ATTR_STACKSIZE` (a note
  says that POSIX.1 lists them wrongly under the stack address option), and
  lists `pthread_attr_getstack()` and `pthread_attr_setstack()` under both stack
  options and, in Table 1-1, under `XSI_THREADS_EXT`.
- The unit `POSIX_THREADS_BASE` and the option `_POSIX_THREADS` list the same
  functions.
- Several rows of Table B-1 are repeated with the options in another order; they
  are merged above.
- The draft requires `sem_open()`, `sem_close()`, `sem_unlink()`, `shm_open()`,
  and `shm_unlink()` (the options `_POSIX_SEMAPHORES` and
  `_POSIX_SHARED_MEMORY_OBJECTS`), although the layer of µOS++ does not provide
  them in the first version.

## Totals

- the units: 225 distinct names;
- the options: 100 distinct functions;
- together: 282 distinct names, of which 57 are only in the options.

## How other systems support these requirements

This part compares the names of the lists above with five other systems. It
records what their documents and sources say; it is not a conformance test, and
nothing was built or run.

### Sources used

All the sources were read on 2026-12-23, on the default branch of each
repository, at the commit shown. The paths are relative to the repository.

| System         | Repository (commit)                                                | Documents and files read                                                                                                                                                                                                                                                                                       |
| -------------- | ------------------------------------------------------------------ | -------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| RTEMS          | `RTEMS/rtems-docs` (`1edbe1385364`, 2026-12-17)                    | `posix-compliance/RTEMS-Standards-Compliance.csv`, the export of the spreadsheet that tracks RTEMS against the standards (version 23, 21 August 2026), and its description, `posix-compliance/README-csv.txt`                                                                                                  |
| RTEMS          | `RTEMS/rtems` (`98d03ac31f0b`, 2026-12-21)                         | `cpukit/posix/src/`: `semopen.c`, `semclose.c`, `semunlink.c`, `mqueueopen.c`, `mqueueclose.c`, `mqueueunlink.c`, `pthreadkill.c`, `psignal.c`, `psignalunblockthread.c`, `sigtimedwait.c` (only for the signals and the named objects, see `posix-layer-plan.md`)                                             |
| Zephyr         | `zephyrproject-rtos/zephyr` (`5a8ad2474503`, 2026-12-23)           | `doc/services/portability/posix/aep/index.rst` (the PSE51 tables), `.../option_groups/index.rst` (the functions of each option group), `.../conformance/index.rst`; `subsys/portability/posix/options/signal.c`, `semaphore.c`, `mqueue.c`, and `pthread.c` (only `pthread_sigmask()`)                         |
| NuttX          | `apache/nuttx` (`36ac36c168ee`, 2026-12-23)                        | `Documentation/standards/posix.rst` (the PSE51 tables and the functions of each unit and option); `sched/signal/sig_dispatch.c` and the list of the files of `sched/signal/`, `fs/semaphore/sem_open.c`, `sem_close.c`, `sem_unlink.c`, and `fs/mqueue/mq_open.c` (only for the signals and the named objects) |
| ESP-IDF        | `espressif/esp-idf` (`b30ad8bac20b`, 2026-12-23)                   | `docs/en/api-reference/system/pthread.rst`; `components/pthread/*.c`, `components/esp_libc/src/*.c`                                                                                                                                                                                                            |
| FreeRTOS+POSIX | `FreeRTOS/Lab-Project-FreeRTOS-POSIX` (`8ba68f2251af`, 2026-12-17) | `README.md`; `FreeRTOS-Plus-POSIX/source/*.c`                                                                                                                                                                                                                                                                  |

### Method and limits

- **RTEMS, Zephyr, and NuttX** publish a table with the support of each
  function. The codes below are taken from those tables, except where a note
  says that the source was read.
- **ESP-IDF and FreeRTOS+POSIX** have no such table. A name is marked as
  supported when a function of that name is defined in the sources that were
  read; a body that only returns `ENOSYS`, or does nothing, is marked as a stub.
  The pattern used to find the definitions is approximate, and macros or aliases
  could be missed.
- The names that these systems take from the C library (`newlib`, `picolibc`, or
  a library of the toolchain) are not in their repositories, so they are not
  counted for ESP-IDF and FreeRTOS+POSIX (code `-`).
- The RTEMS columns are evidence of testing, not of absence: "no evidence" means
  that no conformance test report is recorded.
- The documents are the statements of the projects; they were not checked
  against the code, except where this is said. Of the Zephyr entries, `alarm()`
  and `sigprocmask()` were read in `signal.c`: `alarm()` does nothing, and
  `sigprocmask()` fails with `ENOSYS` in a multi-threaded build, so both are
  marked as stubs, although the document lists them as supported.
- The RTEMS spreadsheet has its own PSE51 column, taken from the same draft: it
  marks 285 names, against 282 above. It adds `environ`, `errno`, `offsetof`,
  `stdin`, `stdout`, and `stderr`, which are definitions that the table of the
  draft does not list, and it lacks `munlockall`, `pthread_mutex_timedlock`, and
  `sched_yield`, which the draft lists. The other 279 names are the same, which
  is an independent check of the extraction.

The codes of the tables are:

| Code | Meaning                                                                                                      |
| ---- | ------------------------------------------------------------------------------------------------------------ |
| `Y`  | supported                                                                                                    |
| `Y†` | supported, but the document says that the behaviour is undefined, since the system has no processes (Zephyr) |
| `S`  | a stub: the function exists, and returns an error such as `ENOSYS`, or does nothing                          |
| `D`  | a dummy: the function returns success without doing the work (NuttX)                                         |
| `C`  | conditional (NuttX)                                                                                          |
| `N`  | not supported: listed as not supported in the document, or not defined in the sources that were read         |
| `?`  | no evidence (RTEMS: no conformance test report)                                                              |
| `-`  | not listed in the document, or provided by the C library, and not checked                                    |

The systems are abbreviated in the columns: R is RTEMS, Z is Zephyr, N is NuttX,
E is ESP-IDF, and F is FreeRTOS+POSIX.

### Summary by unit and option

The number of names that are supported (`Y` and `Y†`), over the number of names
of the group. The other codes follow in parentheses.

| Group                                                                                    | RTEMS               | Zephyr                | NuttX                | ESP-IDF                | FreeRTOS+POSIX         |
| ---------------------------------------------------------------------------------------- | ------------------- | --------------------- | -------------------- | ---------------------- | ---------------------- |
| `POSIX_C_LANG_JUMP`                                                                      | 2/2                 | 2/2                   | 2/2                  | 0/2 (2 not listed)     | 0/2 (2 not listed)     |
| `POSIX_C_LANG_SUPPORT`                                                                   | 105/105             | 7/105 (98 not listed) | 94/105               | 4/105 (101 not listed) | 0/105 (105 not listed) |
| `POSIX_DEVICE_IO`                                                                        | 37/37               | 37/37                 | 35/37 (2 not listed) | 4/37 (33 not listed)   | 0/37 (37 not listed)   |
| `POSIX_FILE_LOCKING`                                                                     | 7/7                 | 0/7                   | 7/7                  | 3/7 (4 not listed)     | 0/7 (7 not listed)     |
| `POSIX_PRIORITY_RANGES`                                                                  | 3/3                 | 3/3                   | 3/3                  | 2/3                    | 2/3                    |
| `POSIX_SIGNALS`                                                                          | 16/16               | 8/16 (8 stub)         | 0/16 (16 not listed) | 2/16                   | 0/16                   |
| `POSIX_SINGLE_PROCESS`                                                                   | 5/6 (1 no evidence) | 6/6                   | 6/6                  | 1/6 (5 not listed)     | 0/6 (6 not listed)     |
| `POSIX_THREADS_BASE`                                                                     | 40/41 (1 stub)      | 40/41                 | 41/41                | 29/41 (4 stub)         | 25/41                  |
| `XSI_THREAD_MUTEX_EXT`                                                                   | 2/2                 | 2/2                   | 2/2                  | 2/2                    | 2/2                    |
| `XSI_THREADS_EXT`                                                                        | 6/6                 | 6/6                   | 6/6                  | 0/6                    | 0/6                    |
| `_POSIX_CLOCK_SELECTION`                                                                 | 1/1                 | 1/1                   | 1/1                  | 0/1                    | 1/1                    |
| `_POSIX_CLOCK_SELECTION` and `_POSIX_THREADS`                                            | 2/2                 | 2/2                   | 2/2                  | 0/2 (2 stub)           | 0/2                    |
| `_POSIX_FSYNC`                                                                           | 1/1                 | 1/1                   | 1/1                  | 0/1                    | 0/1                    |
| `_POSIX_MAPPED_FILES` or `_POSIX_SHARED_MEMORY_OBJECTS`                                  | 2/2                 | 2/2                   | 2/2                  | 0/2                    | 0/2                    |
| `_POSIX_MEMLOCK`                                                                         | 2/2                 | 2/2                   | 0/2 (2 dummy)        | 0/2                    | 0/2                    |
| `_POSIX_MEMLOCK_RANGE`                                                                   | 2/2                 | 2/2                   | 0/2 (2 dummy)        | 0/2                    | 0/2                    |
| `_POSIX_PRIORITY_SCHEDULING` or `_POSIX_THREADS`                                         | 1/1                 | 1/1                   | 1/1                  | 1/1                    | 1/1                    |
| `_POSIX_REALTIME_SIGNALS`                                                                | 3/3                 | 0/3                   | 3/3                  | 0/3                    | 0/3                    |
| `_POSIX_SEMAPHORES`                                                                      | 9/9                 | 9/9                   | 9/9                  | 6/9                    | 6/9                    |
| `_POSIX_SEMAPHORES` and `_POSIX_TIMEOUTS`                                                | 1/1                 | 1/1                   | 1/1                  | 1/1                    | 1/1                    |
| `_POSIX_SHARED_MEMORY_OBJECTS`                                                           | 2/2                 | 2/2                   | 1/2 (1 not listed)   | 0/2                    | 0/2                    |
| `_POSIX_SYNCHRONIZED_IO`                                                                 | 1/1                 | 1/1                   | 1/1                  | 0/1                    | 0/1                    |
| `_POSIX_THREADS`                                                                         | 40/41 (1 stub)      | 40/41                 | 41/41                | 29/41 (4 stub)         | 25/41                  |
| `_POSIX_THREADS` and `_POSIX_THREAD_ATTR_STACKADDR`                                      | 2/2                 | 2/2                   | 2/2                  | 0/2                    | 0/2                    |
| `_POSIX_THREADS` and `_POSIX_THREAD_ATTR_STACKSIZE`                                      | 2/2                 | 2/2                   | 2/2                  | 2/2                    | 2/2                    |
| `_POSIX_THREADS` and `_POSIX_THREAD_CPUTIME`                                             | 0/1 (1 stub)        | 1/1                   | 1/1                  | 0/1                    | 0/1                    |
| `_POSIX_THREADS` and `_POSIX_THREAD_PRIORITY_SCHEDULING`                                 | 9/9                 | 9/9                   | 9/9                  | 3/9                    | 3/9                    |
| `_POSIX_THREADS` and `_POSIX_TIMEOUTS`                                                   | 1/1                 | 1/1                   | 1/1                  | 1/1                    | 1/1                    |
| `_POSIX_THREADS` and either `_POSIX_THREAD_PRIO_INHERIT` or `_POSIX_THREAD_PRIO_PROTECT` | 2/2                 | 2/2                   | 2/2                  | 0/2                    | 0/2                    |
| `_POSIX_THREADS`, `_POSIX_THREAD_ATTR_STACKADDR` and `_POSIX_THREAD_ATTR_STACKSIZE`      | 2/2                 | 2/2                   | 2/2                  | 0/2                    | 0/2                    |
| `_POSIX_THREAD_PRIO_INHERIT` and `_POSIX_THREADS`                                        | 2/2                 | 2/2                   | 2/2                  | 0/2                    | 0/2                    |
| `_POSIX_THREAD_PRIO_PROTECT` and `_POSIX_THREADS`                                        | 6/6                 | 6/6                   | 6/6                  | 0/6                    | 0/6                    |
| `_POSIX_TIMERS`                                                                          | 9/9                 | 9/9                   | 9/9                  | 4/9                    | 9/9                    |

The totals for the 282 names, by code:

| System         | Y   | Y†  | S   | D   | N   | ?   | -   |
| -------------- | --- | --- | --- | --- | --- | --- | --- |
| RTEMS          | 279 | 0   | 2   | 0   | 0   | 1   | 0   |
| Zephyr         | 161 | 4   | 8   | 0   | 11  | 0   | 98  |
| NuttX          | 248 | 0   | 0   | 4   | 11  | 0   | 19  |
| ESP-IDF        | 65  | 0   | 6   | 0   | 66  | 0   | 145 |
| FreeRTOS+POSIX | 53  | 0   | 0   | 0   | 72  | 0   | 157 |

### Observations

- **RTEMS** records 279 of the 282 names as supported, with a conformance test
  report, a probe test, or a manual entry; `pthread_atfork` and
  `pthread_getcpuclockid` are marked as `ENOSYS` stubs, and `confstr` has no
  test report. It is the only one of the five that has an entry for every name.
  Its sources were read for `sem_open()`, `mq_open()`, `pthread_kill()`, and the
  signal delivery (see `posix-layer-plan.md`).
- **Zephyr** does not claim PSE51: `_POSIX_AEP_REALTIME_MINIMAL` is not defined
  (`CONFIG_POSIX_AEP_REALTIME_MINIMAL`), and `_POSIX_REALTIME_SIGNALS` and
  `_POSIX_THREAD_SPORADIC_SERVER` are -1. Its document says that `kill()`,
  `pause()`, `sigaction()`, `sigpending()`, `sigsuspend()`, and `sigwait()`
  exist only so that applications link, and set `errno` to `ENOSYS`; the source
  of `signal.c` confirms it. `pthread_kill()`, `sigqueue()`, `sigtimedwait()`,
  `sigwaitinfo()`, and the file locking functions (`flockfile()` and the others)
  have no entry that says that they are supported. The signal sets,
  `pthread_sigmask()`, the named semaphores, the shared memory objects, and
  `mmap()` are supported.
- **NuttX** documents the PSE51 tables, with 94 of the 105 names of
  `POSIX_C_LANG_SUPPORT` (the `fenv.h` functions are not supported) and 8 of 9
  of `POSIX_SINGLE_PROCESS`. `mlock()`, `mlockall()`, `munlock()`, and
  `munlockall()` are dummies: they check their arguments and do not lock pages,
  which the document says is sufficient without an MMU. Its document has no
  table for `POSIX_SIGNALS` or `POSIX_PRIORITY_RANGES`, so these names are shown
  as not listed; the sources of `sched/signal/` implement the signals, with the
  handlers delivered by a function of each port (`up_schedule_sigaction()`), as
  described in `posix-layer-plan.md`. The named semaphores, the shared memory
  objects, the sporadic server, and `_POSIX_THREAD_CPUTIME` depend on the
  options `CONFIG_FS_NAMED_SEMAPHORES`, `CONFIG_FS_SHMFS`,
  `CONFIG_SCHED_SPORADIC`, and `CONFIG_SCHED_CRITMONITOR`.
- **ESP-IDF** implements a subset of the threads on FreeRTOS: `pthread_cancel()`
  and the condition variable attribute functions return `ENOSYS`,
  `pthread_sigmask()` does nothing (the source says that signals are not
  supported), and the semaphores are the unnamed ones only. In the sources that
  were read it has no `sigaction()`, no timers, no `clock_nanosleep()`, and no
  shared memory objects. The message queues come from FreeRTOS+POSIX; the clocks
  and `nanosleep()` are in `esp_libc`.
- **FreeRTOS+POSIX** says in its `README.md` that it implements "a small subset"
  of the POSIX threading API and not more than 80% of it. It has threads,
  mutexes, condition variables, unnamed semaphores, `sched_yield()`, the clocks,
  `nanosleep()`, and timers (`timer_create()` rejects some notification types);
  it has no cancellation, no thread-specific data, no signals, and no
  `pthread_once()`.
- **Signals:** RTEMS and NuttX support them, with the delivery of the handlers.
  Zephyr provides the sets and the mask, and stubs for the rest; ESP-IDF a mask
  that does nothing; FreeRTOS+POSIX nothing.
- **Named objects and shared memory:** supported by RTEMS, Zephyr, and NuttX;
  ESP-IDF and FreeRTOS+POSIX have the unnamed semaphores only.

### Support by name

The names of the draft, grouped by the header that the RTEMS spreadsheet gives
for them (the draft itself lists no headers). The columns are R, Z, N, E, and F,
as above.

#### `ctype.h`

| Name       | R   | Z   | N   | E   | F   |
| ---------- | --- | --- | --- | --- | --- |
| `isalnum`  | Y   | -   | Y   | -   | -   |
| `isalpha`  | Y   | -   | Y   | -   | -   |
| `isblank`  | Y   | -   | Y   | -   | -   |
| `iscntrl`  | Y   | -   | Y   | -   | -   |
| `isdigit`  | Y   | -   | Y   | -   | -   |
| `isgraph`  | Y   | -   | Y   | -   | -   |
| `islower`  | Y   | -   | Y   | -   | -   |
| `isprint`  | Y   | -   | Y   | -   | -   |
| `ispunct`  | Y   | -   | Y   | -   | -   |
| `isspace`  | Y   | -   | Y   | -   | -   |
| `isupper`  | Y   | -   | Y   | -   | -   |
| `isxdigit` | Y   | -   | Y   | -   | -   |
| `tolower`  | Y   | -   | Y   | -   | -   |
| `toupper`  | Y   | -   | Y   | -   | -   |

#### `fcntl.h`

| Name   | R   | Z   | N   | E   | F   |
| ------ | --- | --- | --- | --- | --- |
| `open` | Y   | Y   | Y   | Y   | -   |

#### `fenv.h`

| Name              | R   | Z   | N   | E   | F   |
| ----------------- | --- | --- | --- | --- | --- |
| `feclearexcept`   | Y   | -   | N   | -   | -   |
| `fegetenv`        | Y   | -   | N   | -   | -   |
| `fegetexceptflag` | Y   | -   | N   | -   | -   |
| `fegetround`      | Y   | -   | N   | -   | -   |
| `feholdexcept`    | Y   | -   | N   | -   | -   |
| `feraiseexcept`   | Y   | -   | N   | -   | -   |
| `fesetenv`        | Y   | -   | N   | -   | -   |
| `fesetexceptflag` | Y   | -   | N   | -   | -   |
| `fesetround`      | Y   | -   | N   | -   | -   |
| `fetestexcept`    | Y   | -   | N   | -   | -   |
| `feupdateenv`     | Y   | -   | N   | -   | -   |

#### `inttypes.h`

| Name        | R   | Z   | N   | E   | F   |
| ----------- | --- | --- | --- | --- | --- |
| `imaxabs`   | Y   | -   | Y   | -   | -   |
| `imaxdiv`   | Y   | -   | Y   | -   | -   |
| `strtoimax` | Y   | -   | Y   | -   | -   |
| `strtoumax` | Y   | -   | Y   | -   | -   |

#### `locale.h`

| Name         | R   | Z   | N   | E   | F   |
| ------------ | --- | --- | --- | --- | --- |
| `localeconv` | Y   | -   | Y   | -   | -   |
| `setlocale`  | Y   | -   | Y   | -   | -   |

#### `pthread.h`

| Name                               | R   | Z   | N   | E   | F   |
| ---------------------------------- | --- | --- | --- | --- | --- |
| `pthread_atfork`                   | S   | Y   | Y   | N   | N   |
| `pthread_attr_destroy`             | Y   | Y   | Y   | Y   | Y   |
| `pthread_attr_getdetachstate`      | Y   | Y   | Y   | Y   | Y   |
| `pthread_attr_getguardsize`        | Y   | Y   | Y   | N   | N   |
| `pthread_attr_getinheritsched`     | Y   | Y   | Y   | N   | N   |
| `pthread_attr_getschedparam`       | Y   | Y   | Y   | N   | Y   |
| `pthread_attr_getschedpolicy`      | Y   | Y   | Y   | N   | N   |
| `pthread_attr_getscope`            | Y   | Y   | Y   | N   | N   |
| `pthread_attr_getstack`            | Y   | Y   | Y   | N   | N   |
| `pthread_attr_getstackaddr`        | Y   | Y   | Y   | N   | N   |
| `pthread_attr_getstacksize`        | Y   | Y   | Y   | Y   | Y   |
| `pthread_attr_init`                | Y   | Y   | Y   | Y   | Y   |
| `pthread_attr_setdetachstate`      | Y   | Y   | Y   | Y   | Y   |
| `pthread_attr_setguardsize`        | Y   | Y   | Y   | N   | N   |
| `pthread_attr_setinheritsched`     | Y   | Y   | Y   | N   | N   |
| `pthread_attr_setschedparam`       | Y   | Y   | Y   | N   | Y   |
| `pthread_attr_setschedpolicy`      | Y   | Y   | Y   | N   | Y   |
| `pthread_attr_setscope`            | Y   | Y   | Y   | N   | N   |
| `pthread_attr_setstack`            | Y   | Y   | Y   | N   | N   |
| `pthread_attr_setstackaddr`        | Y   | Y   | Y   | N   | N   |
| `pthread_attr_setstacksize`        | Y   | Y   | Y   | Y   | Y   |
| `pthread_cancel`                   | Y   | Y   | Y   | S   | N   |
| `pthread_cleanup_pop`              | Y   | Y   | Y   | N   | N   |
| `pthread_cleanup_push`             | Y   | Y   | Y   | N   | N   |
| `pthread_cond_broadcast`           | Y   | Y   | Y   | Y   | Y   |
| `pthread_cond_destroy`             | Y   | Y   | Y   | Y   | Y   |
| `pthread_cond_init`                | Y   | Y   | Y   | Y   | Y   |
| `pthread_cond_signal`              | Y   | Y   | Y   | Y   | Y   |
| `pthread_cond_timedwait`           | Y   | Y   | Y   | Y   | Y   |
| `pthread_cond_wait`                | Y   | Y   | Y   | Y   | Y   |
| `pthread_condattr_destroy`         | Y   | Y   | Y   | S   | N   |
| `pthread_condattr_getclock`        | Y   | Y   | Y   | S   | N   |
| `pthread_condattr_init`            | Y   | Y   | Y   | S   | N   |
| `pthread_condattr_setclock`        | Y   | Y   | Y   | S   | N   |
| `pthread_create`                   | Y   | Y   | Y   | Y   | Y   |
| `pthread_detach`                   | Y   | Y   | Y   | Y   | Y   |
| `pthread_equal`                    | Y   | Y   | Y   | Y   | Y   |
| `pthread_exit`                     | Y   | Y   | Y   | Y   | Y   |
| `pthread_getconcurrency`           | Y   | Y   | Y   | N   | N   |
| `pthread_getcpuclockid`            | S   | Y   | Y   | N   | N   |
| `pthread_getschedparam`            | Y   | Y   | Y   | Y   | Y   |
| `pthread_getspecific`              | Y   | Y   | Y   | Y   | N   |
| `pthread_join`                     | Y   | Y   | Y   | Y   | Y   |
| `pthread_key_create`               | Y   | Y   | Y   | Y   | N   |
| `pthread_key_delete`               | Y   | Y   | Y   | Y   | N   |
| `pthread_mutex_destroy`            | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutex_getprioceiling`     | Y   | Y   | Y   | N   | N   |
| `pthread_mutex_init`               | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutex_lock`               | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutex_setprioceiling`     | Y   | Y   | Y   | N   | N   |
| `pthread_mutex_timedlock`          | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutex_trylock`            | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutex_unlock`             | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutexattr_destroy`        | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutexattr_getprioceiling` | Y   | Y   | Y   | N   | N   |
| `pthread_mutexattr_getprotocol`    | Y   | Y   | Y   | N   | N   |
| `pthread_mutexattr_gettype`        | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutexattr_init`           | Y   | Y   | Y   | Y   | Y   |
| `pthread_mutexattr_setprioceiling` | Y   | Y   | Y   | N   | N   |
| `pthread_mutexattr_setprotocol`    | Y   | Y   | Y   | N   | N   |
| `pthread_mutexattr_settype`        | Y   | Y   | Y   | Y   | Y   |
| `pthread_once`                     | Y   | Y   | Y   | Y   | N   |
| `pthread_self`                     | Y   | Y   | Y   | Y   | Y   |
| `pthread_setcancelstate`           | Y   | Y   | Y   | Y   | N   |
| `pthread_setcanceltype`            | Y   | Y   | Y   | N   | N   |
| `pthread_setconcurrency`           | Y   | Y   | Y   | N   | N   |
| `pthread_setschedparam`            | Y   | Y   | Y   | Y   | Y   |
| `pthread_setschedprio`             | Y   | Y   | Y   | Y   | N   |
| `pthread_setspecific`              | Y   | Y   | Y   | Y   | N   |
| `pthread_testcancel`               | Y   | Y   | Y   | N   | N   |

#### `sched.h`

| Name                     | R   | Z   | N   | E   | F   |
| ------------------------ | --- | --- | --- | --- | --- |
| `sched_get_priority_max` | Y   | Y   | Y   | Y   | Y   |
| `sched_get_priority_min` | Y   | Y   | Y   | Y   | Y   |
| `sched_rr_get_interval`  | Y   | Y†  | Y   | N   | N   |
| `sched_yield`            | Y   | Y   | Y   | Y   | Y   |

#### `semaphore.h`

| Name            | R   | Z   | N   | E   | F   |
| --------------- | --- | --- | --- | --- | --- |
| `sem_close`     | Y   | Y   | Y   | N   | N   |
| `sem_destroy`   | Y   | Y   | Y   | Y   | Y   |
| `sem_getvalue`  | Y   | Y   | Y   | Y   | Y   |
| `sem_init`      | Y   | Y   | Y   | Y   | Y   |
| `sem_open`      | Y   | Y   | Y   | N   | N   |
| `sem_post`      | Y   | Y   | Y   | Y   | Y   |
| `sem_timedwait` | Y   | Y   | Y   | Y   | Y   |
| `sem_trywait`   | Y   | Y   | Y   | Y   | Y   |
| `sem_unlink`    | Y   | Y   | Y   | N   | N   |
| `sem_wait`      | Y   | Y   | Y   | Y   | Y   |

#### `setjmp.h`

| Name      | R   | Z   | N   | E   | F   |
| --------- | --- | --- | --- | --- | --- |
| `longjmp` | Y   | Y   | Y   | -   | -   |
| `setjmp`  | Y   | Y   | Y   | -   | -   |

#### `signal.h`

| Name              | R   | Z   | N   | E   | F   |
| ----------------- | --- | --- | --- | --- | --- |
| `kill`            | Y   | S   | -   | N   | N   |
| `pthread_kill`    | Y   | N   | Y   | N   | N   |
| `pthread_sigmask` | Y   | Y   | Y   | S   | N   |
| `raise`           | Y   | Y†  | -   | Y   | N   |
| `sigaction`       | Y   | S   | -   | N   | N   |
| `sigaddset`       | Y   | Y   | -   | N   | N   |
| `sigdelset`       | Y   | Y   | -   | N   | N   |
| `sigemptyset`     | Y   | Y   | -   | N   | N   |
| `sigfillset`      | Y   | Y   | -   | Y   | N   |
| `sigismember`     | Y   | Y   | -   | N   | N   |
| `signal`          | Y   | Y†  | -   | N   | N   |
| `sigpending`      | Y   | S   | -   | N   | N   |
| `sigprocmask`     | Y   | S   | -   | N   | N   |
| `sigqueue`        | Y   | N   | Y   | N   | N   |
| `sigsuspend`      | Y   | S   | -   | N   | N   |
| `sigtimedwait`    | Y   | N   | Y   | N   | N   |
| `sigwait`         | Y   | S   | -   | N   | N   |
| `sigwaitinfo`     | Y   | N   | Y   | N   | N   |

#### `stdarg.h`

| Name       | R   | Z   | N   | E   | F   |
| ---------- | --- | --- | --- | --- | --- |
| `va_arg`   | Y   | -   | Y   | -   | -   |
| `va_copy`  | Y   | -   | Y   | -   | -   |
| `va_end`   | Y   | -   | Y   | -   | -   |
| `va_start` | Y   | -   | Y   | -   | -   |

#### `stdio.h`

| Name               | R   | Z   | N   | E   | F   |
| ------------------ | --- | --- | --- | --- | --- |
| `clearerr`         | Y   | Y   | Y   | -   | -   |
| `fclose`           | Y   | Y   | Y   | -   | -   |
| `fdopen`           | Y   | Y   | Y   | -   | -   |
| `feof`             | Y   | Y   | Y   | -   | -   |
| `ferror`           | Y   | Y   | Y   | -   | -   |
| `fflush`           | Y   | Y   | -   | -   | -   |
| `fgetc`            | Y   | Y   | Y   | -   | -   |
| `fgets`            | Y   | Y   | Y   | -   | -   |
| `fileno`           | Y   | Y   | Y   | -   | -   |
| `flockfile`        | Y   | N   | Y   | Y   | -   |
| `fopen`            | Y   | Y   | Y   | -   | -   |
| `fprintf`          | Y   | Y   | Y   | -   | -   |
| `fputc`            | Y   | Y   | Y   | -   | -   |
| `fputs`            | Y   | Y   | Y   | -   | -   |
| `fread`            | Y   | Y   | Y   | -   | -   |
| `freopen`          | Y   | Y   | Y   | -   | -   |
| `fscanf`           | Y   | Y   | Y   | -   | -   |
| `ftrylockfile`     | Y   | N   | Y   | Y   | -   |
| `funlockfile`      | Y   | N   | Y   | Y   | -   |
| `fwrite`           | Y   | Y   | Y   | -   | -   |
| `getc`             | Y   | Y   | Y   | -   | -   |
| `getc_unlocked`    | Y   | N   | Y   | -   | -   |
| `getchar`          | Y   | Y   | Y   | -   | -   |
| `getchar_unlocked` | Y   | N   | Y   | -   | -   |
| `gets`             | Y   | Y   | -   | -   | -   |
| `perror`           | Y   | Y   | Y   | -   | -   |
| `printf`           | Y   | Y   | Y   | -   | -   |
| `putc`             | Y   | Y   | Y   | -   | -   |
| `putc_unlocked`    | Y   | N   | Y   | -   | -   |
| `putchar`          | Y   | Y   | Y   | -   | -   |
| `putchar_unlocked` | Y   | N   | Y   | -   | -   |
| `puts`             | Y   | Y   | Y   | -   | -   |
| `scanf`            | Y   | Y   | Y   | -   | -   |
| `setbuf`           | Y   | Y   | Y   | -   | -   |
| `setvbuf`          | Y   | Y   | Y   | -   | -   |
| `snprintf`         | Y   | -   | Y   | -   | -   |
| `sprintf`          | Y   | -   | Y   | -   | -   |
| `sscanf`           | Y   | -   | Y   | -   | -   |
| `ungetc`           | Y   | Y   | Y   | -   | -   |
| `vfprintf`         | Y   | Y   | Y   | -   | -   |
| `vfscanf`          | Y   | Y   | Y   | -   | -   |
| `vprintf`          | Y   | Y   | Y   | -   | -   |
| `vscanf`           | Y   | Y   | Y   | -   | -   |
| `vsnprintf`        | Y   | -   | Y   | -   | -   |
| `vsprintf`         | Y   | -   | Y   | -   | -   |
| `vsscanf`          | Y   | -   | Y   | -   | -   |

#### `stdlib.h`

| Name       | R   | Z   | N   | E   | F   |
| ---------- | --- | --- | --- | --- | --- |
| `abort`    | Y   | Y†  | -   | N   | N   |
| `abs`      | Y   | -   | Y   | -   | -   |
| `atof`     | Y   | -   | Y   | -   | -   |
| `atoi`     | Y   | -   | Y   | -   | -   |
| `atol`     | Y   | -   | Y   | -   | -   |
| `atoll`    | Y   | -   | Y   | -   | -   |
| `bsearch`  | Y   | -   | Y   | -   | -   |
| `calloc`   | Y   | -   | Y   | Y   | -   |
| `div`      | Y   | -   | Y   | -   | -   |
| `free`     | Y   | -   | Y   | Y   | -   |
| `getenv`   | Y   | Y   | Y   | -   | -   |
| `labs`     | Y   | -   | Y   | -   | -   |
| `ldiv`     | Y   | -   | Y   | -   | -   |
| `llabs`    | Y   | -   | Y   | -   | -   |
| `lldiv`    | Y   | -   | Y   | -   | -   |
| `malloc`   | Y   | -   | Y   | Y   | -   |
| `qsort`    | Y   | -   | Y   | -   | -   |
| `rand`     | Y   | -   | Y   | -   | -   |
| `rand_r`   | Y   | Y   | Y   | -   | -   |
| `realloc`  | Y   | -   | Y   | Y   | -   |
| `setenv`   | Y   | Y   | Y   | -   | -   |
| `srand`    | Y   | -   | Y   | -   | -   |
| `strtod`   | Y   | -   | Y   | -   | -   |
| `strtof`   | Y   | -   | Y   | -   | -   |
| `strtol`   | Y   | -   | Y   | -   | -   |
| `strtold`  | Y   | -   | Y   | -   | -   |
| `strtoll`  | Y   | -   | Y   | -   | -   |
| `strtoul`  | Y   | -   | Y   | -   | -   |
| `strtoull` | Y   | -   | Y   | -   | -   |
| `unsetenv` | Y   | Y   | Y   | -   | -   |

#### `string.h`

| Name         | R   | Z   | N   | E   | F   |
| ------------ | --- | --- | --- | --- | --- |
| `memchr`     | Y   | -   | Y   | -   | -   |
| `memcmp`     | Y   | -   | Y   | -   | -   |
| `memcpy`     | Y   | -   | Y   | -   | -   |
| `memmove`    | Y   | -   | Y   | -   | -   |
| `memset`     | Y   | -   | Y   | -   | -   |
| `strcat`     | Y   | -   | Y   | -   | -   |
| `strchr`     | Y   | -   | Y   | -   | -   |
| `strcmp`     | Y   | -   | Y   | -   | -   |
| `strcoll`    | Y   | -   | Y   | -   | -   |
| `strcpy`     | Y   | -   | Y   | -   | -   |
| `strcspn`    | Y   | -   | Y   | -   | -   |
| `strerror`   | Y   | -   | Y   | -   | -   |
| `strerror_r` | Y   | Y   | Y   | -   | -   |
| `strlen`     | Y   | -   | Y   | -   | -   |
| `strncat`    | Y   | -   | Y   | -   | -   |
| `strncmp`    | Y   | -   | Y   | -   | -   |
| `strncpy`    | Y   | -   | Y   | -   | -   |
| `strpbrk`    | Y   | -   | Y   | -   | -   |
| `strrchr`    | Y   | -   | Y   | -   | -   |
| `strspn`     | Y   | -   | Y   | -   | -   |
| `strstr`     | Y   | -   | Y   | -   | -   |
| `strtok`     | Y   | -   | Y   | -   | -   |
| `strtok_r`   | Y   | Y   | Y   | -   | -   |
| `strxfrm`    | Y   | -   | Y   | -   | -   |

#### `sys/mman.h`

| Name         | R   | Z   | N   | E   | F   |
| ------------ | --- | --- | --- | --- | --- |
| `mlock`      | Y   | Y   | D   | N   | N   |
| `mlockall`   | Y   | Y   | D   | N   | N   |
| `mmap`       | Y   | Y   | Y   | N   | N   |
| `munlock`    | Y   | Y   | D   | N   | N   |
| `munlockall` | Y   | Y   | D   | N   | N   |
| `munmap`     | Y   | Y   | Y   | N   | N   |
| `shm_open`   | Y   | Y   | Y   | N   | N   |
| `shm_unlink` | Y   | Y   | -   | N   | N   |

#### `sys/utsname.h`

| Name    | R   | Z   | N   | E   | F   |
| ------- | --- | --- | --- | --- | --- |
| `uname` | Y   | Y   | Y   | -   | -   |

#### `time.h`

| Name               | R   | Z   | N   | E   | F   |
| ------------------ | --- | --- | --- | --- | --- |
| `asctime`          | Y   | -   | Y   | -   | -   |
| `asctime_r`        | Y   | Y   | Y   | -   | -   |
| `clock_getres`     | Y   | Y   | Y   | Y   | Y   |
| `clock_gettime`    | Y   | Y   | Y   | Y   | Y   |
| `clock_nanosleep`  | Y   | Y   | Y   | N   | Y   |
| `clock_settime`    | Y   | Y   | Y   | Y   | Y   |
| `ctime`            | Y   | -   | Y   | -   | -   |
| `ctime_r`          | Y   | Y   | Y   | -   | -   |
| `difftime`         | Y   | -   | Y   | -   | -   |
| `gmtime`           | Y   | -   | Y   | -   | -   |
| `gmtime_r`         | Y   | Y   | Y   | -   | -   |
| `localtime`        | Y   | -   | Y   | -   | -   |
| `localtime_r`      | Y   | Y   | Y   | -   | -   |
| `mktime`           | Y   | -   | Y   | -   | -   |
| `nanosleep`        | Y   | Y   | Y   | Y   | Y   |
| `strftime`         | Y   | -   | Y   | -   | -   |
| `time`             | Y   | -   | Y   | -   | -   |
| `timer_create`     | Y   | Y   | Y   | N   | Y   |
| `timer_delete`     | Y   | Y   | Y   | N   | Y   |
| `timer_getoverrun` | Y   | Y   | Y   | N   | Y   |
| `timer_gettime`    | Y   | Y   | Y   | N   | Y   |
| `timer_settime`    | Y   | Y   | Y   | N   | Y   |
| `tzname`           | Y   | -   | Y   | -   | -   |
| `tzset`            | Y   | -   | Y   | -   | -   |

#### `unistd.h`

| Name        | R   | Z   | N   | E   | F   |
| ----------- | --- | --- | --- | --- | --- |
| `alarm`     | Y   | S   | -   | N   | N   |
| `close`     | Y   | Y   | Y   | Y   | -   |
| `confstr`   | ?   | Y   | Y   | -   | -   |
| `fdatasync` | Y   | Y   | Y   | N   | N   |
| `fsync`     | Y   | Y   | Y   | N   | N   |
| `pause`     | Y   | S   | -   | N   | N   |
| `read`      | Y   | Y   | Y   | Y   | -   |
| `sysconf`   | Y   | Y   | Y   | Y   | -   |
| `write`     | Y   | Y   | Y   | Y   | -   |

The RTEMS spreadsheet also lists, for PSE51, the definitions `environ`, `errno`,
`offsetof`, `stdin`, `stdout`, and `stderr`; the sources of the other systems
were not checked for them.

## µOS++

To be written when the implementation is final: what the layer provides, for
each unit and option above, and the differences from the draft.
