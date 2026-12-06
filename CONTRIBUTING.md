# Contributing to Thunder Engine

All kinds of contributions are very appreciated, be it documentation, code or build system improvements, be it a small patch, a feature or maybe even becoming a co-maintainer of Thunder Engine. Bug reports and feature requests are of course welcome too!

## Reporting a Bug

To report a bug please folow this [template](../../issues/new?template=bug_report.md)

## Requesting a Feature

First of all, look around the already open issues to see if the feature was already requested in some form. In that case it's better to comment on the existing feature instead.

To request a feature please folow this [template](../../issues/new?template=feature_request.md)

In any case, be sure to describe the feature in enough detail, to consider its implications on existing parts of the software if relevant and to describe how it would help you in particular. Also, please consider including a mockup if the issue includes UI changes.

## Submitting a Patch

* Ideally, start with something small to get familiar with the review process and work up from there.
* Make an effort to follow the overal coding style, which is roughly based on the [Qt Creator coding style](https://doc-snapshots.qt.io/qtcreator-extending/coding-style.html).
* Be prepared for detailed feedback on your patch and to make several revisions.
* Each pull request will be built automatically for Windows, Linux and macOS. If the build fails anywhere, please check if it may be a problem with your patch.

## Writing Documentation

If you can't a code, but realy like to contribute to project please help us to improve [Thunder Engine Documentation](https://github.com/eprikazchikov/thunder-doc)

## Debugging and Reporting Problems

Debugging tools are optional; use the ones available on your platform and that fit the problem.

| Tool | Useful for |
|------|------------|
| Qt Creator | Building and debugging on Windows, Linux, and macOS; the maintainer uses it across platforms |
| GDB or LLDB | Setting breakpoints, inspecting variables, and collecting backtraces from command-line debuggers |
| Valgrind | Checking memory errors and leaks on supported Linux and BSD systems |
| `ldd`, `nm`, and `readelf` | Inspecting shared-library dependencies and symbols on ELF-based systems |

When reporting a crash or a rendering problem, include the operating system, build type, reproduction steps, and any relevant debugger backtrace. For a memory issue, include both the failing operation and the Valgrind report.

## Making a Donation

You can also support further development of Thunder Engine with [a monthly donation to Thunder Engine](https://www.patreon.com/thunderengine) on Patreon.

Thanks a lot for your contribution!
