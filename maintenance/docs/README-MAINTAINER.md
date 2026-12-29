[![GitHub issues](https://img.shields.io/github/issues/micro-os-plus/micro-os-plus-iii-rtos-xpack.svg)](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/issues/)
[![GitHub pulls](https://img.shields.io/github/issues-pr/micro-os-plus/micro-os-plus-iii-rtos-xpack.svg)](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/pulls)

# Maintainer info

## Project repository

The project is hosted on GitHub:

- <https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack.git>

To clone the stable branch (`xpack`), run the following commands in a
terminal (on Windows use the _Git Bash_ console):

```sh
rm -rf ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git && \
mkdir -p ~/Work/micro-os-plus && \
git clone \
  https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack.git \
  ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git
```

For development purposes, clone the `xpack-development` branch:

```sh
rm -rf ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git && \
mkdir -p ~/Work/micro-os-plus && \
git clone \
  --branch xpack-development \
  https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack.git \
  ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git
```

Or, if the repo was already cloned:

```sh
git -C ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git pull
```

## Prerequisites

A recent [xpm](https://xpack.github.io/xpm/), which is a portable
[Node.js](https://nodejs.org/) command line application.

## Generated files

Some of the files of this project are generated from the templates of
`npm-packages-helper`; do not edit them. How to link the helper and
regenerate them is described in
[`README-TOP-COMMONS.md`](README-TOP-COMMONS.md).

The files of the `tests` folder that carry a `DO NOT EDIT!` notice are
generated from the templates of `build-helper`, with
`npm run generate-tests-commons` in `tests`; change the templates, not
the generated files.

## How to make new releases

### Release schedule

There are no fixed releases.

### Check Git

In the `micro-os-plus/micro-os-plus-iii-rtos-xpack` Git repo:

- switch to the `xpack-development` branch
- if needed, merge the `xpack` branch

There is no need to add a tag here; it will be added when the release is created.

### Increase the version

Update the `package.json` file: set the version of the next release,
with the `-pre` suffix, for example `8.0.0-pre`; the final version is
set later, by `npm version` (see below).

### Fix possible open issues

Check GitHub issues and pull requests:

- <https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/issues/>

and fix them; assign them to a milestone (like `8.0.0`).

### Update `os-versions.h`

In `include/cmsis-plus/os-versions.h`, set the
`OS_INTEGER_RTOS_IMPL_VERSION_MAJOR`, `_MINOR`, and `_PATCH` macros to
the new version, and `OS_INTEGER_RTOS_IMPL_YEAR` to the current year.

### Test

To run all the available tests:

```sh
git -C ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git pull
xpm run deep-clean -C ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git/tests
xpm run install-all -C ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git/tests
xpm run test-all -C ~/Work/micro-os-plus/micro-os-plus-iii-rtos-xpack.git/tests
```

### Update the `README*.md` files

Update the following files to reflect the changes
related to the new version:

- `README-MAINTAINER.md`
- `README.md`

### Update `CHANGELOG.md`

- run `npm run update-changelog`, which adds to `CHANGELOG.md` the
  commits more recent than the latest one already listed, as
  `- <hash> <subject>` items, under a `## <date>` heading
- open the `CHANGELOG.md` file, and check if all previous fixed
  issues are in; edit the items if needed
- commit with a message like _prepare v8.0.0_

### Push changes

- commit and push

### Commit the new version

- select the `xpack-development` branch
- commit all changes
- run `npm run npm-pack` and check the content of the package, which
  should list only `package.json`, `README.md`, `LICENSE`,
  `CHANGELOG.md`, `CMakeLists.txt`, `meson.build`, `xcdl-package.jsonc`,
  and the `include/` and `src/` folders; if other files are
  listed, fix the `.npmignore` template of `npm-packages-helper`, since
  the file is generated (see _Generated files_ above)
- `npm version 8.0.0`
- the `postversion` npm script should push to origin and update tags

The workflow result and logs are available from the
[Actions](https://github.com/micro-os-plus/micro-os-plus-iii-rtos-xpack/actions) page.

### Update the stable branch

When the package is considered stable:

- with a Git client (VS Code is fine)
- merge `xpack-development` into `xpack`
- push to GitHub
- select `xpack-development`

## Share on X/Twitter

- in a separate browser window, open [X/Twitter](https://x.com/)
- using the `@micro_os_plus` account
- post the release name, like **µOS++ IIIe v8.0.0 released**
- include the link to the
  [release](https://micro-os-plus.github.io/micro-os-plus/iii/releases/)
  web page
- click the **Post** button
