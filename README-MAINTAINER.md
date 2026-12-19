[![GitHub issues](https://img.shields.io/github/issues/micro-os-plus/micro-os-plus-iii.svg)](https://github.com/micro-os-plus/micro-os-plus-iii/issues/)
[![GitHub pulls](https://img.shields.io/github/issues-pr/micro-os-plus/micro-os-plus-iii.svg)](https://github.com/micro-os-plus/micro-os-plus-iii/pulls)

# Maintainer info

## Project repository

The project is hosted on GitHub:

- <https://github.com/micro-os-plus/micro-os-plus-iii.git>

To clone the stable branch (`xpack`), run the following commands in a
terminal (on Windows use the _Git Bash_ console):

```sh
rm -rf ~/Work/micro-os-plus/micro-os-plus-iii.git && \
mkdir -p ~/Work/micro-os-plus && \
git clone \
  https://github.com/micro-os-plus/micro-os-plus-iii.git \
  ~/Work/micro-os-plus/micro-os-plus-iii.git
```

For development purposes, clone the `xpack-development` branch:

```sh
rm -rf ~/Work/micro-os-plus/micro-os-plus-iii.git && \
mkdir -p ~/Work/micro-os-plus && \
git clone \
  --branch xpack-development \
  https://github.com/micro-os-plus/micro-os-plus-iii.git \
  ~/Work/micro-os-plus/micro-os-plus-iii.git
```

Or, if the repo was already cloned:

```sh
git -C ~/Work/micro-os-plus/micro-os-plus-iii.git pull
```

## Prerequisites

A recent [xpm](https://xpack.github.io/xpm/), which is a portable
[Node.js](https://nodejs.org/) command line application.

## The SMP work

The SMP fork of this repository is developed and tested inside the SMP suite,
`micro-os-plus-iii-suite`, branch `smp` of `dan-maio/micro-os-plus-iii-suite`,
a fork of the upstream `micro-os-plus-iii-suite` that follows its `development`
branch: this repository is its `rtos/` submodule, the five
ports and the five device packages are under `targets/`, the third-party
xPacks under `external/`, and lwIP under `3rd-party/lwip/`.

### Branches

- this repository: the integration branch, today `smp-2026-11-27`; the
  `xpack` and `xpack-development` branches stay as upstream;
- the ports and the device packages: `smp`;
- the suite records the commits that were tested together. Commit inside the
  submodule first (switch it to its branch, a submodule is on a detached
  head), then the new pointer in the suite, as a separate commit.

### Building and testing

From the suite's root, once and whenever this checkout becomes the active
suite (the `xpm link` registrations are machine-wide):

```sh
xpm run xpm-link-submodules
```

Then in `rtos/tests`, with the suite's groups (`-selected`, `-ci`, `-latest`,
`-all`, `-boards`; see `docs/tests/RUNNING-TESTS.md`):

```sh
xpm run install-all -C rtos/tests
xpm run link-dependencies-all -C rtos/tests
xpm run check-groups -C rtos/tests
xpm run test-all -C rtos/tests
xpm run build-boards -C rtos/tests
```

The boards are run by hand, with `xpm run test-hwd --config <configuration>`.
The SMP workflows are the suite's (`.github/workflows/` of the suite); the ones
of this repository are upstream's and run on `xpack` and `xpack-development`
only.

### Version

`package.json` and `os-versions.h` carry the same version (today
`7.2.0-pre.1`). `README.md` names the latest **published** release in its
install instructions; it changes when a release is published. Do not run
`npm version` for the SMP work before it is published: its `postversion`
script pushes the branches and the tags to GitHub.

## How to make new releases

### Release schedule

There are no fixed releases, the project aims to follow the upstream releases.

### Check Git

In the `micro-os-plus/micro-os-plus-iii` Git repo:

- switch to the `xpack-development` branch
- if needed, merge the `xpack` branch

No need to add a tag here, it'll be added when the release is created.

### Increase the version

Update the`package.json` file; add an extra field in the
pre-release field, and initially also add `.pre`,
for example `7.1.0-pre.1`.

### Fix possible open issues

Check GitHub issues and pull requests:

- <https://github.com/micro-os-plus/micro-os-plus-iii/issues/>

and fix them; assign them to a milestone (like `7.1.0`).

### Update os-version.h

Update the #define to represent the version.

### Update `README-MAINTAINER.md`

Update the following files to reflect the changes
related to the new version:

- `README-MAINTAINER.md`
- `README.md`

### Update `CHANGELOG.md`

- open the `CHANGELOG.md` file
- check if all previous fixed issues are in
- add a new entry like _* v7.1.0 prepared_
- commit with a message like _prepare v7.1.0_

### Push changes

- commit and push

### Testing

To run al available tests:

```sh
git -C ~/Work/micro-os-plus/micro-os-plus-iii.git pull
xpm run deep-clean -C ~/Work/micro-os-plus/micro-os-plus-iii.git/tests
xpm run install-all -C ~/Work/micro-os-plus/micro-os-plus-iii.git/tests
xpm run test-all -C ~/Work/micro-os-plus/micro-os-plus-iii.git/tests
```

### Commit the new version

- select the `xpack-development` branch
- commit all changes
- `npm pack` and check the content of the archive, which should list
  only `package.json`, `README.md`, `LICENSE`, `CHANGELOG.md`,
  the `doxygen-awesome-*.js` and `doxygen-custom/*` files;
  possibly adjust `.npmignore`
- `npm version 7.1.0`
- push the `xpack-development` branch to GitHub
- the `postversion` npm script should also update tags via `git push origin --tags`

The workflow result and logs are available from the
[Actions](https://github.com/micro-os-plus/micro-os-plus-iii/actions) page.

### Update the repo

When the package is considered stable:

- with a Git client (VS Code is fine)
- merge `xpack-development` into `xpack`
- push to GitHub
- select `xpack-development`

## Share on Twitter

- in a separate browser windows, open [TweetDeck](https://tweetdeck.twitter.com/)
- using the `@xpack_project` account
- paste the release name like **µOS++ IIIe v7.1.0 released**
- paste the link to the Web page
  [release](https://micro-os-plus.github.io/micro-os-plus/iii/releases/)
- click the **Tweet** button
